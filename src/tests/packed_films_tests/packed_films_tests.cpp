#include "tests/packed_films_tests/packed_films_tests.h"
#include "films/av1/decoding/decoding.h"
#include "films/vp8/decoding/decoding.h"
#include "films/vp9/decoding/decoding.h"
#include "os/files/files/files.h"
#include "play/screening/screening.h"
#include "sound/formats/ogg/ogg.h"
#include "sound/formats/vorbis/decoding/decoding.h"
#include "sound/formats/vorbis/encoding/encoding.h"
#include "stock/codecs/crc/crc.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "tests/vp8_tests/vp8_tests.h"
#include "video/motion/motion.h"
#include "video/vp8_writing/vp8_writing.h"

void tests::coded_bits::put ( uint32_t value, int32_t count ) {

	for ( int32_t i = count - 1; i >= 0; i--, used++ ) {

		if ( used % 8 == 0 )
			out.push ( 0 );

		out.back ( ) = static_cast < uint8_t > ( out.back ( ) | ( ( value >> i ) & 1 ) << ( 7 - used % 8 ) );

	}

}

uint32_t tests::coded_dice ( uint32_t& state, uint32_t below ) {

	state = state * 1664525u + 1013904223u;

	return ( state >> 16 ) % below;

}

void tests::coded_noise ( uint32_t& state, int32_t count, stock::list < uint8_t >& out ) {

	int32_t from = out.count ( );

	for ( int32_t i = 0; i < count; i++ )
		out.push ( static_cast < uint8_t > ( coded_dice ( state, 256 ) ) );

	out [ from ] &= 127;
	out.back ( ) = 1;

}

void tests::coded_packet ( uint32_t& state, int32_t which, const coded_look& look, stock::list < uint8_t >& out ) {

	uint32_t profile = ( look.across && look.down ? 0u : 1u ) + ( look.depth > 8 ? 2u : 0u );
	coded_bits to { out };

	to.put ( 2, 2 );
	to.put ( profile & 1, 1 );
	to.put ( profile >> 1, 1 );
	to.put ( 0, profile == 3 ? 2 : 1 );
	to.put ( which == 0 ? 0 : 1, 1 );
	to.put ( 2, 2 );

	if ( which == 0 ) {

		to.put ( 0x498342, 24 );

		if ( profile >= 2 )
			to.put ( look.depth == 12 ? 1 : 0, 1 );

		to.put ( 4, 4 );

		if ( profile & 1 ) {

			to.put ( static_cast < uint32_t > ( look.across ), 1 );
			to.put ( static_cast < uint32_t > ( look.down ), 1 );
			to.put ( 0, 1 );

		}

		to.put ( static_cast < uint32_t > ( look.width - 1 ), 16 );
		to.put ( static_cast < uint32_t > ( look.height - 1 ), 16 );
		to.put ( 0, 1 );

	} else {

		to.put ( coded_dice ( state, 4 ), 2 );
		to.put ( coded_dice ( state, 256 ), 8 );

		for ( int32_t i = 0; i < 3; i++ ) {

			to.put ( coded_dice ( state, 8 ), 3 );
			to.put ( i == 0 ? 0 : coded_dice ( state, 2 ), 1 );

		}

		to.put ( 2, 2 );
		to.put ( coded_dice ( state, 2 ), 1 );
		to.put ( 1, 1 );

	}

	to.put ( coded_dice ( state, 2 ), 1 );
	to.put ( coded_dice ( state, 2 ), 1 );
	to.put ( coded_dice ( state, 4 ), 2 );
	to.put ( coded_dice ( state, 64 ), 6 );
	to.put ( coded_dice ( state, 8 ), 3 );
	to.put ( 0, 1 );
	to.put ( 1 + coded_dice ( state, 20 ), 8 );
	to.put ( 0, 5 );
	to.put ( 1500, 16 );
	coded_noise ( state, 1500, out );
	coded_noise ( state, look.width * look.height * 3 + 3000, out );

	uint32_t size = static_cast < uint32_t > ( out.count ( ) );

	out.push ( 0xD8 );
	coded_little ( size, 4, out );
	out.push ( 0xD8 );

}

void tests::coded_unit ( uint32_t kind, const stock::list < uint8_t >& inside, stock::list < uint8_t >& out ) {

	uint32_t size = static_cast < uint32_t > ( inside.count ( ) );

	out.push ( static_cast < uint8_t > ( kind << 3 | 2 ) );

	for ( ; size > 127; size >>= 7 )
		out.push ( static_cast < uint8_t > ( ( size & 127 ) | 128 ) );

	out.push ( static_cast < uint8_t > ( size ) );
	out.add ( inside.data ( ), inside.count ( ) );

}

void tests::coded_packet_av1 ( uint32_t& state, int32_t which, const coded_look& look, stock::list < uint8_t >& out ) {

	uint32_t profile = look.depth == 12 ? 2 : look.across ? 0 : 1;
	uint32_t width = static_cast < uint32_t > ( look.width - 1 );
	uint32_t height = static_cast < uint32_t > ( look.height - 1 );
	bool screen = ( which & 1 ) != 0;
	bool apart = false;
	int32_t near = -1;
	stock::list < uint8_t > inside;

	out.push ( 0x12 );
	out.push ( 0 );

	if ( which == 0 ) {

		coded_bits to { inside };

		to.put ( profile, 3 );
		to.put ( 0, 21 );
		to.put ( 16, 6 );
		to.put ( 0xBB, 8 );
		to.put ( width, 12 );
		to.put ( height, 12 );
		to.put ( 0x3FF, 11 );
		to.put ( 0x1E, 5 );
		to.put ( 3, 3 );
		to.put ( look.depth > 8 ? 1 : 0, 1 );

		if ( profile == 2 )
			to.put ( 1, 1 );

		if ( profile != 1 )
			to.put ( 0, 1 );

		to.put ( 0, 2 );

		if ( profile == 2 )
			to.put ( 3, 2 );

		if ( look.across )
			to.put ( 0, 2 );

		to.put ( 1, 3 );
		coded_unit ( 1, inside, out );
		inside.clear ( );

	}

	coded_bits to { inside };

	to.put ( which == 0 ? 1 : 3, 4 );

	if ( which > 0 )
		to.put ( 0, 1 );

	to.put ( screen ? 1 : 0, 2 );

	if ( screen )
		to.put ( 0, 1 );

	to.put ( 0, 1 );
	to.put ( static_cast < uint32_t > ( which ), 7 );

	if ( which > 0 ) {

		to.put ( coded_dice ( state, 7 ), 3 );
		to.put ( 1u << which, 8 );
		to.put ( 0, 1 );

		for ( int32_t i = 0; i < 7; i++ ) {

			int32_t one = static_cast < int32_t > ( coded_dice ( state, 8 ) );
			int32_t order = one < which ? one : 0;

			to.put ( static_cast < uint32_t > ( one ), 3 );
			apart = apart || ( near >= 0 && near != order );
			near = order;

		}

		to.put ( 0, 1 );
		to.put ( coded_dice ( state, 2 ), 1 );
		to.put ( 7, 3 );

	} else
		to.put ( 0, 1 );

	to.put ( 1, 2 );
	to.put ( 1 + coded_dice ( state, 40 ), 8 );
	to.put ( 0, 6 );
	to.put ( 1 + coded_dice ( state, 63 ), 6 );
	to.put ( coded_dice ( state, 64 ), 6 );
	to.put ( coded_dice ( state, 64 ), 6 );
	to.put ( coded_dice ( state, 64 ), 6 );
	to.put ( coded_dice ( state, 8 ), 3 );
	to.put ( 0, 1 );
	to.put ( coded_dice ( state, 4 ), 2 );
	to.put ( 1, 2 );

	for ( int32_t i = 0; i < 4; i++ )
		to.put ( coded_dice ( state, 64 ), 6 );

	uint32_t mends = 1 + coded_dice ( state, 3 );
	uint32_t first = coded_dice ( state, 4 );
	uint32_t second = coded_dice ( state, 4 );

	to.put ( mends, 2 );
	to.put ( first, 2 );
	to.put ( second, 2 );
	to.put ( 0, look.across && ( first || second ) ? 2 : 1 );
	to.put ( 1, 1 );

	if ( which > 0 )
		to.put ( apart ? 7 : 3, apart ? 3 : 2 );

	to.put ( 0, which > 0 ? 8 : 1 );
	coded_noise ( state, look.width * look.height * 3 + 3000, inside );
	coded_unit ( 6, inside, out );

}

