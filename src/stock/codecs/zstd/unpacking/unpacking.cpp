#include "stock/codecs/zstd/unpacking/unpacking.h"
#include "stock/codecs/xxhash/xxhash.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"

constexpr int16_t zstd_usual_runs [ 36 ] = { 4, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 2, 1, 1, 1, 1, 1, -1, -1, -1, -1 };
constexpr int16_t zstd_usual_offsets [ 32 ] = { 1, 1, 1, 1, 1, 1, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, -1, -1, -1, -1, -1 };
constexpr int16_t zstd_usual_matches [ 53 ] = { 1, 4, 3, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, -1, -1, -1, -1, -1, -1, -1 };
constexpr int32_t zstd_run_bases [ 20 ] = { 16, 18, 20, 22, 24, 28, 32, 40, 48, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 32768, 65536 };
constexpr uint8_t zstd_run_bits [ 20 ] = { 1, 1, 1, 1, 2, 2, 3, 3, 4, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 };
constexpr int32_t zstd_match_bases [ 21 ] = { 35, 37, 39, 41, 43, 47, 51, 59, 67, 83, 99, 131, 259, 515, 1027, 2051, 4099, 8195, 16387, 32771, 65539 };
constexpr uint8_t zstd_match_bits [ 21 ] = { 1, 1, 1, 1, 2, 2, 3, 3, 4, 4, 5, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 };

stock::zstd_frame::zstd_frame ( ) {

	runs.usual = zstd_usual_runs;
	runs.usual_bits = 6;
	runs.symbols = 36;
	runs.bits_most = 9;
	offsets.usual = zstd_usual_offsets;
	offsets.usual_bits = 5;
	offsets.symbols = 32;
	offsets.bits_most = 8;
	matches.usual = zstd_usual_matches;
	matches.usual_bits = 6;
	matches.symbols = 53;
	matches.bits_most = 9;

}

bool stock::zstd_field::read ( int32_t mode, const uint8_t*& at, const uint8_t* end ) {

	if ( mode == 0 ) {

		states.make ( usual, symbols, usual_bits );

		return true;

	}

	if ( mode == 1 ) {

		if ( at >= end || *at >= symbols )
			return false;

		states.states [ 0 ] = zstd_state ( );
		states.states [ 0 ].symbol = *at++;
		states.bits = 0;

		return true;

	}

	return mode == 2 ? states.read ( at, end, symbols, bits_most ) : states.bits >= 0;

}

const stock::zstd_state& stock::zstd_field::state ( ) const {

	return states.states [ now ];

}

void stock::zstd_field::step ( zstd_bits& from ) {

	const zstd_state& one = state ( );

	now = one.base + static_cast < int32_t > ( from.take ( one.bits ) );

}

bool stock::zstd_frame::literals ( const uint8_t*& at, const uint8_t* end ) {

	if ( end - at < 1 )
		return false;

	int32_t kind = *at & 3;
	int32_t form = ( *at >> 2 ) & 3;
	bool coded = kind >= 2;
	int32_t head = coded ? stock::max ( form + 2, 3 ) : form == 1 ? 2 : form == 3 ? 3 : 1;

	if ( end - at < head )
		return false;

	uint64_t bits = 0;

	for ( int32_t i = 0; i < head; i++ )
		bits |= static_cast < uint64_t > ( at [ i ] ) << ( i * 8 );

	at += head;

	if ( !coded ) {

		letter_count = static_cast < int32_t > ( bits >> ( form & 1 ? 4 : 3 ) );

		int32_t given = kind == 0 ? letter_count : 1;

		if ( letter_count > ZSTD_BLOCK_MOST || end - at < given )
			return false;

		if ( kind == 0 )
			bytes_copy ( letters, at, letter_count );
		else
			bytes_fill ( letters, *at, letter_count );

		at += given;

		return true;

	}

	int32_t wide = form < 2 ? 10 : form == 2 ? 14 : 18;
	int64_t size = static_cast < int64_t > ( ( bits >> ( 4 + wide ) ) & ( ( 1ull << wide ) - 1 ) );

	letter_count = static_cast < int32_t > ( ( bits >> 4 ) & ( ( 1ull << wide ) - 1 ) );

	if ( letter_count > ZSTD_BLOCK_MOST || end - at < size )
		return false;

	const uint8_t* stop = at + size;

	if ( kind == 2 && !code.read ( at, stop ) )
		return false;

	if ( code.bits == 0 )
		return false;

	if ( form == 0 ) {

		const uint8_t* from = at;

		at = stop;

		return code.unpack ( from, stop - from, letters, letter_count );

	}

	if ( stop - at < 6 || letter_count < 6 )
		return false;

	const uint8_t* sizes = at;
	int32_t part = ( letter_count + 3 ) / 4;

	at += 6;

	for ( int32_t i = 0; i < 4; i++ ) {

		int64_t given = i < 3 ? read_le16 ( sizes + i * 2 ) : stop - at;
		int32_t wanted = i < 3 ? part : letter_count - part * 3;

		if ( given > stop - at || !code.unpack ( at, given, letters + part * i, wanted ) )
			return false;

		at += given;

	}

	return true;

}

