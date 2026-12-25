#include "tests/basis_tests/basis_tests.h"
#include "tests/assets_tests/assets_tests.h"
#include "tests/content_tests/content_tests.h"
#include "tests/image_files_tests/image_files_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/singles_tests/singles_tests.h"
#include "tests/zstd_tests/zstd_tests.h"
#include "content/cooking/pictures/pictures.h"
#include "image/aseprite/sheet/sheet.h"
#include "image/basis/basis.h"
#include "image/decoding/decoding.h"
#include "image/blocks/astc/texels/texels.h"
#include "image/blocks/uastc/uastc.h"
#include "image/ktx/ktx.h"
#include "image/output/output.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/strings/paths/paths.h"
#include "os/files/files/files.h"
#include "workshop/shell/shell.h"
#include "workshop/views/content/content.h"
#include "world/scenes/scenes.h"

void tests::basis_putting::put ( uint32_t value, int32_t count ) {

	for ( int32_t i = 0; i < count; i++, used++ ) {

		if ( ( used & 7 ) == 0 )
			bytes.push ( 0 );

		bytes.back ( ) |= static_cast < uint8_t > ( ( ( value >> i ) & 1 ) << ( used & 7 ) );

	}

}

int32_t tests::basis_code_bits ( int32_t symbols ) {

	int32_t bits = 1;

	while ( ( 1 << bits ) < symbols )
		bits++;

	return bits;

}

void tests::basis_putting::put_code ( int32_t symbol, int32_t symbols ) {

	int32_t bits = basis_code_bits ( symbols );
	int32_t shorter = ( 1 << bits ) - symbols;
	int32_t code = symbol < shorter ? symbol : shorter + symbol;

	for ( int32_t i = symbol < shorter ? bits - 2 : bits - 1; i >= 0; i-- )
		put ( static_cast < uint32_t > ( code >> i ), 1 );

}

void tests::basis_putting::put_codes ( int32_t symbols ) {

	constexpr uint8_t order [ BASIS_LENGTH_CODES ] = { 17, 18, 19, 20, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15, 16 };
	int32_t bits = basis_code_bits ( symbols );

	put ( static_cast < uint32_t > ( symbols ), 14 );
	put ( BASIS_LENGTH_CODES, 5 );

	for ( uint8_t one : order )
		put ( one == bits || one == bits - 1 ? 1 : 0, 3 );

	for ( int32_t i = 0; i < symbols; i++ )
		put ( i < ( 1 << bits ) - symbols ? 0 : 1, 1 );

}

void tests::basis_putting::put_long ( uint32_t value, int32_t bits ) {

	do {

		uint32_t rest = value >> bits;

		put ( value & ( ( 1u << bits ) - 1u ), bits );
		put ( rest != 0 ? 1 : 0, 1 );
		value = rest;

	} while ( value != 0 );

}

int32_t tests::basis_drawing::draw ( int32_t below ) {

	return static_cast < int32_t > ( ( image_files_noise ( state ) >> 7 ) % static_cast < uint32_t > ( below ) );

}

void tests::basis_colors_draw ( basis_drawing& drawing ) {

	for ( int32_t i = 0; i < BASIS_TEST_ENDS * 4; i++ )
		drawing.ends.push ( static_cast < uint8_t > ( drawing.draw ( i % 4 == 3 ? 8 : 32 ) ) );

	for ( int32_t i = 0; i < BASIS_TEST_PICKS; i++ )
		drawing.picks.push ( static_cast < uint32_t > ( drawing.draw ( 65536 ) ) << 16 | static_cast < uint32_t > ( drawing.draw ( 65536 ) ) );

}

void tests::basis_frames_put ( basis_drawing& drawing, int32_t across, int32_t down, int32_t slices, int32_t frames ) {

	stock::list < int32_t > starts;
	stock::list < int32_t > sizes;

	for ( int32_t i = 0; i < slices * frames; i++ ) {

		drawing.back = i / slices % 4 == 0 ? 0 : slices * across * down;
		starts.push ( drawing.slice.count ( ) );
		basis_slice_put ( drawing, across, down );
		sizes.push ( drawing.slice.count ( ) - starts.back ( ) );

	}

	basis_books_put ( drawing, slices, starts.data ( ), sizes.data ( ), frames );

}

void tests::basis_file_moves ( stock::list < uint8_t >& file, int32_t frames, uint32_t every, uint32_t second ) {

	stock::write_le32 ( file.data ( ) + 32, static_cast < uint32_t > ( frames ) );
	stock::write_le32 ( file.data ( ) + 56, static_cast < uint32_t > ( file.count ( ) ) );
	stock::write_le32 ( file.data ( ) + 60, 28 );
	image::put_le32 ( file, 24 );
	image::put_bytes ( file, KTX_MOVING, 12 );
	image::put_le32 ( file, every );
	image::put_le32 ( file, second );
	image::put_le32 ( file, 0 );

}

image::status tests::basis_moving_read ( const uint8_t* data, int64_t size, image::picture& into ) {

	image::aseprite_file made;
	stock::text why;

	into.reset ( );

	if ( !image::ktx_frames ( data, size, made, why ) )
		return image::status::BAD_DATA;

	return into.create ( made.width, made.height, image::layout::RGBA8 ) ? image::status::OK : image::status::NO_MEMORY;

}