void tests::coded_change ( video::coin_writer& to, int32_t value, int32_t bits ) {

	to.put ( true, 128 );
	to.number ( static_cast < uint32_t > ( stock::abs ( value ) ), bits );
	to.put ( value < 0, 128 );

}

void tests::coded_segments_vp8 ( uint32_t& state, bool key, int32_t step, int32_t level, video::coin_writer& to ) {

	bool used = key || coded_dice ( state, 2 ) == 0;
	bool exact = coded_dice ( state, 2 ) == 0;

	to.put ( used, 128 );

	if ( !used )
		return;

	to.number ( 3, 2 );
	to.put ( exact, 128 );

	for ( int32_t i = 0; i < 4; i++ )
		coded_change ( to, static_cast < int32_t > ( coded_dice ( state, 40 ) ) - ( exact ? 0 : stock::min ( step, 20 ) ), 7 );

	for ( int32_t i = 0; i < 4; i++ )
		coded_change ( to, static_cast < int32_t > ( coded_dice ( state, exact ? 64 : 24 ) ) - ( exact ? 0 : stock::min ( level, 12 ) ), 6 );

	for ( int32_t i = 0; i < 3; i++ ) {

		to.put ( true, 128 );
		to.number ( 40 + coded_dice ( state, 200 ), 8 );

	}

}

void tests::coded_odds_vp8 ( uint32_t& state, bool key, video::coin_writer& to ) {

	const uint8_t* changed = &image::webp_token_update_odds [ 0 ] [ 0 ] [ 0 ] [ 0 ];
	int32_t count = static_cast < int32_t > ( sizeof ( image::webp_token_update_odds ) );
	bool skips = coded_dice ( state, 2 ) == 0;

	for ( int32_t i = 0; i < count; i++ ) {

		bool small = i % WEBP_TOKEN_ODDS == 8 || i % WEBP_TOKEN_ODDS == 10;
		bool change = small || coded_dice ( state, 30 ) == 0;

		to.put ( change, changed [ i ] );

		if ( change )
			to.number ( small ? 255 : 1 + coded_dice ( state, 255 ), 8 );

	}

	to.put ( skips, 128 );

	if ( skips )
		to.number ( 1 + coded_dice ( state, 255 ), 8 );

	if ( key )
		return;

	to.number ( 60, 8 );
	to.number ( 100, 8 );
	to.number ( 128, 8 );

	for ( int32_t part = 0; part < 2; part++ ) {

		bool change = coded_dice ( state, 2 ) == 0;

		to.put ( change, 128 );

		for ( int32_t i = 0; change && i < 4 - part; i++ )
			to.number ( 1 + coded_dice ( state, 255 ), 8 );

	}

	for ( int32_t i = 0; i < 2 * MOTION_ODDS; i++ ) {

		bool change = coded_dice ( state, 8 ) == 0;

		to.put ( change, ( &video::motion_update_odds [ 0 ] [ 0 ] ) [ i ] );

		if ( change )
			to.number ( coded_dice ( state, 128 ), 7 );

	}

}

void tests::coded_packet_vp8 ( uint32_t& state, int32_t which, const coded_look& look, stock::list < uint8_t >& out ) {

	video::coin_writer to;
	bool key = which == 0;
	int32_t step = static_cast < int32_t > ( coded_dice ( state, 60 ) );
	int32_t level = static_cast < int32_t > ( coded_dice ( state, 40 ) );
	uint32_t parts = coded_dice ( state, 4 );
	bool apart = coded_dice ( state, 2 ) == 0;
	int32_t squares = ( ( look.width + 15 ) / 16 ) * ( ( look.height + 15 ) / 16 );
	const uint8_t start [ 3 ] = { 0x9D, 0x01, 0x2A };

	if ( key )
		to.number ( 0, 2 );

	coded_segments_vp8 ( state, key, step, level, to );
	to.put ( coded_dice ( state, 3 ) == 0, 128 );
	to.number ( static_cast < uint32_t > ( level ), 6 );
	to.number ( coded_dice ( state, 8 ), 3 );
	to.put ( apart, 128 );

	if ( apart )
		to.put ( true, 128 );

	for ( int32_t i = 0; apart && i < 8; i++ )
		coded_change ( to, static_cast < int32_t > ( coded_dice ( state, 40 ) ) - 20, 6 );

	to.number ( parts, 2 );
	to.number ( static_cast < uint32_t > ( step ), 7 );

	for ( int32_t i = 0; i < 5; i++ )
		coded_change ( to, static_cast < int32_t > ( coded_dice ( state, 31 ) ) - 15, 4 );

	if ( !key ) {

		bool golden = coded_dice ( state, 3 ) == 0;
		bool spare = coded_dice ( state, 3 ) == 0;

		to.put ( golden, 128 );
		to.put ( spare, 128 );

		if ( !golden )
			to.number ( coded_dice ( state, 3 ), 2 );

		if ( !spare )
			to.number ( coded_dice ( state, golden ? 3 : 2 ), 2 );

		to.number ( coded_dice ( state, 4 ), 2 );

	}

	to.put ( coded_dice ( state, 2 ) == 0, 128 );

	if ( !key )
		to.put ( coded_dice ( state, 4 ) > 0, 128 );

	coded_odds_vp8 ( state, key, to );
	to.finish ( );
	coded_noise ( state, squares * 150 + 100, to.bytes );
	coded_little ( ( key ? 0 : 1 ) | static_cast < uint64_t > ( look.kind ) << 1 | 16 | static_cast < uint64_t > ( to.bytes.count ( ) ) << 5, 3, out );

	if ( key ) {

		out.add ( start, 3 );
		coded_little ( static_cast < uint64_t > ( look.width ), 2, out );
		coded_little ( static_cast < uint64_t > ( look.height ), 2, out );

	}

	out.add ( to.bytes.data ( ), to.bytes.count ( ) );

	for ( int32_t i = 0; i + 1 < 1 << parts; i++ )
		coded_little ( static_cast < uint64_t > ( squares * 600 + 1000 ), 3, out );

	for ( int32_t i = 0; i < 1 << parts; i++ )
		coded_noise ( state, squares * 600 + 1000, out );

}

const char* tests::coded_name ( const coded_look& look, const char* vp8, const char* vp9, const char* av1 ) {

	return look.codec == films::track_codec::VP8 ? vp8 : look.codec == films::track_codec::AV1 ? av1 : vp9;

}

void tests::coded_stream ( const coded_look& look, stock::list < stock::list < uint8_t > >& out ) {

	uint32_t state = look.seed;

	for ( int32_t i = 0; i < PACKED_FILMS_TESTS_FRAMES; i++ ) {

		out.push ( stock::list < uint8_t > ( ) );

		if ( look.codec == films::track_codec::AV1 )
			coded_packet_av1 ( state, i, look, out.back ( ) );
		else if ( look.codec == films::track_codec::VP8 )
			coded_packet_vp8 ( state, i, look, out.back ( ) );
		else
			coded_packet ( state, i, look, out.back ( ) );

	}

}

const tests::coded_look tests::coded_looks [ PACKED_FILMS_TESTS_LOOKS ] = {

	{ 96, 80, 8, 1, 1, 1, { 0x208297A0u, 0x939F4DC5u, 0xD107FB84u, 0x1E7DE027u, 0xB4F508BDu, 0x284868EEu } },
	{ 77, 51, 8, 0, 0, 1, { 0xFA241C64u, 0x1840016Cu, 0x2324D84Fu, 0xB7772C86u, 0xE0AE2176u, 0xE44E6127u } },
	{ 72, 40, 10, 1, 1, 1, { 0x5517214Cu, 0xC795A03Fu, 0xD543D708u, 0xA239F833u, 0x0DD12AE2u, 0x13D17E9Du } },
	{ 64, 64, 12, 1, 1, 1, { 0x4B4AA9BEu, 0x1E58B5D2u, 0xD9CCECD7u, 0x346BF502u, 0x9829FFBAu, 0xC8E46238u } }

};