int64_t stock::zstd_frame::offset ( uint64_t value, bool no_run ) {

	int64_t found;
	int32_t place = 3;

	if ( value > 3 ) {

		found = static_cast < int64_t > ( value - 3 );

	} else {

		place = static_cast < int32_t > ( value ) - 1 + ( no_run ? 1 : 0 );
		found = place < 3 ? recent [ place ] : recent [ 0 ] - 1;

	}

	if ( place > 1 )
		recent [ 2 ] = recent [ 1 ];

	if ( place > 0 )
		recent [ 1 ] = recent [ 0 ];

	recent [ 0 ] = found;

	return found;

}

bool stock::zstd_frame::sequences ( const uint8_t* at, const uint8_t* end ) {

	if ( at >= end )
		return false;

	int32_t count = *at++;
	int32_t more = count < 128 ? 0 : count < 255 ? 1 : 2;

	if ( end - at < more )
		return false;

	if ( more == 1 )
		count = ( ( count - 128 ) << 8 ) + at [ 0 ];
	else if ( more == 2 )
		count = read_le16 ( at ) + 0x7f00;

	at += more;

	int32_t used = 0;

	if ( count > 0 ) {

		zstd_bits source;

		if ( at >= end )
			return false;

		int32_t modes = *at++;

		if ( ( modes & 3 ) || !runs.read ( modes >> 6, at, end ) || !offsets.read ( ( modes >> 4 ) & 3, at, end ) || !matches.read ( ( modes >> 2 ) & 3, at, end ) || !source.open ( at, end - at ) )
			return false;

		runs.now = static_cast < int32_t > ( source.take ( runs.states.bits ) );
		offsets.now = static_cast < int32_t > ( source.take ( offsets.states.bits ) );
		matches.now = static_cast < int32_t > ( source.take ( matches.states.bits ) );

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t run_code = runs.state ( ).symbol;
			int32_t match_code = matches.state ( ).symbol;
			int32_t offset_code = offsets.state ( ).symbol;
			uint64_t value = ( 1ull << offset_code ) + source.take ( offset_code );
			int64_t length = match_code < 32 ? match_code + 3 : zstd_match_bases [ match_code - 32 ] + static_cast < int64_t > ( source.take ( zstd_match_bits [ match_code - 32 ] ) );
			int64_t run = run_code < 16 ? run_code : zstd_run_bases [ run_code - 16 ] + static_cast < int64_t > ( source.take ( zstd_run_bits [ run_code - 16 ] ) );

			if ( i + 1 < count ) {

				runs.step ( source );
				matches.step ( source );
				offsets.step ( source );

			}

			if ( source.left < 0 || run > letter_count - used || out->count ( ) + run + length > most )
				return false;

			out->add ( letters + used, static_cast < int32_t > ( run ) );
			used += static_cast < int32_t > ( run );

			int64_t back = offset ( value, run == 0 );

			if ( back <= 0 || back > out->count ( ) - start )
				return false;

			int64_t from = out->count ( );

			out->resize ( static_cast < int32_t > ( from + length ) );

			for ( int64_t done = 0; done < length; done += back )
				bytes_copy ( out->data ( ) + from + done, out->data ( ) + from + done - back, min ( length - done, back ) );

		}

		if ( source.left != 0 )
			return false;

	} else if ( at != end ) {

		return false;

	}

	if ( out->count ( ) + static_cast < int64_t > ( letter_count - used ) > most )
		return false;

	out->add ( letters + used, letter_count - used );

	return true;

}