void tests::basis_books_put ( basis_drawing& drawing, int32_t slices, const int32_t* starts, const int32_t* sizes, int32_t frames ) {

	basis_putting ends;
	basis_putting picks;
	basis_putting tables;
	int32_t last [ 4 ] = { 16, 16, 16, 0 };
	uint32_t before = 0;

	for ( int32_t i = 0; i < 3; i++ )
		ends.put_codes ( 32 );

	ends.put_codes ( 8 );
	ends.put ( 0, 1 );

	for ( int32_t i = 0; i < BASIS_TEST_ENDS; i++ ) {

		ends.put_code ( ( drawing.ends [ i * 4 + 3 ] - last [ 3 ] ) & 7, 8 );

		for ( int32_t c = 0; c < 3; c++ )
			ends.put_code ( ( drawing.ends [ i * 4 + c ] - last [ c ] ) & 31, 32 );

		for ( int32_t c = 0; c < 4; c++ )
			last [ c ] = drawing.ends [ i * 4 + c ];

	}

	picks.put ( 0, 3 );
	picks.put_codes ( 256 );

	for ( int32_t i = 0; i < BASIS_TEST_PICKS; i++ ) {

		uint32_t change = drawing.picks [ i ] ^ before;

		for ( int32_t row = 0; row < 4; row++ )
			if ( i == 0 )
				picks.put ( ( change >> ( row * 8 ) ) & 255, 8 );
			else
				picks.put_code ( static_cast < int32_t > ( ( change >> ( row * 8 ) ) & 255 ), 256 );

		before = drawing.picks [ i ];

	}

	tables.put_codes ( BASIS_AGAIN + 1 );
	tables.put_codes ( BASIS_TEST_ENDS );
	tables.put_codes ( BASIS_TEST_PICKS + BASIS_TEST_RECENT + 1 );
	tables.put_codes ( BASIS_RUN_LONG + 1 );
	tables.put ( BASIS_TEST_RECENT, 13 );
	drawing.shared.clear ( );
	image::put_le16 ( drawing.shared, BASIS_TEST_ENDS );
	image::put_le16 ( drawing.shared, BASIS_TEST_PICKS );
	image::put_le32 ( drawing.shared, static_cast < uint32_t > ( ends.bytes.count ( ) ) );
	image::put_le32 ( drawing.shared, static_cast < uint32_t > ( picks.bytes.count ( ) ) );
	image::put_le32 ( drawing.shared, static_cast < uint32_t > ( tables.bytes.count ( ) ) );
	image::put_zeros ( drawing.shared, 4 );

	for ( int32_t i = 0; i < frames * 2; i++ ) {

		int32_t at = i / 2 * slices + i % 2;

		if ( i % 2 == 0 )
			image::put_le32 ( drawing.shared, i / 2 % 4 == 0 ? 0 : BASIS_MOVING );

		image::put_le32 ( drawing.shared, i % 2 < slices ? static_cast < uint32_t > ( starts [ at ] ) : 0 );
		image::put_le32 ( drawing.shared, i % 2 < slices ? static_cast < uint32_t > ( sizes [ at ] ) : 0 );

	}

	image::put_bytes ( drawing.shared, ends.bytes.data ( ), ends.bytes.count ( ) );
	image::put_bytes ( drawing.shared, picks.bytes.data ( ), picks.bytes.count ( ) );
	image::put_bytes ( drawing.shared, tables.bytes.data ( ), tables.bytes.count ( ) );

}