const tests::coded_look tests::coded_looks_av1 [ PACKED_FILMS_TESTS_LOOKS ] = {

	{ 96, 80, 8, 1, 1, 29, { 0x549AC69Au, 0x063A833Fu, 0xD1F785B4u, 0x231B8F49u, 0xF5B6E96Cu, 0x0FC32710u }, films::track_codec::AV1 },
	{ 77, 51, 8, 0, 0, 23, { 0x7DFBD478u, 0x4911B616u, 0xC1CCF0CFu, 0x98DB7B64u, 0xDBC70898u, 0xBD44D6A5u }, films::track_codec::AV1 },
	{ 72, 40, 10, 1, 1, 9, { 0x2DB10BE1u, 0x70836991u, 0xE0E4BEDFu, 0x0D4D0D10u, 0x95658538u, 0xFAE5998Bu }, films::track_codec::AV1 },
	{ 64, 64, 12, 1, 1, 10, { 0x7BC8F65Bu, 0x550F1F48u, 0x9132AB55u, 0x47F33877u, 0xA9B91C38u, 0xC8C52995u }, films::track_codec::AV1 }

};

const tests::coded_look tests::coded_looks_vp8 [ PACKED_FILMS_TESTS_LOOKS ] = {

	{ 96, 80, 8, 1, 1, 1, { 0xCC71921Fu, 0x06CCB8AFu, 0xDFB3AF58u, 0xFB2BC184u, 0xEF6C65A1u, 0x232B53CBu }, films::track_codec::VP8, 0 },
	{ 77, 51, 8, 1, 1, 2, { 0x572B2909u, 0x93685657u, 0xA51865CFu, 0xC5756EA4u, 0x8B848DC8u, 0x88BD16BDu }, films::track_codec::VP8, 1 },
	{ 72, 40, 8, 1, 1, 3, { 0xBFBD151Au, 0x06B5726Fu, 0x94A25AA0u, 0xBD7411D7u, 0xA0D70A1Du, 0x2D2A8787u }, films::track_codec::VP8, 2 },
	{ 64, 64, 8, 1, 1, 4, { 0xA0BE1784u, 0x0C870BBFu, 0x79E1E336u, 0xA0002925u, 0x4970BDB9u, 0x60A754DFu }, films::track_codec::VP8, 3 }

};

void tests::coded_big ( uint64_t value, int32_t count, stock::list < uint8_t >& out ) {

	for ( int32_t i = count - 1; i >= 0; i-- )
		out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

}

void tests::coded_little ( uint64_t value, int32_t count, stock::list < uint8_t >& out ) {

	for ( int32_t i = 0; i < count; i++ )
		out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

}

void tests::coded_part ( uint32_t id, const stock::list < uint8_t >& inside, stock::list < uint8_t >& out ) {

	coded_big ( id, id > 0xffffff ? 4 : id > 0xffff ? 3 : id > 0xff ? 2 : 1, out );
	coded_big ( ( 1ull << 56 ) | static_cast < uint64_t > ( inside.count ( ) ), 8, out );
	out.add ( inside.data ( ), inside.count ( ) );

}

void tests::coded_whole ( uint32_t id, uint64_t value, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > inside;

	coded_big ( value, 8, inside );
	coded_part ( id, inside, out );

}

void tests::coded_words ( uint32_t id, const char* words, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > inside;

	inside.add ( reinterpret_cast < const uint8_t* > ( words ), stock::length ( words ) );
	coded_part ( id, inside, out );

}

void tests::coded_block ( int32_t track, int32_t at, bool key, bool simple, const stock::list < uint8_t >& bytes, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > inside;

	inside.push ( static_cast < uint8_t > ( 0x80 | track ) );
	coded_big ( static_cast < uint64_t > ( at ), 2, inside );
	inside.push ( simple && key ? 0x80 : 0 );
	inside.add ( bytes.data ( ), bytes.count ( ) );
	coded_part ( simple ? 0xA3 : 0xA1, inside, out );

}

void tests::coded_ivf ( const coded_look& look, const coded_film& film, stock::list < uint8_t >& out ) {

	out.add ( reinterpret_cast < const uint8_t* > ( "DKIF" ), 4 );
	coded_little ( 0, 2, out );
	coded_little ( 32, 2, out );
	out.add ( reinterpret_cast < const uint8_t* > ( coded_name ( look, "VP80", "VP90", "AV01" ) ), 4 );
	coded_little ( static_cast < uint64_t > ( look.width ), 2, out );
	coded_little ( static_cast < uint64_t > ( look.height ), 2, out );
	coded_little ( 10, 4, out );
	coded_little ( 1, 4, out );
	coded_little ( static_cast < uint64_t > ( film.pictures.count ( ) ), 8, out );

	for ( int32_t i = 0; i < film.pictures.count ( ); i++ ) {

		coded_little ( static_cast < uint64_t > ( film.pictures [ i ].count ( ) ), 4, out );
		coded_little ( static_cast < uint64_t > ( i ), 8, out );
		out.add ( film.pictures [ i ].data ( ), film.pictures [ i ].count ( ) );

	}

}

void tests::coded_webm ( const coded_look& look, const coded_film& film, bool plain, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > one;
	stock::list < uint8_t > two;
	stock::list < uint8_t > three;

	coded_words ( 0x4282, "webm", one );
	coded_part ( 0x1A45DFA3, one, out );
	coded_big ( 0x1853806701ffffffull, 8, out );
	coded_big ( 0xffffffffull, 4, out );
	one.clear ( );
	coded_whole ( 0x2AD7B1, 1000, one );

	if ( film.length > 0.0 )
		coded_whole ( 0x4489, __builtin_bit_cast ( uint64_t, film.length * 1.0e6 ), one );

	coded_part ( 0x1549A966, one, out );
	coded_whole ( 0xD7, 1, two );
	coded_whole ( 0x83, 1, two );
	coded_words ( 0x86, coded_name ( look, "V_VP8", "V_VP9", "V_AV1" ), two );
	coded_whole ( 0xB0, static_cast < uint64_t > ( look.width ), three );
	coded_whole ( 0xBA, static_cast < uint64_t > ( look.height ), three );

	if ( !film.clear.empty ( ) )
		coded_whole ( 0x53C0, 1, three );

	coded_part ( 0xE0, three, two );
	one.clear ( );
	coded_part ( 0xAE, two, one );

	if ( film.channels > 0 ) {

		two.clear ( );
		three.clear ( );
		coded_whole ( 0xD7, 2, two );
		coded_whole ( 0x83, 2, two );
		coded_words ( 0x86, film.codec, two );

		if ( film.delay > 0 )
			coded_whole ( 0x56AA, static_cast < uint64_t > ( film.delay ) * 1000000000 / PACKED_FILMS_TESTS_RATE, two );

		if ( !film.setup.empty ( ) )
			coded_part ( 0x63A2, film.setup, two );

		coded_big ( 0xB5880000ull, 4, three );
		three.cut ( 2 );
		coded_big ( 0x40E7700000000000ull, 8, three );
		coded_whole ( 0x9F, static_cast < uint64_t > ( film.channels ), three );
		coded_whole ( 0x6264, 16, three );
		coded_part ( 0xE1, three, two );
		coded_part ( 0xAE, two, one );

	}

	coded_part ( 0x1654AE6B, one, out );

	for ( int32_t i = 0; i < film.pictures.count ( ); i++ ) {

		coded_big ( 0x1F43B67501ffffffull, 8, out );
		coded_big ( 0xffffffffull, 4, out );
		coded_whole ( 0xE7, static_cast < uint64_t > ( i ) * 100000, out );

		if ( !plain ) {

			coded_block ( 1, 0, i % PACKED_FILMS_TESTS_FRAMES == 0, true, film.pictures [ i ], out );

			continue;

		}

		one.clear ( );
		coded_block ( 1, 0, i == 0, false, film.pictures [ i ], one );

		if ( i > 0 )
			coded_whole ( 0xFB, 1, one );

		if ( !film.clear.empty ( ) ) {

			two.clear ( );
			three.clear ( );
			coded_whole ( 0xEE, 1, three );
			coded_part ( 0xA5, film.clear [ i ], three );
			coded_part ( 0xA6, three, two );
			coded_part ( 0x75A1, two, one );

		}

		coded_part ( 0xA0, one, out );

	}

	for ( int32_t i = 0; i < film.heard.count ( ); i++ ) {

		int64_t moment = film.heard_at [ i ] * 1000000 / PACKED_FILMS_TESTS_RATE;

		coded_big ( 0x1F43B67501ffffffull, 8, out );
		coded_big ( 0xffffffffull, 4, out );
		coded_whole ( 0xE7, static_cast < uint64_t > ( film.coarse ? ( moment + 500 ) / 1000 * 1000 : moment ), out );
		coded_block ( 2, 0, true, true, film.heard [ i ], out );

	}

}