bool stock::zstd_frame::block ( const uint8_t* at, int64_t size ) {

	const uint8_t* end = at + size;
	int32_t before = out->count ( );

	return literals ( at, end ) && sequences ( at, end ) && out->count ( ) - before <= ZSTD_BLOCK_MOST;

}

bool stock::zstd_frame::read ( const uint8_t*& at, const uint8_t* end ) {

	constexpr uint8_t name_sizes [ 4 ] = { 0, 1, 2, 4 };

	if ( end - at < 5 )
		return false;

	int32_t form = at [ 4 ];
	bool single = ( form & 32 ) != 0;
	int32_t size_form = form >> 6;
	int32_t size_bytes = size_form ? 1 << size_form : single;
	int32_t name_bytes = name_sizes [ form & 3 ];

	at += 5;

	if ( ( form & 8 ) || end - at < !single + name_bytes + size_bytes )
		return false;

	at += !single;

	for ( int32_t i = 0; i < name_bytes; i++ )
		if ( *at++ != 0 )
			return false;

	uint64_t size = size_form == 1 ? 256 : 0;

	for ( int32_t i = 0; i < size_bytes; i++ )
		size += static_cast < uint64_t > ( *at++ ) << ( i * 8 );

	start = out->count ( );

	for ( bool last = false; !last; ) {

		if ( end - at < 3 )
			return false;

		uint32_t head = read_le16 ( at ) | ( static_cast < uint32_t > ( at [ 2 ] ) << 16 );
		int32_t kind = static_cast < int32_t > ( ( head >> 1 ) & 3 );
		int32_t length = static_cast < int32_t > ( head >> 3 );
		int32_t given = kind == 1 ? 1 : length;

		at += 3;
		last = ( head & 1 ) != 0;

		if ( kind == 3 || length > ZSTD_BLOCK_MOST || end - at < given || ( kind < 2 && out->count ( ) + static_cast < int64_t > ( length ) > most ) )
			return false;

		if ( kind == 0 ) {

			out->add ( at, length );

		} else if ( kind == 1 ) {

			out->resize ( out->count ( ) + length );
			bytes_fill ( out->data ( ) + out->count ( ) - length, *at, length );

		} else if ( !block ( at, length ) ) {

			return false;

		}

		at += given;

	}

	uint64_t made = static_cast < uint64_t > ( out->count ( ) - start );

	if ( size_bytes && size != made )
		return false;

	if ( form & 4 ) {

		if ( end - at < 4 || read_le32 ( at ) != static_cast < uint32_t > ( xxhash_64 ( out->data ( ) + start, static_cast < int64_t > ( made ) ) ) )
			return false;

		at += 4;

	}

	return true;

}

bool stock::zstd_unpack ( const uint8_t* from, int64_t size, int64_t most, list < uint8_t >& out ) {

	const uint8_t* at = from;
	const uint8_t* end = from + size;
	bool fine = size >= 4;

	out.clear ( );

	while ( fine && at < end ) {

		uint32_t magic = end - at >= 8 ? read_le32 ( at ) : 0;

		if ( magic == ZSTD_MAGIC ) {

			zstd_frame* frame = create < zstd_frame > ( memory_tag::GENERAL );

			frame->out = &out;
			frame->most = most;
			fine = frame->read ( at, end );
			destroy ( frame );

		} else if ( ( magic & 0xfffffff0u ) == ZSTD_SKIP_MAGIC && read_le32 ( at + 4 ) <= end - at - 8 ) {

			at += 8 + static_cast < int64_t > ( read_le32 ( at + 4 ) );

		} else {

			fine = false;

		}

	}

	if ( !fine )
		out.clear ( );

	return fine;

}