void tests::basis_slice_put ( basis_drawing& drawing, int32_t across, int32_t down ) {

	basis_putting out;
	image::basis_recent recent;
	stock::list < int32_t > guesses;
	int32_t wide = ( across + 1 ) / 2;
	int32_t from = drawing.end_of.count ( );
	int32_t guess_again = 0;
	int32_t pick_again = 0;
	int32_t last_guess = 0;
	int32_t last_end = 0;

	recent.held.fill ( BASIS_TEST_RECENT, 0 );
	recent.next = BASIS_TEST_RECENT / 2;

	for ( int32_t i = 0; i < wide * ( ( down + 1 ) / 2 ); i++ ) {

		int32_t made = 0;

		for ( int32_t k = 0; k < 4; k++ ) {

			bool left = i % wide > 0 || ( k & 1 ) != 0;
			bool above = i >= wide || k > 1;
			int32_t guess = drawing.draw ( 4 );

			made |= ( guess == 3 || ( guess == 0 && left ) || ( guess == 1 && above ) || ( guess == 2 && drawing.back > 0 ) || ( left && above ) ? guess : 3 ) << ( k * 2 );

		}

		guesses.push ( i > wide && i % wide > 0 && drawing.draw ( 8 ) > 1 ? guesses.back ( ) : made );

	}

	for ( int32_t i = 0; i < across * down; i++ ) {

		int32_t x = i % across;
		int32_t y = i / across;
		int32_t at = y / 2 * wide + x / 2;
		int32_t guess = ( guesses [ at ] >> ( ( ( y & 1 ) * 2 + ( x & 1 ) ) * 2 ) ) & 3;

		if ( ( ( x | y ) & 1 ) == 0 && guess_again-- <= 0 ) {

			int32_t same = 0;

			while ( at + same < guesses.count ( ) && guesses [ at + same ] == last_guess )
				same++;

			guess_again = same >= BASIS_RUN_LEAST ? same - 1 : 0;
			out.put_code ( same >= BASIS_RUN_LEAST ? BASIS_AGAIN : guesses [ at ], BASIS_AGAIN + 1 );

			if ( same >= BASIS_RUN_LEAST )
				out.put_long ( static_cast < uint32_t > ( same - BASIS_RUN_LEAST ), 4 );

			last_guess = guesses [ at ];

		}

		bool stays = guess == 2 && drawing.back > 0;
		int32_t end = guess == 3 ? drawing.draw ( BASIS_TEST_ENDS ) : drawing.end_of [ from + i - ( guess == 0 ? 1 : guess == 1 ? across : stays ? drawing.back : across + 1 ) ];

		if ( guess == 3 )
			out.put_code ( ( end - last_end + BASIS_TEST_ENDS ) % BASIS_TEST_ENDS, BASIS_TEST_ENDS );

		last_end = end;
		drawing.end_of.push ( end );

		if ( stays ) {

			drawing.pick_of.push ( drawing.pick_of [ from + i - drawing.back ] );
			continue;

		}

		if ( pick_again > 0 ) {

			pick_again--;
			drawing.pick_of.push ( recent.held [ 0 ] );
			continue;

		}

		int32_t way = drawing.draw ( 12 );
		int32_t pick = drawing.draw ( BASIS_TEST_PICKS );
		int32_t again = BASIS_RUN_LEAST + drawing.draw ( way == 0 ? 200 : 20 );

		if ( way < 2 && i + again <= across * down ) {

			int32_t more = again - BASIS_RUN_LEAST;

			out.put_code ( BASIS_TEST_PICKS + BASIS_TEST_RECENT, BASIS_TEST_PICKS + BASIS_TEST_RECENT + 1 );
			out.put_code ( stock::min ( more, BASIS_RUN_LONG ), BASIS_RUN_LONG + 1 );

			if ( more >= BASIS_RUN_LONG )
				out.put_long ( static_cast < uint32_t > ( more ), 7 );

			pick_again = again - 1;
			pick = recent.held [ 0 ];

		} else if ( way < 7 ) {

			int32_t held = drawing.draw ( BASIS_TEST_RECENT );

			out.put_code ( BASIS_TEST_PICKS + held, BASIS_TEST_PICKS + BASIS_TEST_RECENT + 1 );
			pick = recent.use ( held );

		} else {

			out.put_code ( pick, BASIS_TEST_PICKS + BASIS_TEST_RECENT + 1 );
			recent.add ( pick );

		}

		drawing.pick_of.push ( pick );

	}

	image::put_bytes ( drawing.slice, out.bytes.data ( ), out.bytes.count ( ) );

}

void tests::basis_file_put ( stock::list < uint8_t >& into, int32_t width, int32_t height, int32_t model, int32_t channel, const stock::list < uint8_t >& shared, const stock::list < uint8_t >& level ) {

	const uint8_t mark [ 12 ] = { 0xab, 'K', 'T', 'X', ' ', '2', '0', 0xbb, '\r', '\n', 0x1a, '\n' };
	const uint32_t head [ 9 ] = { 0, 1, static_cast < uint32_t > ( width ), static_cast < uint32_t > ( height ), 0, 0, 1, 1, shared.empty ( ) ? 0u : 1u };
	bool lz = model == KTX_MODEL_ETC1S;
	uint32_t samples = lz && channel != 0 ? 2 : 1;
	uint32_t facts = KTX_FACTS_SAMPLES + samples * KTX_FACTS_SAMPLE;
	uint32_t start = ( 104 + facts + 15 ) / 16 * 16;
	uint32_t after = ( start + static_cast < uint32_t > ( shared.count ( ) ) + 15 ) / 16 * 16;

	into.clear ( );
	image::put_bytes ( into, mark, 12 );

	for ( uint32_t one : head )
		image::put_le32 ( into, one );

	image::put_le32 ( into, 104 );
	image::put_le32 ( into, facts );
	image::put_zeros ( into, 8 );
	image::put_le32 ( into, shared.empty ( ) ? 0 : start );
	image::put_zeros ( into, 4 );
	image::put_le32 ( into, static_cast < uint32_t > ( shared.count ( ) ) );
	image::put_zeros ( into, 4 );
	image::put_le32 ( into, after );
	image::put_zeros ( into, 4 );
	image::put_le32 ( into, static_cast < uint32_t > ( level.count ( ) ) );
	image::put_zeros ( into, 4 );
	image::put_le32 ( into, lz ? 0 : static_cast < uint32_t > ( level.count ( ) ) );
	image::put_zeros ( into, 4 );
	image::put_le32 ( into, facts );
	image::put_zeros ( into, 4 );
	image::put_le32 ( into, 2 | ( facts - 4 ) << 16 );
	image::put_le32 ( into, static_cast < uint32_t > ( model ) | 1 << 8 | 2 << 16 );
	image::put_le32 ( into, 3 | 3 << 8 );
	image::put_le32 ( into, lz ? 0 : 16 );
	image::put_zeros ( into, 4 );

	for ( uint32_t i = 0; i < samples; i++ ) {

		uint32_t which = !lz ? static_cast < uint32_t > ( channel ) : channel == 3 ? 3 + i : i * 15;

		image::put_le32 ( into, i * 64 | ( lz ? 63 : 127 ) << 16 | which << 24 );
		image::put_zeros ( into, 8 );
		image::put_le32 ( into, 0xffffffff );

	}

	image::put_zeros ( into, static_cast < int32_t > ( start - 104 - facts ) );
	image::put_bytes ( into, shared.data ( ), shared.count ( ) );
	image::put_zeros ( into, static_cast < int32_t > ( after - start ) - shared.count ( ) );
	image::put_bytes ( into, level.data ( ), level.count ( ) );

}