void tests::coded_box_add ( const char* name, const stock::list < uint8_t >& inside, stock::list < uint8_t >& out ) {

	coded_big ( static_cast < uint64_t > ( inside.count ( ) ) + 8, 4, out );
	out.add ( reinterpret_cast < const uint8_t* > ( name ), 4 );
	out.add ( inside.data ( ), inside.count ( ) );

}

void tests::coded_mp4_track ( const coded_look& look, const coded_film& film, bool heard, bool parts, uint32_t start, stock::list < uint8_t >& out ) {

	const stock::list < stock::list < uint8_t > >& packets = heard ? film.heard : film.pictures;
	uint32_t count = parts ? 0u : static_cast < uint32_t > ( packets.count ( ) );
	stock::list < uint8_t > track;
	stock::list < uint8_t > media;
	stock::list < uint8_t > table;
	stock::list < uint8_t > one;
	stock::list < uint8_t > two;

	coded_big ( 0, 12, one );
	coded_big ( heard ? 2 : 1, 4, one );
	coded_big ( 0, 8, one );
	coded_box_add ( "tkhd", one, track );
	one.clear ( );
	coded_big ( 0, 12, one );
	coded_big ( heard ? PACKED_FILMS_TESTS_RATE : 10, 4, one );
	coded_big ( 0, 8, one );
	coded_box_add ( "mdhd", one, media );
	one.clear ( );
	coded_big ( 0, 8, one );
	one.add ( reinterpret_cast < const uint8_t* > ( heard ? "soun" : "vide" ), 4 );
	coded_box_add ( "hdlr", one, media );
	one.clear ( );
	coded_big ( 0, 8, one );

	if ( heard ) {

		coded_big ( 0, 8, one );
		coded_big ( static_cast < uint64_t > ( film.channels ), 2, one );
		coded_big ( 16, 2, one );
		coded_big ( 0, 4, one );
		coded_big ( static_cast < uint64_t > ( PACKED_FILMS_TESTS_RATE ) << 16, 4, one );

	} else {

		coded_big ( 0, 16, one );
		coded_big ( static_cast < uint64_t > ( look.width ), 2, one );
		coded_big ( static_cast < uint64_t > ( look.height ), 2, one );
		one.add ( track.data ( ), 0 );

		while ( one.count ( ) < 78 )
			one.push ( 0 );

	}

	coded_big ( 1, 8, two );
	coded_box_add ( heard ? "sowt" : coded_name ( look, "vp08", "vp09", "av01" ), one, two );
	coded_box_add ( "stsd", two, table );
	one.clear ( );
	coded_big ( 1, 8, one );
	coded_big ( heard ? count * static_cast < uint32_t > ( PACKED_FILMS_TESTS_STEP ) : count, 4, one );
	coded_big ( 1, 4, one );
	coded_box_add ( "stts", one, table );
	one.clear ( );
	coded_big ( 1, 8, one );
	coded_big ( 1, 4, one );
	coded_big ( heard ? static_cast < uint32_t > ( PACKED_FILMS_TESTS_STEP ) : 1, 4, one );
	coded_big ( 1, 4, one );
	coded_box_add ( "stsc", one, table );
	one.clear ( );
	coded_big ( 0, 4, one );
	coded_big ( heard ? static_cast < uint32_t > ( film.channels ) * 2 : 0, 4, one );
	coded_big ( heard ? count * static_cast < uint32_t > ( PACKED_FILMS_TESTS_STEP ) : count, 4, one );

	for ( uint32_t i = 0; i < count && !heard; i++ )
		coded_big ( static_cast < uint64_t > ( packets [ static_cast < int32_t > ( i ) ].count ( ) ), 4, one );

	coded_box_add ( "stsz", one, table );
	one.clear ( );
	coded_big ( 0, 4, one );
	coded_big ( count, 4, one );

	for ( uint32_t i = 0; i < count; i++ ) {

		coded_big ( start, 4, one );
		start += static_cast < uint32_t > ( packets [ static_cast < int32_t > ( i ) ].count ( ) );

	}

	coded_box_add ( "stco", one, table );

	if ( !heard ) {

		one.clear ( );
		coded_big ( 1, 8, one );
		coded_big ( 1, 4, one );
		coded_box_add ( "stss", one, table );

	}

	one.clear ( );
	coded_box_add ( "stbl", table, one );
	coded_box_add ( "minf", one, media );
	coded_box_add ( "mdia", media, track );
	coded_box_add ( "trak", track, out );

}

void tests::coded_mp4 ( const coded_look& look, const coded_film& film, bool parts, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > one;
	stock::list < uint8_t > two;
	uint32_t pictures = 0;

	one.add ( reinterpret_cast < const uint8_t* > ( "isom0000" ), 8 );
	coded_box_add ( "ftyp", one, out );
	one.clear ( );

	for ( const stock::list < uint8_t >& each : film.pictures )
		one.add ( each.data ( ), each.count ( ) );

	pictures = static_cast < uint32_t > ( one.count ( ) );

	for ( const stock::list < uint8_t >& each : film.heard )
		one.add ( each.data ( ), each.count ( ) );

	uint32_t start = static_cast < uint32_t > ( out.count ( ) ) + 8;

	if ( !parts )
		coded_box_add ( "mdat", one, out );

	one.clear ( );
	coded_big ( 0, 12, one );
	coded_big ( 1000, 4, one );
	coded_big ( parts ? 0 : 600, 4, one );
	coded_big ( 0, 12, one );
	coded_box_add ( "mvhd", one, two );
	coded_mp4_track ( look, film, false, parts, start, two );

	if ( film.channels > 0 )
		coded_mp4_track ( look, film, true, parts, start + pictures, two );

	if ( parts ) {

		stock::list < uint8_t > usual;

		one.clear ( );
		coded_big ( 0, 4, one );
		coded_big ( 1, 4, one );
		coded_big ( 1, 4, one );
		coded_big ( 1, 4, one );
		coded_big ( 0, 4, one );
		coded_big ( 0x10000, 4, one );
		coded_box_add ( "trex", one, usual );
		coded_box_add ( "mvex", usual, two );

	}

	coded_box_add ( "moov", two, out );

	for ( int32_t i = 0; parts && i < film.pictures.count ( ); i += 2 ) {

		stock::list < uint8_t > whole;
		stock::list < uint8_t > held;

		one.clear ( );
		two.clear ( );
		coded_big ( 0x20000, 4, one );
		coded_big ( 1, 4, one );
		coded_box_add ( "tfhd", one, two );
		one.clear ( );
		coded_big ( 0, 4, one );
		coded_big ( static_cast < uint64_t > ( i ), 4, one );
		coded_box_add ( "tfdt", one, two );
		one.clear ( );
		coded_big ( i == 0 ? 0x205 : 0x201, 4, one );
		coded_big ( 2, 4, one );
		coded_big ( i == 0 ? 88 : 84, 4, one );

		if ( i == 0 )
			coded_big ( 0x2000000, 4, one );

		for ( int32_t k = i; k < i + 2; k++ ) {

			coded_big ( static_cast < uint64_t > ( film.pictures [ k ].count ( ) ), 4, one );
			held.add ( film.pictures [ k ].data ( ), film.pictures [ k ].count ( ) );

		}

		coded_box_add ( "trun", one, two );
		coded_box_add ( "traf", two, whole );
		coded_box_add ( "moof", whole, out );
		coded_box_add ( "mdat", held, out );

	}

}

void tests::coded_make ( coded_box in, const coded_look& look, const coded_film& film, stock::list < uint8_t >& out ) {

	out.clear ( );

	switch ( in ) {

		case coded_box::IVF: coded_ivf ( look, film, out ); break;
		case coded_box::WEBM: coded_webm ( look, film, false, out ); break;
		case coded_box::MKV: coded_webm ( look, film, true, out ); break;
		case coded_box::MP4: coded_mp4 ( look, film, false, out ); break;
		case coded_box::MP4_PARTS: coded_mp4 ( look, film, true, out ); break;
		default: break;

	}

}

