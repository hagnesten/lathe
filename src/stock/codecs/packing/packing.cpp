#include "stock/codecs/packing/packing.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"

void stock::pack_writer::bits ( uint32_t value, int32_t count ) {

	if ( count <= 0 )
		return;

	uint64_t mask = count >= 32 ? 0xFFFFFFFFull : ( 1ull << count ) - 1;

	scratch |= ( static_cast < uint64_t > ( value ) & mask ) << pending;
	pending += count;

	while ( pending >= 8 ) {

		bytes.push ( static_cast < uint8_t > ( scratch ) );
		scratch >>= 8;
		pending -= 8;

	}

}

void stock::pack_writer::flag ( bool value ) {

	bits ( value ? 1u : 0u, 1 );

}

void stock::pack_writer::u8 ( uint8_t value ) {

	bits ( value, 8 );

}

void stock::pack_writer::u16 ( uint16_t value ) {

	bits ( value, 16 );

}

void stock::pack_writer::u32 ( uint32_t value ) {

	bits ( value, 32 );

}

void stock::pack_writer::u64 ( uint64_t value ) {

	bits ( static_cast < uint32_t > ( value ), 32 );
	bits ( static_cast < uint32_t > ( value >> 32 ), 32 );

}

void stock::pack_writer::varint ( uint64_t value ) {

	while ( value >= 0x80 ) {

		bits ( static_cast < uint32_t > ( value & 0x7F ) | 0x80u, 8 );
		value >>= 7;

	}

	bits ( static_cast < uint32_t > ( value ), 8 );

}

void stock::pack_writer::signed_varint ( int64_t value ) {

	varint ( pack_zigzag ( value ) );

}

void stock::pack_writer::f32 ( float value ) {

	uint32_t raw_bits = 0;

	bytes_copy ( &raw_bits, &value, 4 );
	bits ( raw_bits, 32 );

}

void stock::pack_writer::f64 ( double value ) {

	uint64_t raw_bits = 0;

	bytes_copy ( &raw_bits, &value, 8 );
	u64 ( raw_bits );

}

void stock::pack_writer::raw ( const void* from, int32_t size ) {

	const uint8_t* at = static_cast < const uint8_t* > ( from );

	if ( size <= 0 )
		return;

	if ( pending == 0 ) {

		bytes.add ( at, size );

		return;

	}

	int32_t i = 0;

	for ( ; i + 4 <= size; i += 4 )
		bits ( read_le32 ( at + i ), 32 );

	for ( ; i < size; i++ )
		bits ( at [ i ], 8 );

}

void stock::pack_writer::add ( const pack_writer& more ) {

	raw ( more.bytes.data ( ), more.bytes.count ( ) );
	bits ( static_cast < uint32_t > ( more.scratch ), more.pending );

}

void stock::pack_writer::finish ( ) {

	if ( pending > 0 )
		bits ( 0, 8 - pending );

}

void stock::pack_writer::clear ( ) {

	bytes.clear ( );
	scratch = 0;
	pending = 0;

}

int32_t stock::pack_writer::bit_count ( ) const {

	return bytes.count ( ) * 8 + pending;

}

int32_t stock::pack_writer::byte_count ( ) const {

	return bytes.count ( ) + ( pending > 0 ? 1 : 0 );

}

stock::pack_reader::pack_reader ( const uint8_t* from, int32_t count ) : bytes ( from ), size ( count < 0 ? 0 : count ) {

}

uint32_t stock::pack_reader::bits ( int32_t count ) {

	if ( count <= 0 || failed )
		return 0;

	while ( pending < count ) {

		if ( at >= size ) {

			failed = true;

			return 0;

		}

		scratch |= static_cast < uint64_t > ( bytes [ at++ ] ) << pending;
		pending += 8;

	}

	uint64_t mask = count >= 32 ? 0xFFFFFFFFull : ( 1ull << count ) - 1;
	uint32_t value = static_cast < uint32_t > ( scratch & mask );

	scratch >>= count;
	pending -= count;

	return value;

}

bool stock::pack_reader::flag ( ) {

	return bits ( 1 ) != 0;

}

uint8_t stock::pack_reader::u8 ( ) {

	return static_cast < uint8_t > ( bits ( 8 ) );

}

uint16_t stock::pack_reader::u16 ( ) {

	return static_cast < uint16_t > ( bits ( 16 ) );

}

uint32_t stock::pack_reader::u32 ( ) {

	return bits ( 32 );

}

uint64_t stock::pack_reader::u64 ( ) {

	uint64_t low = bits ( 32 );
	uint64_t high = bits ( 32 );

	return low | ( high << 32 );

}

uint64_t stock::pack_reader::varint ( ) {

	uint64_t value = 0;

	for ( int32_t i = 0; i < PACKING_VARINT_MOST; i++ ) {

		uint32_t piece = bits ( 8 );

		if ( failed )
			return 0;

		if ( i == PACKING_VARINT_MOST - 1 && piece > 1 ) {

			failed = true;

			return 0;

		}

		value |= static_cast < uint64_t > ( piece & 0x7F ) << ( 7 * i );

		if ( ( piece & 0x80 ) == 0 )
			return value;

	}

	failed = true;

	return 0;

}

int64_t stock::pack_reader::signed_varint ( ) {

	return pack_unzigzag ( varint ( ) );

}

float stock::pack_reader::f32 ( ) {

	uint32_t raw_bits = bits ( 32 );
	float value = 0.0f;

	bytes_copy ( &value, &raw_bits, 4 );

	return value;

}

double stock::pack_reader::f64 ( ) {

	uint64_t raw_bits = u64 ( );
	double value = 0.0;

	bytes_copy ( &value, &raw_bits, 8 );

	return value;

}

bool stock::pack_reader::raw ( void* into, int32_t count ) {

	uint8_t* out = static_cast < uint8_t* > ( into );

	if ( count < 0 || failed || left_bits ( ) < static_cast < int64_t > ( count ) * 8 ) {

		failed = true;

		return false;

	}

	if ( pending == 0 ) {

		bytes_copy ( out, bytes + at, count );
		at += count;

		return true;

	}

	for ( int32_t i = 0; i < count; i++ )
		out [ i ] = static_cast < uint8_t > ( bits ( 8 ) );

	return !failed;

}

bool stock::pack_reader::skip ( int32_t count ) {

	if ( count < 0 || failed || left_bits ( ) < static_cast < int64_t > ( count ) * 8 ) {

		failed = true;

		return false;

	}

	if ( pending == 0 ) {

		at += count;

		return true;

	}

	for ( int32_t i = 0; i < count; i++ )
		bits ( 8 );

	return !failed;

}

int32_t stock::pack_reader::left_bits ( ) const {

	return failed ? 0 : ( size - at ) * 8 + pending;

}

int32_t stock::pack_reader::left_bytes ( ) const {

	return left_bits ( ) / 8;

}

int32_t stock::pack_varint_size ( uint64_t value ) {

	int32_t count = 1;

	while ( value >= 0x80 ) {

		value >>= 7;
		count++;

	}

	return count;

}

uint64_t stock::pack_zigzag ( int64_t value ) {

	return ( static_cast < uint64_t > ( value ) << 1 ) ^ static_cast < uint64_t > ( value >> 63 );

}

int64_t stock::pack_unzigzag ( uint64_t value ) {

	return static_cast < int64_t > ( value >> 1 ) ^ -static_cast < int64_t > ( value & 1 );

}