int32_t tests::basis_expected ( const basis_drawing& drawing, int32_t across, int32_t x, int32_t y, int32_t channel ) {

	constexpr uint8_t steps [ 8 ] [ 2 ] = { { 2, 8 }, { 5, 17 }, { 9, 29 }, { 13, 42 }, { 18, 60 }, { 24, 80 }, { 33, 106 }, { 47, 183 } };
	int32_t half = channel != 3 ? 0 : drawing.apart > 0 ? drawing.apart : drawing.end_of.count ( ) / 2;
	int32_t block = drawing.first + half + y / 4 * across + x / 4;
	const uint8_t* ends = drawing.ends.data ( ) + drawing.end_of [ block ] * 4;
	uint32_t pick = ( drawing.picks [ drawing.pick_of [ block ] ] >> ( ( ( y & 3 ) * 4 + ( x & 3 ) ) * 2 ) ) & 3;
	int32_t base = ends [ channel == 3 ? 1 : channel ] * 33 / 4;
	int32_t step = steps [ ends [ 3 ] ] [ pick == 0 || pick == 3 ? 1 : 0 ];

	return stock::clamp ( pick < 2 ? base - step : base + step, 0, 255 );

}

void tests::uastc_reads_the_published_blocks ( check& report ) {

	constexpr uint8_t blocks [ 7 ] [ 16 ] = {
		{ 0x08, 0x18, 0x43, 0x67, 0x57, 0x4f, 0xb0, 0x8a, 0x5e, 0xb4, 0x62, 0x35, 0x42, 0xe2, 0x0e, 0x22 },
		{ 0xf1, 0xf0, 0x18, 0x8f, 0xe4, 0x6b, 0x3c, 0x3a, 0x90, 0xfb, 0x89, 0x5d, 0x56, 0x82, 0x9b, 0x6c },
		{ 0x84, 0x9f, 0x81, 0x8d, 0xf5, 0xd3, 0x64, 0x04, 0x5b, 0xbb, 0x43, 0x87, 0x31, 0xaf, 0xc1, 0x3d },
		{ 0x0e, 0xb7, 0xc7, 0xfb, 0x50, 0x02, 0x79, 0x69, 0xde, 0x93, 0xe2, 0x3f, 0xb5, 0x1b, 0x38, 0xee },
		{ 0xfd, 0x09, 0xb0, 0xf0, 0x15, 0x99, 0xb6, 0x06, 0xa5, 0x66, 0x7a, 0x74, 0xba, 0x27, 0x6b, 0xde },
		{ 0x33, 0x1e, 0x79, 0x42, 0xf3, 0x98, 0xb7, 0x11, 0x2d, 0xff, 0xe5, 0x59, 0xad, 0x23, 0x10, 0x0c },
		{ 0x5d, 0x77, 0x5c, 0x2c, 0xf5, 0x39, 0x7f, 0x00, 0x49, 0xe8, 0xb6, 0xdc, 0x42, 0x90, 0x85, 0xb3 }
	};
	constexpr uint32_t expected [ 7 ] [ 16 ] = {
		{ 0x255cf1c4, 0x255cf1c4, 0x1061efc4, 0x5151f4ae, 0x3b56f3d9, 0x3b56f3c4, 0x255cf1c4, 0x5151f4d9, 0x3b56f3d9, 0x1061efc4, 0x3b56f3d9, 0x3b56f398, 0x3b56f398, 0x1061efd9, 0x3b56f3d9, 0x3b56f3d9 },
		{ 0xffdd964a, 0xffea8066, 0xffed7c6c, 0xfff27278, 0xffea8066, 0xffe98263, 0xfff07672, 0xffe48a59, 0xffe6885c, 0xffe48a59, 0xffe09250, 0xffe98263, 0xffed7c6c, 0xffea8066, 0xffee796f, 0xffe6885c },
		{ 0xfab92099, 0xcad06299, 0x67ffea93, 0x67ffea93, 0x67ffea9e, 0xfab92099, 0x67ffea99, 0xfab92093, 0xcad0629e, 0x67ffea9e, 0x67ffea8e, 0x97e8a893, 0xcad0629e, 0xfab9208e, 0xcad0628e, 0x67ffea9e },
		{ 0x3a6c2648, 0x2f726628, 0x2578a30a, 0x2578a30a, 0x33704f33, 0x376e3b3d, 0x2c747a1e, 0x2c747a1e, 0x33704f33, 0x33704f33, 0x3e6a1252, 0x2f726628, 0x33704f33, 0x2f726628, 0x33704f33, 0x2578a30a },
		{ 0xff375790, 0xff3f6480, 0xff293fad, 0xff467072, 0xff558855, 0xff2233bb, 0xff467072, 0xff375790, 0xff304b9e, 0xff558855, 0xff4e7c63, 0xff939cba, 0xff3f6480, 0xff7d96cd, 0xff6a92de, 0xff578def },
		{ 0xff54977b, 0xff78a081, 0xff669b7e, 0xff669b7e, 0xff669b7e, 0xff8aa484, 0xff78a081, 0xff7527ab, 0xff8aa484, 0xff669b7e, 0xff7527ab, 0xff622fc5, 0xff54977b, 0xff7527ab, 0xff4d38e0, 0xff7527ab },
		{ 0xffccaa66, 0xffa7e78b, 0xff3539a9, 0xff267550, 0xffa0f392, 0xff3a26c6, 0xff267550, 0xff2b626c, 0xffa7e78b, 0xff4400ff, 0xff3a26c6, 0xff4400ff, 0xff3a26c6, 0xff267550, 0xff3a26c6, 0xff4400ff }
	};

	for ( int32_t block = 0; block < 7; block++ ) {

		uint16_t rgba [ 64 ];
		int32_t wrong = 0;

		report.expect ( image::uastc_read ( blocks [ block ], rgba ), "the block is a good one" );

		for ( int32_t i = 0; i < 64; i++ )
			wrong += rgba [ i ] != ( ( expected [ block ] [ i / 4 ] >> ( ( i & 3 ) * 8 ) ) & 255 ) ? 1 : 0;

		report.expect ( wrong == 0, "and has the colors the format's own page gives for it" );

	}

	const uint8_t solid [ 16 ] = { 0x57, 0x21, 0x43, 0x65, 0x07 };
	const uint8_t wrong [ 16 ] = { 0x45 };
	uint16_t rgba [ 64 ];

	report.expect ( image::uastc_read ( solid, rgba ) && rgba [ 0 ] == 0x0a && rgba [ 1 ] == 0x19 && rgba [ 2 ] == 0x2a && rgba [ 63 ] == 0x3b, "one color for the whole block" );
	image::uastc_block ( wrong, rgba );
	report.expect ( !image::uastc_read ( wrong, rgba ) && rgba [ 60 ] == 255 && rgba [ 61 ] == 0 && rgba [ 62 ] == 255 && rgba [ 63 ] == 255, "a kind that is kept for later is drawn magenta" );

}