void tests::coded_plain_sound ( coded_film& film ) {

	film.codec = "A_PCM/INT/LIT";
	film.channels = 2;

	for ( int32_t i = 0; i < PACKED_FILMS_TESTS_FRAMES; i++ ) {

		film.heard.push ( stock::list < uint8_t > ( ) );
		film.heard_at.push ( i * PACKED_FILMS_TESTS_STEP );

		for ( int32_t k = 0; k < PACKED_FILMS_TESTS_STEP; k++ ) {

			coded_little ( static_cast < uint64_t > ( i * PACKED_FILMS_TESTS_STEP + k ), 2, film.heard.back ( ) );
			coded_little ( static_cast < uint64_t > ( -k ), 2, film.heard.back ( ) );

		}

	}

}

bool tests::coded_vorbis_sound ( coded_film& film, sound::clip& wanted, stock::text& why ) {

	sound::clip tone;
	sound::ogg_stream pages;
	sound::vorbis_decoder decoder;
	stock::list < uint8_t > bytes;

	if ( !tone.make ( 2, PACKED_FILMS_TESTS_RATE, PACKED_FILMS_TESTS_FRAMES * PACKED_FILMS_TESTS_STEP ) )
		return false;

	for ( int32_t i = 0; i < tone.frames; i++ ) {

		tone.plane ( 0 ) [ i ] = stock::sin ( static_cast < float > ( i % 960 ) * 0.0654498f ) * 0.4f;
		tone.plane ( 1 ) [ i ] = stock::sin ( static_cast < float > ( i % 480 ) * 0.1308997f ) * static_cast < float > ( i % 9000 ) / 20000.0f;

	}

	if ( !sound::encoding_ogg ( tone, 6, bytes ) || !sound::decoding_ogg ( bytes.data ( ), bytes.count ( ), wanted, why ) || !sound::ogg_read ( bytes.data ( ), bytes.count ( ), pages, why ) || pages.packets.count ( ) < 4 )
		return false;

	const uint8_t* base = pages.bytes.data ( );
	const sound::ogg_packet* packets = pages.packets.data ( );

	film.codec = "A_VORBIS";
	film.channels = 2;
	film.setup.push ( 2 );

	for ( int32_t i = 0; i < 2; i++ ) {

		int32_t left = packets [ i ].size;

		for ( ; left >= 255; left -= 255 )
			film.setup.push ( 255 );

		film.setup.push ( static_cast < uint8_t > ( left ) );

	}

	for ( int32_t i = 0; i < 3; i++ )
		film.setup.add ( base + packets [ i ].from, packets [ i ].size );

	if ( !sound::decoding_start ( decoder, base + packets [ 0 ].from, packets [ 0 ].size, base + packets [ 1 ].from, packets [ 1 ].size, base + packets [ 2 ].from, packets [ 2 ].size, why ) )
		return false;

	for ( int32_t i = 3; i < pages.packets.count ( ); i++ ) {

		film.heard.push ( stock::list < uint8_t > ( ) );
		film.heard.back ( ).add ( base + packets [ i ].from, packets [ i ].size );
		film.heard_at.push ( decoder.frames );
		sound::decoding_packet ( decoder, base + packets [ i ].from, packets [ i ].size );

	}

	return true;

}

uint32_t tests::coded_sum ( const films::frame& of ) {

	uint32_t sum = 0;

	for ( int32_t p = 0; p < 3; p++ )
		sum = stock::crc32 ( of.planes [ p ].bytes.data ( ), of.planes [ p ].bytes.count ( ), sum );

	return sum;

}

bool tests::coded_match ( const coded_look& look, int32_t threads, stock::text& said ) {

	stock::list < stock::list < uint8_t > > packets;
	films::coded_decoder of;
	films::track from;
	jobs::pool on;
	stock::text why;
	int32_t same = 0;

	coded_stream ( look, packets );
	from.codec = look.codec;
	on.start ( threads );

	for ( int32_t i = 0; i < PACKED_FILMS_TESTS_FRAMES; i++ ) {

		const films::raw_picture* made = films::coded_decode ( of, from, false, packets [ i ], on, why );
		uint32_t sum = 0;

		for ( int32_t p = 0; made && p < 3; p++ ) {

			int32_t wide = p == 0 ? made->width : ( made->width + made->across ) >> made->across;
			int32_t high = p == 0 ? made->height : ( made->height + made->down ) >> made->down;
			stock::list < uint8_t > row;

			for ( int32_t y = 0; y < high; y++ ) {

				const uint16_t* at = made->planes [ p ].data ( ) + static_cast < int64_t > ( y ) * made->strides [ p ];

				row.clear ( );

				for ( int32_t x = 0; x < wide; x++ )
					coded_little ( at [ x ], made->depth > 8 ? 2 : 1, row );

				sum = stock::crc32 ( row.data ( ), row.count ( ), sum );

			}

		}

		same += made && sum == look.sums [ i ] ? 1 : 0;

	}

	on.stop ( );
	films::coded_leave ( of );
	said = stock::writer ( ).number ( same ).add ( " of " ).number ( PACKED_FILMS_TESTS_FRAMES ).add ( " pictures of " ).number ( look.width ).letter ( 'x' ).number ( look.height ).add ( " in " ).number ( look.depth ).add ( " bits are those " ).add ( look.codec == films::track_codec::AV1 ? "libaom makes" : "libvpx and ffmpeg make" ).add ( why.empty ( ) ? "" : "; " ).add ( why ).take ( );

	return same == PACKED_FILMS_TESTS_FRAMES;

}

void tests::vp9_pictures_match_other_decoders ( check& report ) {

	for ( int32_t k = 0; k < PACKED_FILMS_TESTS_LOOKS * 2; k++ ) {

		stock::text said;
		bool fine = coded_match ( coded_looks [ k % PACKED_FILMS_TESTS_LOOKS ], k < PACKED_FILMS_TESTS_LOOKS ? 1 : 3, said );

		report.expect ( fine, said.get ( ) );

	}

}

void tests::av1_pictures_match_other_decoders ( check& report ) {

	for ( int32_t k = 0; k < PACKED_FILMS_TESTS_LOOKS * 2; k++ ) {

		stock::text said;
		bool fine = coded_match ( coded_looks_av1 [ k % PACKED_FILMS_TESTS_LOOKS ], k < PACKED_FILMS_TESTS_LOOKS ? 1 : 3, said );

		report.expect ( fine, said.get ( ) );

	}

}

void tests::vp8_pictures_match_other_decoders ( check& report ) {

	for ( int32_t k = 0; k < PACKED_FILMS_TESTS_LOOKS * 2; k++ ) {

		stock::text said;
		bool fine = coded_match ( coded_looks_vp8 [ k % PACKED_FILMS_TESTS_LOOKS ], k < PACKED_FILMS_TESTS_LOOKS ? 1 : 3, said );

		report.expect ( fine, said.get ( ) );

	}

}

void tests::vp8_pictures_are_the_ones_their_writer_kept ( check& report ) {

	const int32_t steps [ 3 ] = { 0, 40, 127 };
	jobs::pool on;

	on.start ( 2 );

	for ( int32_t step : steps ) {

		video::vp8_writer from;
		films::vp8_decoder* of = films::vp8_open ( );
		stock::list < uint8_t > rgba;
		stock::list < uint8_t > bytes;
		stock::text why;
		bool same = video::vp8_begin ( from, VP8_TEST_WIDTH, VP8_TEST_HEIGHT );

		for ( int32_t i = 0; i < 8 && same; i++ ) {

			vp8_scene ( VP8_TEST_WIDTH, VP8_TEST_HEIGHT, static_cast < float > ( i ), rgba );
			same = video::vp8_write ( from, rgba.data ( ), step, i == 0 || i == 5, on, bytes );

			const films::raw_picture* made = same ? films::vp8_decode ( *of, bytes.data ( ), bytes.count ( ), on, why ) : nullptr;

			same = made && made->width == VP8_TEST_WIDTH && made->height == VP8_TEST_HEIGHT;

			for ( int32_t p = 0; same && p < 3; p++ )
				for ( int32_t y = 0; y < ( p == 0 ? VP8_TEST_HEIGHT : VP8_TEST_HEIGHT / 2 ); y++ )
					for ( int32_t x = 0; x < ( p == 0 ? VP8_TEST_WIDTH : VP8_TEST_WIDTH / 2 ); x++ )
						same = same && made->planes [ p ] [ y * made->strides [ p ] + x ] == *from.before [ p ].place ( x, y );

		}

		films::vp8_close ( of );
		report.expect ( same, stock::writer ( ).add ( "a film written at step " ).number ( step ).add ( " shows what its writer kept" ).add ( why.empty ( ) ? "" : "; " ).add ( why ).take ( ).get ( ) );

	}

	on.stop ( );

}

