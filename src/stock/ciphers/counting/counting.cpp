#include "stock/ciphers/counting/counting.h"
#include "stock/ciphers/sealing/sealing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"

void stock::aes_counting::start ( const uint8_t* key ) {

	uint8_t zeros [ AES_BATCH_BYTES ] = { };

	cipher.start ( key );
	cipher.blocks ( zeros, zeros );
	high [ 0 ] = read_be64 ( zeros );
	low [ 0 ] = read_be64 ( zeros + 8 );

	for ( int32_t i = 1; i < COUNTING_BITS; i++ ) {

		uint64_t carried = 0ull - ( low [ i - 1 ] & 1 );

		low [ i ] = ( low [ i - 1 ] >> 1 ) | ( high [ i - 1 ] << 63 );
		high [ i ] = ( high [ i - 1 ] >> 1 ) ^ ( carried & 0xE100000000000000ull );

	}

}

void stock::aes_counting::multiply ( uint64_t* sum ) const {

	uint64_t made_high = 0;
	uint64_t made_low = 0;

	for ( int32_t i = 0; i < COUNTING_BITS; i++ ) {

		uint64_t taken = 0ull - ( ( sum [ i / 64 ] >> ( 63 - i % 64 ) ) & 1 );

		made_high ^= high [ i ] & taken;
		made_low ^= low [ i ] & taken;

	}

	sum [ 0 ] = made_high;
	sum [ 1 ] = made_low;

}

void stock::aes_counting::gather ( uint64_t* sum, const uint8_t* bytes, int64_t size ) const {

	for ( int64_t at = 0; at < size; at += AES_BLOCK_BYTES ) {

		uint8_t block [ AES_BLOCK_BYTES ] = { };

		bytes_copy ( block, bytes + at, min ( size - at, static_cast < int64_t > ( AES_BLOCK_BYTES ) ) );
		sum [ 0 ] ^= read_be64 ( block );
		sum [ 1 ] ^= read_be64 ( block + 8 );
		multiply ( sum );

	}

}

void stock::aes_counting::sign ( const uint8_t* nonce, const uint8_t* seen, int64_t seen_size, const uint8_t* bytes, int64_t size, uint8_t* tag ) const {

	uint8_t first [ AES_BATCH_BYTES ] = { };
	uint64_t sum [ 2 ] = { };

	gather ( sum, seen, seen_size );
	gather ( sum, bytes, size );
	sum [ 0 ] ^= static_cast < uint64_t > ( seen_size ) * 8;
	sum [ 1 ] ^= static_cast < uint64_t > ( size ) * 8;
	multiply ( sum );
	bytes_copy ( first, nonce, COUNTING_NONCE_BYTES );
	write_be32 ( first + COUNTING_NONCE_BYTES, 1 );
	cipher.blocks ( first, first );
	write_be64 ( tag, sum [ 0 ] ^ read_be64 ( first ) );
	write_be64 ( tag + 8, sum [ 1 ] ^ read_be64 ( first + 8 ) );

}

void stock::aes_counting::apply ( const uint8_t* nonce, uint8_t* bytes, int64_t size ) const {

	uint32_t counter = 2;

	for ( int64_t at = 0; at < size; at += AES_BATCH_BYTES ) {

		uint8_t stream [ AES_BATCH_BYTES ];
		int32_t here = static_cast < int32_t > ( min ( size - at, static_cast < int64_t > ( AES_BATCH_BYTES ) ) );

		for ( int32_t lane = 0; lane < AES_LANES; lane++ ) {

			bytes_copy ( stream + lane * AES_BLOCK_BYTES, nonce, COUNTING_NONCE_BYTES );
			write_be32 ( stream + lane * AES_BLOCK_BYTES + COUNTING_NONCE_BYTES, counter++ );

		}

		cipher.blocks ( stream, stream );

		for ( int32_t i = 0; i < here; i++ )
			bytes [ at + i ] ^= stream [ i ];

	}

}

void stock::aes_counting::close ( const uint8_t* nonce, const uint8_t* seen, int64_t seen_size, uint8_t* bytes, int64_t size, uint8_t* tag ) const {

	apply ( nonce, bytes, size );
	sign ( nonce, seen, seen_size, bytes, size, tag );

}

bool stock::aes_counting::open ( const uint8_t* nonce, const uint8_t* seen, int64_t seen_size, uint8_t* bytes, int64_t size, const uint8_t* tag ) const {

	uint8_t wanted [ COUNTING_TAG_BYTES ] = { };

	sign ( nonce, seen, seen_size, bytes, size, wanted );

	if ( !sealing_same ( wanted, tag, COUNTING_TAG_BYTES ) )
		return false;

	apply ( nonce, bytes, size );

	return true;

}