void tests::uastc_anchors_match_the_published_ones ( check& report ) {

	constexpr uint8_t pairs [ UASTC_PAIRS ] [ 2 ] = { { 0, 2 }, { 0, 3 }, { 1, 0 }, { 0, 3 }, { 7, 0 }, { 0, 2 }, { 3, 0 }, { 7, 0 }, { 0, 11 }, { 2, 0 }, { 0, 7 }, { 11, 0 }, { 3, 0 }, { 8, 0 }, { 0, 4 }, { 12, 0 }, { 1, 0 }, { 8, 0 }, { 0, 1 }, { 0, 2 }, { 0, 4 }, { 8, 0 }, { 1, 0 }, { 0, 2 }, { 4, 0 }, { 0, 1 }, { 4, 0 }, { 1, 0 }, { 4, 0 }, { 1, 0 } };
	constexpr uint8_t triples [ UASTC_TRIPLES ] [ 3 ] = { { 0, 8, 10 }, { 8, 0, 12 }, { 4, 0, 12 }, { 8, 0, 4 }, { 3, 0, 2 }, { 0, 1, 3 }, { 0, 2, 1 }, { 1, 9, 0 }, { 1, 2, 0 }, { 4, 0, 8 }, { 0, 6, 2 } };
	constexpr uint8_t loose [ UASTC_LOOSE_PAIRS ] [ 2 ] = { { 0, 4 }, { 0, 2 }, { 2, 0 }, { 0, 7 }, { 8, 0 }, { 0, 1 }, { 0, 3 }, { 0, 1 }, { 2, 0 }, { 0, 1 }, { 0, 8 }, { 2, 0 }, { 0, 1 }, { 0, 7 }, { 12, 0 }, { 2, 0 }, { 9, 0 }, { 0, 2 }, { 4, 0 } };
	const image::uastc_shapes shapes [ 3 ] = { image::uastc_shapes::PAIRS, image::uastc_shapes::TRIPLES, image::uastc_shapes::LOOSE_PAIRS };
	const int32_t counts [ 3 ] = { UASTC_PAIRS, UASTC_TRIPLES, UASTC_LOOSE_PAIRS };
	int32_t wrong = 0;

	for ( int32_t kind = 0; kind < 3; kind++ )
		for ( int32_t i = 0; i < counts [ kind ]; i++ ) {

			const uint8_t* expected = kind == 0 ? pairs [ i ] : kind == 1 ? triples [ i ] : loose [ i ];
			int32_t parts = kind == 1 ? 3 : 2;
			int32_t seed = image::uastc_seed ( shapes [ kind ], static_cast < uint32_t > ( i ) );
			int32_t anchors [ 3 ] = { };
			uint8_t subsets [ 16 ];

			for ( int32_t k = 0; k < 16; k++ )
				subsets [ k ] = static_cast < uint8_t > ( image::astc_part ( seed, k & 3, k >> 2, parts, true ) );

			image::uastc_anchors ( subsets, anchors );

			for ( int32_t k = 0; k < parts; k++ )
				wrong += anchors [ k ] != expected [ k ] ? 1 : 0;

		}

	report.expect ( wrong == 0, "the first texel of each part is the one the format's page names" );
	report.expect ( image::uastc_seed ( image::uastc_shapes::PAIRS, UASTC_PAIRS ) < 0 && image::uastc_seed ( image::uastc_shapes::TRIPLES, UASTC_TRIPLES ) < 0 && image::uastc_seed ( image::uastc_shapes::LOOSE_PAIRS, UASTC_LOOSE_PAIRS ) < 0, "a shape past the last is refused" );

}