void tests::vp8_films_pass_over_hidden_pictures ( check& report ) {

	const coded_look& look = coded_looks_vp8 [ 0 ];
	films_bench bench;
	coded_film film;
	stock::list < uint8_t > bytes;
	films::reader from;
	films::frame one;
	jobs::pool on;
	stock::text why;

	if ( !films_bench_start ( bench, report ) )
		return;

	coded_stream ( look, film.pictures );
	film.pictures [ 2 ] [ 0 ] = static_cast < uint8_t > ( film.pictures [ 2 ] [ 0 ] & ~16 );
	coded_ivf ( look, film, bytes );

	stock::text path = stock::path_join ( bench.root, "hidden.ivf" );

	os::file_save ( path, bytes );
	on.start ( 1 );

	if ( report.expect ( films::reader_open ( from, path, 0.0, why ), why.get ( ) ) ) {

		report.same ( from.frames, PACKED_FILMS_TESTS_FRAMES - 1, "a picture that is only drawn from is not one of the film's" );
		report.expect ( films::reader_read ( from, 2, on, one, why ) && coded_sum ( one ) == look.sums [ 3 ], "and the ones after it are drawn from it" );

	}

	on.stop ( );

}

void tests::vp8_survives_damage ( check& report ) {

	stock::random_state dice = stock::random_seeded ( 0x5208ull );
	stock::list < stock::list < uint8_t > > packets [ PACKED_FILMS_TESTS_LOOKS ];
	jobs::pool on;
	int32_t refused = 0;
	bool told = true;

	on.start ( 1 );

	for ( int32_t k = 0; k < PACKED_FILMS_TESTS_LOOKS; k++ ) {

		coded_look look = coded_looks_vp8 [ k ];

		look.width = 40;
		look.height = 24;
		coded_stream ( look, packets [ k ] );

	}

	for ( int32_t round = 0; round < PACKED_FILMS_TESTS_DAMAGED; round++ ) {

		films::vp8_decoder* of = films::vp8_open ( );

		for ( int32_t i = 0; i < 3; i++ ) {

			stock::list < uint8_t > bytes = packets [ round % PACKED_FILMS_TESTS_LOOKS ] [ i ];
			uint32_t size = static_cast < uint32_t > ( bytes.count ( ) );
			stock::text why;

			if ( i == round / 4 % 3 )
				for ( uint32_t n = 0, count = 1 + stock::random_below ( dice, 5 ); n < count; n++ )
					bytes [ static_cast < int32_t > ( stock::random_below ( dice, round % 2 == 0 ? 60 : size ) ) ] = static_cast < uint8_t > ( stock::random_next ( dice ) );

			if ( i == round / 4 % 3 && round % 9 == 0 )
				bytes.cut ( static_cast < int32_t > ( stock::random_below ( dice, size ) ) );

			if ( bytes.count ( ) > 9 && ( bytes [ 0 ] & 1 ) == 0 ) {

				bytes [ 7 ] &= 1;
				bytes [ 9 ] &= 1;

			}

			if ( !films::vp8_decode ( *of, bytes.data ( ), bytes.count ( ), on, why ) && of->head.show ) {

				refused++;
				told = told && !why.empty ( );

			}

		}

		films::vp8_close ( of );

	}

	on.stop ( );
	report.expect ( told && refused > PACKED_FILMS_TESTS_DAMAGED / 20, stock::writer ( ).add ( "damaged pictures are refused with a reason or shown as far as they go, " ).number ( refused ).add ( " of " ).number ( PACKED_FILMS_TESTS_DAMAGED * 3 ).add ( " refused" ).take ( ).get ( ) );

}

void tests::av1_films_start_from_what_their_file_says ( check& report ) {

	const coded_look& look = coded_looks_av1 [ 0 ];
	stock::list < stock::list < uint8_t > > packets;
	films::av1_decoder* of = films::av1_open ( );
	jobs::pool on;
	stock::text why;

	coded_stream ( look, packets );

	const uint8_t* first = packets [ 0 ].data ( );
	int32_t size = packets [ 0 ].count ( );
	int32_t told = 4 + first [ 3 ];
	stock::list < uint8_t > setup;
	const uint8_t head [ 4 ] = { 0x81, 0, 0, 0 };

	report.expect ( films::av1_begins ( first, size ) && films::av1_begins ( first, told + 8 ) && !films::av1_begins ( packets [ 1 ].data ( ), packets [ 1 ].count ( ) ) && !films::av1_begins ( first, told ), "a packet that a film can start from is told by its first bytes" );
	on.start ( 1 );
	report.expect ( !films::av1_decode ( *of, first + told, size - told, on, why ) && !why.empty ( ), stock::writer ( ).add ( "without its description nothing is shown: " ).add ( why ).take ( ).get ( ) );
	films::av1_close ( of );
	of = films::av1_open ( );
	setup.add ( head, 4 );
	setup.add ( first + 2, told - 2 );
	films::av1_setup ( *of, setup.data ( ), setup.count ( ) );
	why = stock::text ( );
	report.expect ( films::av1_decode ( *of, first + told, size - told, on, why ) != nullptr, why.empty ( ) ? "the description may stand in the file's head" : why.get ( ) );
	on.stop ( );
	films::av1_close ( of );

}

void tests::coded_films_play_from_every_container ( check& report ) {

	coded_play ( report, coded_looks [ 0 ] );
	coded_play ( report, coded_looks_av1 [ 0 ] );
	coded_play ( report, coded_looks_vp8 [ 0 ] );

}

void tests::coded_play ( check& report, const coded_look& look ) {

	const char* const names [ static_cast < int32_t > ( coded_box::COUNT ) ] = { "shot.ivf", "shot.webm", "shot.mkv", "shot.mp4", "parts.mp4" };
	const int32_t order [ 10 ] = { 0, 1, 2, 3, 4, 5, 2, 5, 0, 4 };
	films_bench bench;
	coded_film film;

	if ( !films_bench_start ( bench, report ) )
		return;

	coded_stream ( look, film.pictures );
	coded_plain_sound ( film );

	for ( int32_t k = 0; k < static_cast < int32_t > ( coded_box::COUNT ); k++ ) {

		stock::text path = stock::path_join ( bench.root, names [ k ] );
		stock::list < uint8_t > bytes;
		films::reader from;
		films::frame one;
		jobs::pool on;
		stock::text why;
		int32_t same = 0;

		coded_make ( static_cast < coded_box > ( k ), look, film, bytes );
		os::file_save ( path, bytes );
		on.start ( 2 );

		bool fine = films::reader_open ( from, path, 0.0, why );

		if ( report.expect ( fine, fine ? "it opens" : why.get ( ) ) ) {

			for ( int32_t which : order )
				same += films::reader_read ( from, which, on, one, why ) && coded_sum ( one ) == look.sums [ which ] ? 1 : 0;

			report.expect ( from.frames == PACKED_FILMS_TESTS_FRAMES && from.shape.width == look.width && from.shape.height == look.height && stock::abs ( from.length - 0.6 ) < 0.0001 && same == 10, stock::writer ( ).add ( coded_name ( look, "VP8 in ", "VP9 in ", "AV1 in " ) ).add ( names [ k ] ).add ( ": " ).number ( from.frames ).add ( " frames, " ).fixed ( from.length, 4 ).add ( " s, " ).number ( same ).add ( " of 10 right, in order and out of it" ).take ( ).get ( ) );
			report.expect ( films::reader_at ( from, 0.35 ) == 3 && films::reader_at ( from, 9.0 ) == 5, "a time finds its frame" );

		}

		on.stop ( );

		if ( !fine || k == static_cast < int32_t > ( coded_box::IVF ) || k == static_cast < int32_t > ( coded_box::MP4_PARTS ) )
			continue;

		float left [ 300 ] = { };
		float right [ 300 ] = { };
		float* planes [ 2 ] = { left, right };
		bool heard = from.channels == 2 && from.sample_rate == PACKED_FILMS_TESTS_RATE && from.samples == PACKED_FILMS_TESTS_FRAMES * PACKED_FILMS_TESTS_STEP;
		int64_t starts [ 3 ] = { 0, 14300, 4700 };

		for ( int64_t start : starts ) {

			heard = heard && films::reader_sound ( from, start, planes, 300 ) == 300;

			for ( int32_t i = 0; i < 300 && heard; i++ )
				heard = left [ i ] == static_cast < float > ( start + i ) / 32768.0f && right [ i ] == static_cast < float > ( -( ( start + i ) % PACKED_FILMS_TESTS_STEP ) ) / 32768.0f;

		}

		report.expect ( heard, stock::writer ( ).add ( names [ k ] ).add ( ": its sound is there from any moment, " ).number ( from.samples ).add ( " samples " ).add ( from.unheard ).take ( ).get ( ) );

	}

}