void tests::ktx_reads_uastc ( check& report ) {

	const uint8_t blocks [ 32 ] = { 0x08, 0x18, 0x43, 0x67, 0x57, 0x4f, 0xb0, 0x8a, 0x5e, 0xb4, 0x62, 0x35, 0x42, 0xe2, 0x0e, 0x22, 0xf1, 0xf0, 0x18, 0x8f, 0xe4, 0x6b, 0x3c, 0x3a, 0x90, 0xfb, 0x89, 0x5d, 0x56, 0x82, 0x9b, 0x6c };
	stock::list < uint8_t > level;
	stock::list < uint8_t > none;
	stock::list < uint8_t > packed;
	stock::list < uint8_t > file;
	image::picture made;

	image::put_bytes ( level, blocks, 32 );
	basis_file_put ( file, 7, 3, KTX_MODEL_UASTC, 3, none, level );
	report.expect ( image::ktx_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.width == 7 && made.height == 3 && image_files_pixel ( made, 3, 0, 0xae, 0xf4, 0x51, 0x51 ) && image_files_pixel ( made, 6, 2, 0x50, 0x92, 0xe0, 0xff ), "two blocks, cut at the edge" );
	zstd_put_frame ( packed, 0, level, 32 );
	basis_file_put ( file, 8, 4, KTX_MODEL_UASTC, 3, none, packed );
	file [ 44 ] = 2;
	file [ 96 ] = 32;
	report.expect ( image::ktx_read ( file.data ( ), file.count ( ), made ) == image::status::OK && image_files_pixel ( made, 7, 3, 0x5c, 0x88, 0xe6, 0xff ), "and packed with Zstandard" );
	basis_file_put ( file, 8, 4, KTX_MODEL_UASTC, KTX_UASTC_TWO, none, level );
	report.expect ( image::ktx_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.form == image::layout::RGB8 && made.pixels [ 0 ] == 0xc4 && made.pixels [ 1 ] == 0xf1, "a normal map keeps red and green" );
	basis_file_put ( file, 8, 4, KTX_MODEL_UASTC, KTX_UASTC_GRAY_ALPHA, none, level );
	report.expect ( image::ktx_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.form == image::layout::RGB8 && made.pixels [ 0 ] == 0xc4 && made.pixels [ 1 ] == 0x25, "or red and alpha" );
	basis_file_put ( file, 8, 4, KTX_MODEL_UASTC + 1, 3, none, level );
	report.expect ( image::ktx_read ( file.data ( ), file.count ( ), made ) == image::status::UNSUPPORTED, "a color model it does not know is refused" );

}

void tests::ktx_reads_etc1s ( check& report ) {

	for ( int32_t round = 0; round < 12; round++ ) {

		basis_drawing drawing;
		stock::list < uint8_t > file;
		image::picture made;
		int32_t width = round == 0 ? 3 : 90 + round * 7;
		int32_t height = round == 0 ? 2 : 61 + round * 5;
		int32_t across = ( width + 3 ) / 4;
		int32_t down = ( height + 3 ) / 4;
		int32_t slices = 1 + ( round & 1 );
		int32_t starts [ 2 ] = { 0, 0 };
		int32_t sizes [ 2 ] = { 0, 0 };
		int32_t wrong = 0;

		drawing.state = 900u + static_cast < uint32_t > ( round );

		for ( int32_t i = 0; i < BASIS_TEST_ENDS * 4; i++ )
			drawing.ends.push ( static_cast < uint8_t > ( drawing.draw ( i % 4 == 3 ? 8 : 32 ) ) );

		for ( int32_t i = 0; i < BASIS_TEST_PICKS; i++ )
			drawing.picks.push ( static_cast < uint32_t > ( drawing.draw ( 65536 ) ) << 16 | static_cast < uint32_t > ( drawing.draw ( 65536 ) ) );

		for ( int32_t i = 0; i < slices; i++ ) {

			starts [ i ] = drawing.slice.count ( );
			basis_slice_put ( drawing, across, down );
			sizes [ i ] = drawing.slice.count ( ) - starts [ i ];

		}

		basis_books_put ( drawing, slices, starts, sizes );
		basis_file_put ( file, width, height, KTX_MODEL_ETC1S, slices == 2 ? 15 : 0, drawing.shared, drawing.slice );

		if ( !report.expect ( image::ktx_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.channels ( ) == slices + 2, "the file is read, with alpha when it has some" ) )
			return;

		for ( int32_t i = 0; i < width * height * made.channels ( ); i++ )
			wrong += made.pixels [ i ] != basis_expected ( drawing, across, i / made.channels ( ) % width, i / made.channels ( ) / width, i % made.channels ( ) ) ? 1 : 0;

		report.expect ( wrong == 0, "every pixel is the one that was written" );

	}

}

void tests::ktx_basis_survives_damage ( check& report ) {

	basis_drawing drawing;
	stock::list < uint8_t > file;
	stock::list < uint8_t > level;
	stock::list < uint8_t > none;
	int32_t starts [ 2 ] = { 0, 0 };
	int32_t sizes [ 2 ] = { 0, 0 };
	bool fine = true;

	drawing.state = 77;

	for ( int32_t i = 0; i < BASIS_TEST_ENDS * 4; i++ )
		drawing.ends.push ( static_cast < uint8_t > ( drawing.draw ( i % 4 == 3 ? 8 : 32 ) ) );

	for ( int32_t i = 0; i < BASIS_TEST_PICKS; i++ )
		drawing.picks.push ( static_cast < uint32_t > ( drawing.draw ( 65536 ) ) );

	for ( int32_t i = 0; i < 2; i++ ) {

		starts [ i ] = drawing.slice.count ( );
		basis_slice_put ( drawing, 12, 9 );
		sizes [ i ] = drawing.slice.count ( ) - starts [ i ];

	}

	basis_books_put ( drawing, 2, starts, sizes );
	basis_file_put ( file, 46, 35, KTX_MODEL_ETC1S, 15, drawing.shared, drawing.slice );

	for ( uint32_t i = 0; i < 6; i++ )
		fine = image_files_survive_damage ( file, image::ktx_read, 70 + i ) && fine;

	report.expect ( fine, "an ETC1S file cut anywhere or scrambled never harms" );

	for ( int32_t i = 0; i < 4096; i++ )
		level.push ( static_cast < uint8_t > ( drawing.draw ( 256 ) ) );

	basis_file_put ( file, 64, 64, KTX_MODEL_UASTC, 3, none, level );
	report.expect ( image_files_survive_damage ( file, image::ktx_read, 90 ), "nor does a UASTC one, whose blocks here are noise" );

}

void tests::ktx_moves_in_etc1s ( check& report ) {

	for ( int32_t round = 0; round < 10; round++ ) {

		basis_drawing drawing;
		stock::list < uint8_t > file;
		image::aseprite_file made;
		image::picture first;
		stock::text why;
		int32_t width = round == 0 ? 3 : 40 + round * 7;
		int32_t height = round == 0 ? 2 : 31 + round * 5;
		int32_t across = ( width + 3 ) / 4;
		int32_t blocks = across * ( ( height + 3 ) / 4 );
		int32_t slices = 1 + ( round & 1 );
		int32_t frames = 2 + round;
		int32_t wrong = 0;

		drawing.state = 1700u + static_cast < uint32_t > ( round );
		drawing.apart = blocks;
		basis_colors_draw ( drawing );
		basis_frames_put ( drawing, across, blocks / across, slices, frames );
		basis_file_put ( file, width, height, KTX_MODEL_ETC1S, slices == 2 ? 15 : 0, drawing.shared, drawing.slice );
		report.expect ( !image::ktx_moves ( file.data ( ), file.count ( ) ), "without its times it is no animation" );
		basis_file_moves ( file, frames, 1, 30 );

		if ( !report.expect ( image::ktx_moves ( file.data ( ), file.count ( ) ) && image::ktx_frames ( file.data ( ), file.count ( ), made, why ) && made.frames.count ( ) == frames && made.cels.count ( ) == frames, "every frame is read" ) )
			return;

		for ( int32_t frame = 0; frame < frames; frame++ ) {

			drawing.first = frame * slices * blocks;

			for ( int32_t i = 0; i < width * height * 4; i++ )
				wrong += made.cels [ frame ].data [ i ] != ( i % 4 == 3 && slices == 1 ? 255 : basis_expected ( drawing, across, i / 4 % width, i / 4 / width, i % 4 ) ) ? 1 : 0;

		}

		report.expect ( wrong == 0, "and every pixel of it is the one that was written" );

		image::aseprite_sheet sheet;

		report.expect ( made.frames [ 0 ].duration == 33 && made.frames [ 1 ].duration == 34, "thirty a second do not drift in whole milliseconds" );
		report.expect ( image::aseprite_sheet_make ( made, -1, sheet, why ) && sheet.cells.count ( ) == frames && sheet.clips.count ( ) == 1 && sheet.clips [ 0 ].rate > 29.0f && sheet.clips [ 0 ].rate < 31.0f, "and each frame is laid out once" );
		report.expect ( image::ktx_read ( file.data ( ), file.count ( ), first ) == image::status::OK && first.pixels [ 0 ] == made.cels [ 0 ].data [ 0 ], "the first frame opens as a picture" );

		int32_t flags = static_cast < int32_t > ( stock::read_le32 ( file.data ( ) + 64 ) ) + BASIS_HEADER;

		file [ flags ] = BASIS_MOVING;
		report.expect ( !image::ktx_frames ( file.data ( ), file.count ( ), made, why ) && !why.empty ( ), "a first frame that needs one before it is refused" );

	}

}

void tests::ktx_moves_in_blocks ( check& report ) {

	const uint8_t blocks [ 32 ] = { 0x08, 0x18, 0x43, 0x67, 0x57, 0x4f, 0xb0, 0x8a, 0x5e, 0xb4, 0x62, 0x35, 0x42, 0xe2, 0x0e, 0x22, 0xf1, 0xf0, 0x18, 0x8f, 0xe4, 0x6b, 0x3c, 0x3a, 0x90, 0xfb, 0x89, 0x5d, 0x56, 0x82, 0x9b, 0x6c };
	stock::list < uint8_t > level;
	stock::list < uint8_t > none;
	stock::list < uint8_t > file;
	image::aseprite_file made;
	image::picture sheet;
	stock::text why;

	image::put_bytes ( level, blocks, 32 );
	basis_file_put ( file, 4, 4, KTX_MODEL_UASTC, 3, none, level );
	basis_file_moves ( file, 2, 250, 1000 );
	report.expect ( image::decoding_frames ( file.data ( ), file.count ( ), made, why ) && made.frames.count ( ) == 2 && made.frames [ 1 ].duration == 250, "frames of blocks follow each other" );
	report.expect ( made.cels.count ( ) == 2 && made.cels [ 0 ].data [ 0 ] == 0xc4 && made.cels [ 1 ].data [ 0 ] == 0x4a && made.cels [ 1 ].data [ 1 ] == 0x96, "each with its own pixels" );
	report.expect ( image::decoding_read ( file.data ( ), file.count ( ), nullptr, sheet, why ) && sheet.width * sheet.height >= 32, "as a picture it is the sheet of all its frames" );
	report.expect ( !content::pictures_fit ( file.data ( ), file.count ( ) ), "which import settings leave alone" );
	stock::write_le32 ( file.data ( ) + 32, 3 );
	report.expect ( !image::ktx_frames ( file.data ( ), file.count ( ), made, why ), "more frames than the file has pixels for are refused" );
	stock::write_le32 ( file.data ( ) + 32, 0xffffffffu );
	report.expect ( !image::ktx_frames ( file.data ( ), file.count ( ), made, why ), "and so is a count that makes no sense" );
	basis_file_put ( file, 4, 4, KTX_MODEL_UASTC, 3, none, level );
	basis_file_moves ( file, 2, 7, 0 );
	report.expect ( image::ktx_frames ( file.data ( ), file.count ( ), made, why ) && made.frames [ 0 ].duration == KTX_FRAME_USUAL, "a file without a time scale moves at the usual pace" );

}