void tests::coded_films_keep_what_is_clear ( check& report ) {

	films_bench bench;
	coded_film film;
	coded_look look = coded_looks [ 0 ];
	stock::list < uint8_t > bytes;
	films::reader from;
	films::frame one;
	films::frame alone;
	jobs::pool on;
	stock::text why;
	bool same = true;

	if ( !films_bench_start ( bench, report ) )
		return;

	coded_stream ( look, film.pictures );
	look.seed = 7;
	coded_stream ( look, film.clear );
	coded_webm ( look, film, true, bytes );
	os::file_save ( stock::path_join ( bench.root, "clear.webm" ), bytes );
	film.pictures = stock::move ( film.clear );
	film.clear.clear ( );
	bytes.clear ( );
	coded_ivf ( look, film, bytes );
	os::file_save ( stock::path_join ( bench.root, "alone.ivf" ), bytes );
	on.start ( 1 );

	films::reader other;
	bool fine = films::reader_open ( from, stock::path_join ( bench.root, "clear.webm" ), 0.0, why ) && films::reader_open ( other, stock::path_join ( bench.root, "alone.ivf" ), 0.0, why );

	if ( report.expect ( fine && from.shape.alpha, fine ? "a film can be clear" : why.get ( ) ) ) {

		for ( int32_t i = PACKED_FILMS_TESTS_FRAMES - 1; i >= 0; i-- ) {

			same = same && films::reader_read ( from, i, on, one, why ) && films::reader_read ( other, i, on, alone, why );
			same = same && coded_sum ( one ) == look.sums [ i ] && stock::bytes_equal ( one.planes [ FRAME_ALPHA ].bytes.data ( ), alone.planes [ 0 ].bytes.data ( ), alone.planes [ 0 ].bytes.count ( ) );

		}

		report.expect ( same, "what is clear comes from the second picture beside each" );

	}

	on.stop ( );

}

void tests::coded_films_are_heard ( check& report ) {

	films_bench bench;
	coded_film film;
	sound::clip wanted;
	stock::list < uint8_t > bytes;
	stock::list < float > left;
	stock::list < float > right;
	films::reader from;
	stock::text why;
	const int64_t starts [ 4 ] = { 0, 9000, 20000, 3000 };
	float worst = 0.0f;

	if ( !films_bench_start ( bench, report ) )
		return;

	coded_stream ( coded_looks [ 0 ], film.pictures );

	bool fine = coded_vorbis_sound ( film, wanted, why );

	if ( !report.expect ( fine, fine ? "a sound is packed" : why.get ( ) ) )
		return;

	coded_webm ( coded_looks [ 0 ], film, false, bytes );
	os::file_save ( stock::path_join ( bench.root, "tone.webm" ), bytes );
	fine = films::reader_open ( from, stock::path_join ( bench.root, "tone.webm" ), 0.0, why );

	if ( !report.expect ( fine && from.channels == 2, fine ? from.unheard.get ( ) : why.get ( ) ) )
		return;

	left.resize ( 3000 );
	right.resize ( 3000 );

	for ( int64_t start : starts ) {

		float* planes [ 2 ] = { left.data ( ), right.data ( ) };

		fine = fine && films::reader_sound ( from, start, planes, 3000 ) == 3000;

		for ( int32_t i = 0; i < 3000 && fine; i++ )
			worst = stock::max ( worst, stock::max ( stock::abs ( left [ i ] - wanted.plane ( 0 ) [ start + i ] ), stock::abs ( right [ i ] - wanted.plane ( 1 ) [ start + i ] ) ) );

	}

	report.expect ( fine && worst < 0.0001f, stock::writer ( ).add ( "Vorbis sound comes out as from an Ogg file from any moment, off by " ).fixed ( static_cast < double > ( worst ), 6 ).take ( ).get ( ) );

}

void tests::coded_films_start_their_sound_on_time ( check& report ) {

	const int32_t delays [ 3 ] = { 128, 312, 2000 };
	const int32_t skips [ 3 ] = { 0, 312, 2000 };
	films_bench bench;
	coded_film film;
	sound::clip wanted;
	stock::text why;

	if ( !films_bench_start ( bench, report ) )
		return;

	coded_stream ( coded_looks [ 0 ], film.pictures );

	bool fine = coded_vorbis_sound ( film, wanted, why );

	if ( !report.expect ( fine, fine ? "a sound is packed" : why.get ( ) ) )
		return;

	for ( int32_t k = 0; k < 3; k++ ) {

		coded_film late = film;
		stock::list < uint8_t > bytes;
		stock::list < float > left;
		stock::list < float > right;
		films::reader from;
		float worst = 0.0f;

		late.delay = delays [ k ];
		late.coarse = k == 0;

		for ( int32_t i = 1; k == 0 && i < late.heard_at.count ( ); i++ )
			late.heard_at [ i ] += delays [ k ];

		coded_webm ( coded_looks [ 0 ], late, false, bytes );
		os::file_save ( stock::path_join ( bench.root, "late.webm" ), bytes );
		fine = films::reader_open ( from, stock::path_join ( bench.root, "late.webm" ), 0.0, why );

		if ( !report.expect ( fine && from.channels == 2, fine ? from.unheard.get ( ) : why.get ( ) ) )
			return;

		left.resize ( 6000 );
		right.resize ( 6000 );

		for ( int32_t turn = 0; turn < 2; turn++ ) {

			float* planes [ 2 ] = { left.data ( ), right.data ( ) };

			fine = fine && films::reader_sound ( from, 20000, planes, 3000 ) == 3000 && films::reader_sound ( from, 0, planes, 6000 ) == 6000;

			for ( int32_t i = 0; i < 6000 && fine; i++ )
				worst = stock::max ( worst, stock::max ( stock::abs ( left [ i ] - wanted.plane ( 0 ) [ skips [ k ] + i ] ), stock::abs ( right [ i ] - wanted.plane ( 1 ) [ skips [ k ] + i ] ) ) );

		}

		report.expect ( fine && worst < 0.0001f, stock::writer ( ).add ( "a delay of " ).number ( delays [ k ] ).add ( " samples is taken off, off by " ).fixed ( static_cast < double > ( worst ), 6 ).take ( ).get ( ) );

	}

}

void tests::coded_films_show_every_frame_of_rounded_times ( check& report ) {

	const double rates [ 4 ] = { 24.0, 30.0, 60.0, 144.0 };

	for ( double rate : rates ) {

		films::reader from;
		int32_t right = 0;

		from.frames = 1000;
		from.rate = rate;

		for ( int32_t i = 0; i < from.frames; i++ )
			from.starts.push ( stock::floor ( i * 1000.0 / rate + 0.5 ) / 1000.0 );

		for ( int32_t i = 0; i < from.frames; i++ )
			right += films::reader_at ( from, i / rate ) == i ? 1 : 0;

		report.same ( right, from.frames, "a film whose times are kept in whole milliseconds shows each frame once" );

	}

}