void tests::ktx_moving_survives_damage ( check& report ) {

	basis_drawing drawing;
	stock::list < uint8_t > file;
	bool fine = true;

	drawing.state = 4242;
	basis_colors_draw ( drawing );
	basis_frames_put ( drawing, 6, 5, 2, 3 );
	basis_file_put ( file, 23, 19, KTX_MODEL_ETC1S, 15, drawing.shared, drawing.slice );
	basis_file_moves ( file, 3, 1, 24 );

	for ( uint32_t i = 0; i < 6; i++ )
		fine = image_files_survive_damage ( file, basis_moving_read, 300 + i ) && fine;

	report.expect ( fine, "an animation cut anywhere or scrambled never harms" );

}

void tests::ktx_moving_opens_as_a_sprite ( check& report ) {

	const uint8_t blocks [ 32 ] = { 0x08, 0x18, 0x43, 0x67, 0x57, 0x4f, 0xb0, 0x8a, 0x5e, 0xb4, 0x62, 0x35, 0x42, 0xe2, 0x0e, 0x22, 0xf1, 0xf0, 0x18, 0x8f, 0xe4, 0x6b, 0x3c, 0x3a, 0x90, 0xfb, 0x89, 0x5d, 0x56, 0x82, 0x9b, 0x6c };
	singles_bench bench;
	workshop::shell made;
	stock::list < uint8_t > level;
	stock::list < uint8_t > none;
	stock::list < uint8_t > file;

	if ( !singles_make ( bench, report ) )
		return;

	stock::text folder = stock::path_join ( bench.files.game, "data/weapons" );

	image::put_bytes ( level, blocks, 32 );
	basis_file_put ( file, 4, 4, KTX_MODEL_UASTC, 3, none, level );
	report.expect ( os::file_replace ( stock::path_join ( folder, "still.ktx2" ), file ) == os::file_error::NONE, "a still picture is there" );
	report.expect ( workshop::views_content_opening ( made, stock::path_join ( folder, "still.ktx2" ) ).starts ( "content_look" ), "which opens in the viewer" );
	basis_file_moves ( file, 2, 250, 1000 );
	report.expect ( os::file_replace ( stock::path_join ( folder, "spin.ktx2" ), file ) == os::file_error::NONE, "and a moving one" );
	workshop::shell_start ( made, &bench.scene.doc, bench.registry, bench.at, &bench.font, true );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	assets_settle ( made );
	workshop::shell_act ( made, workshop::action_line ( "content_show" ).text ( "folder", folder ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( content_open_tile ( made, "spin" ), "the Content view lists it" );

	workshop::action_result said = workshop::actions_command ( bench.registry, bench.at, "import_set files=data/weapons/spin.ktx2 name=largest value=512" );

	report.expect ( !said.fine && said.message.find ( "has no import settings" ) >= 0, said.message.get ( ) );
	said = workshop::actions_command ( bench.registry, bench.at, "import_set files=data/weapons/still.ktx2 name=largest value=512" );
	report.expect ( said.fine, said.message.get ( ) );

	const world::world& game = *bench.scene.doc.in;
	world::entity one = world::scenes_find ( game, made.selected );

	report.expect ( one.valid ( ) && world::world_has ( game, one, game.types.sprite_2d ) && world::world_has ( game, one, game.types.flipbook ), made.status.get ( ) );

}

void tests::basis_tests ( suite& into ) {

	into.add ( "uastc_reads_the_published_blocks", uastc_reads_the_published_blocks );
	into.add ( "uastc_anchors_match_the_published_ones", uastc_anchors_match_the_published_ones );
	into.add ( "ktx_reads_uastc", ktx_reads_uastc );
	into.add ( "ktx_reads_etc1s", ktx_reads_etc1s );
	into.add ( "ktx_basis_survives_damage", ktx_basis_survives_damage );
	into.add ( "ktx_moves_in_etc1s", ktx_moves_in_etc1s );
	into.add ( "ktx_moves_in_blocks", ktx_moves_in_blocks );
	into.add ( "ktx_moving_survives_damage", ktx_moving_survives_damage );
	into.add ( "ktx_moving_opens_as_a_sprite", ktx_moving_opens_as_a_sprite );

}