void tests::coded_films_name_what_they_cannot_read ( check& report ) {

	const char* const names [ 4 ] = { "aac.webm", "opus.webm", "aac.mp4", "h264.mp4" };
	const char* const wanted [ 3 ] = { "its sound (AAC) is left out: Lathe reads Vorbis and plain sound", "its sound (Opus) is left out: Lathe reads Vorbis and plain sound", "its sound (AAC) is left out: Lathe reads Vorbis and plain sound" };
	films_bench bench;
	coded_film film;
	films::making_state state;
	films::making_facts facts;
	stock::list < uint8_t > bytes [ 4 ];
	stock::text why;

	if ( !films_bench_start ( bench, report ) )
		return;

	coded_stream ( coded_looks [ 0 ], film.pictures );
	coded_plain_sound ( film );
	coded_mp4 ( coded_looks [ 0 ], film, false, bytes [ 2 ] );
	bytes [ 3 ] = bytes [ 2 ];
	coded_rename ( bytes [ 2 ], "sowt", "mp4a" );
	coded_rename ( bytes [ 3 ], "vp09", "avc1" );
	film.codec = "A_AAC";
	coded_webm ( coded_looks [ 0 ], film, false, bytes [ 0 ] );
	film.codec = "A_OPUS";
	coded_webm ( coded_looks [ 0 ], film, false, bytes [ 1 ] );

	for ( int32_t k = 0; k < 4; k++ )
		os::file_save ( stock::path_join ( bench.root, names [ k ] ), bytes [ k ] );

	for ( int32_t k = 0; k < 3; k++ ) {

		films::reader from;
		films::making_order order;

		order.from = stock::path_join ( bench.root, names [ k ] );
		order.to = stock::path_join ( bench.root, "made.film" );

		bool fine = films::reader_open ( from, order.from, 0.0, why );

		report.expect ( fine && from.channels == 0 && from.unheard == wanted [ k ], fine ? from.unheard.get ( ) : why.get ( ) );
		fine = films::making_run ( order, state, facts, why );
		report.expect ( fine && facts.unheard == wanted [ k ], "a film made of it says so too" );
		order.silent = true;
		report.expect ( films::making_run ( order, state, facts, why ) && facts.unheard.empty ( ), "but not when no sound was wanted" );

	}

	play::screening_state screens;
	const play::screening_file& shown = play::screening_look ( screens, stock::path_join ( bench.root, names [ 1 ] ) );

	report.expect ( shown.fine && shown.unheard == wanted [ 1 ], "and a screen that shows one knows it" );

	films::reader from;

	report.expect ( !films::reader_open ( from, stock::path_join ( bench.root, names [ 3 ] ), 0.0, why ) && why == "h264.mp4: its pictures are kept as H.264; Lathe reads VP8, VP9 and AV1", why.get ( ) );

}

void tests::coded_rename ( stock::list < uint8_t >& bytes, const char* from, const char* to ) {

	const uint8_t* old = reinterpret_cast < const uint8_t* > ( from );
	int32_t size = static_cast < int32_t > ( stock::length ( from ) );

	for ( int32_t i = 0; i + size <= bytes.count ( ); i++ )
		if ( stock::bytes_equal ( bytes.data ( ) + i, old, size ) )
			stock::bytes_copy ( bytes.data ( ) + i, to, size );

}

void tests::coded_films_survive_damage ( check& report ) {

	films_bench bench;
	coded_film film;
	coded_look look = coded_looks [ 0 ];
	coded_film newer;
	coded_look look_av1 = coded_looks_av1 [ 0 ];
	coded_film oldest;
	coded_look look_vp8 = coded_looks_vp8 [ 0 ];
	stock::list < uint8_t > whole [ static_cast < int32_t > ( coded_box::COUNT ) * 3 ];
	stock::random_state dice = stock::random_seeded ( 0xC0DEDull );
	int32_t refused = 0;
	bool told = true;

	if ( !films_bench_start ( bench, report ) )
		return;

	look.width = 32;
	look.height = 24;
	look_av1.width = 32;
	look_av1.height = 24;
	look_vp8.width = 32;
	look_vp8.height = 24;
	coded_stream ( look, film.pictures );
	coded_stream ( look_av1, newer.pictures );
	coded_stream ( look_vp8, oldest.pictures );
	coded_plain_sound ( film );

	for ( stock::list < uint8_t >& each : film.heard )
		each.cut ( 1600 );

	for ( int32_t k = 0; k < static_cast < int32_t > ( coded_box::COUNT ); k++ ) {

		coded_make ( static_cast < coded_box > ( k ), look, film, whole [ k * 3 ] );
		coded_make ( static_cast < coded_box > ( k ), look_av1, newer, whole [ k * 3 + 1 ] );
		coded_make ( static_cast < coded_box > ( k ), look_vp8, oldest, whole [ k * 3 + 2 ] );

	}

	for ( int32_t round = 0; round < PACKED_FILMS_TESTS_DAMAGED; round++ ) {

		stock::list < uint8_t > bytes = whole [ round % ( static_cast < int32_t > ( coded_box::COUNT ) * 3 ) ];
		stock::text path = stock::path_join ( bench.root, "damaged.mkv" );
		uint32_t size = static_cast < uint32_t > ( bytes.count ( ) );
		uint32_t near = round % 3 == 0 ? size : stock::min ( size, 700u );
		uint32_t from_end = round % 3 == 1 && round % 5 >= 3 ? size - near : 0;
		films::reader from;
		films::frame one;
		jobs::pool on;
		stock::text why;
		float left [ 64 ];
		float right [ 64 ];
		float* planes [ CLIP_CHANNELS_MOST ] = { left, right };

		for ( uint32_t k = 0, count = 1 + stock::random_below ( dice, 6 ); k < count; k++ )
			bytes [ static_cast < int32_t > ( from_end + stock::random_below ( dice, near ) ) ] = static_cast < uint8_t > ( stock::random_next ( dice ) );

		if ( round % 11 == 0 )
			bytes.cut ( static_cast < int32_t > ( stock::random_below ( dice, size ) ) );

		os::file_save ( path, bytes );

		bool fine = on.start ( 1 ) && films::reader_open ( from, path, 0.0, why );

		for ( int32_t i = 0; fine && i < stock::min ( from.frames, PACKED_FILMS_TESTS_FRAMES ); i++ )
			films::reader_read ( from, i, on, one, why );

		if ( fine && from.channels > 0 && from.channels <= 2 )
			films::reader_sound ( from, 1000, planes, 64 );

		on.stop ( );
		refused += fine ? 0 : 1;
		told = told && ( fine || !why.empty ( ) );

	}

	report.expect ( told && refused > PACKED_FILMS_TESTS_DAMAGED / 20, stock::writer ( ).add ( "damaged films are refused with a reason or shown as far as they go, " ).number ( refused ).add ( " of " ).number ( PACKED_FILMS_TESTS_DAMAGED ).add ( " refused" ).take ( ).get ( ) );

}

void tests::packed_films_tests ( suite& into ) {

	into.add ( "vp9_pictures_match_other_decoders", vp9_pictures_match_other_decoders );
	into.add ( "av1_pictures_match_other_decoders", av1_pictures_match_other_decoders );
	into.add ( "vp8_pictures_match_other_decoders", vp8_pictures_match_other_decoders );
	into.add ( "vp8_pictures_are_the_ones_their_writer_kept", vp8_pictures_are_the_ones_their_writer_kept );
	into.add ( "vp8_films_pass_over_hidden_pictures", vp8_films_pass_over_hidden_pictures );
	into.add ( "vp8_survives_damage", vp8_survives_damage );
	into.add ( "av1_films_start_from_what_their_file_says", av1_films_start_from_what_their_file_says );
	into.add ( "coded_films_play_from_every_container", coded_films_play_from_every_container );
	into.add ( "coded_films_keep_what_is_clear", coded_films_keep_what_is_clear );
	into.add ( "coded_films_are_heard", coded_films_are_heard );
	into.add ( "coded_films_start_their_sound_on_time", coded_films_start_their_sound_on_time );
	into.add ( "coded_films_show_every_frame_of_rounded_times", coded_films_show_every_frame_of_rounded_times );
	into.add ( "coded_films_name_what_they_cannot_read", coded_films_name_what_they_cannot_read );
	into.add ( "coded_films_survive_damage", coded_films_survive_damage );

}