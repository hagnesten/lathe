#include "tests/blocks_tests/blocks_tests.h"
#include "tests/image_files_tests/image_files_tests.h"
#include "image/blocks/astc/integers/integers.h"
#include "image/blocks/astc/texels/texels.h"
#include "image/blocks/bc6/bc6.h"
#include "image/blocks/bc7/bc7.h"
#include "image/blocks/colors/colors.h"
#include "image/blocks/etc/etc.h"
#include "stock/codecs/crc/crc.h"
#include "stock/containers/list/list.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void tests::block_writer::put ( uint32_t value, int32_t count ) {

	for ( int32_t i = 0; i < count; i++, at++ )
		bytes [ at >> 3 ] |= static_cast < uint8_t > ( ( ( value >> i ) & 1 ) << ( at & 7 ) );

}

bool tests::block_texel ( const uint16_t* rgba, int32_t which, int32_t red, int32_t green, int32_t blue, int32_t alpha ) {

	const uint16_t* one = rgba + which * 4;

	return one [ 0 ] == red && one [ 1 ] == green && one [ 2 ] == blue && one [ 3 ] == alpha;

}

void tests::blocks_mix_two_colors ( check& report ) {

	const uint8_t falling [ 8 ] = { 0x00, 0xf8, 0x1f, 0x00, 0xe4, 0, 0, 0 };
	const uint8_t rising [ 8 ] = { 0x1f, 0x00, 0x00, 0xf8, 0xe4, 0, 0, 0 };
	uint16_t rgba [ 64 ];

	image::bc1_colors ( falling, true, rgba );
	report.expect ( block_texel ( rgba, 0, 255, 0, 0, 255 ) && block_texel ( rgba, 1, 0, 0, 255, 255 ), "the two colors are red and blue" );
	report.expect ( block_texel ( rgba, 2, 170, 0, 85, 255 ) && block_texel ( rgba, 3, 85, 0, 170, 255 ), "and the two between are a third of the way in" );
	image::bc1_colors ( rising, true, rgba );
	report.expect ( block_texel ( rgba, 2, 128, 0, 128, 255 ) && block_texel ( rgba, 3, 0, 0, 0, 0 ), "with the smaller color first there is one halfway and one clear" );
	image::bc1_colors ( rising, false, rgba );
	report.expect ( block_texel ( rgba, 3, 170, 0, 85, 255 ), "a format with its own alpha always has four colors" );

}

void tests::blocks_mix_one_channel ( check& report ) {

	const uint8_t falling [ 8 ] = { 70, 0, 0x88, 0xc6, 0xfa, 0, 0, 0 };
	const uint8_t rising [ 8 ] = { 0, 50, 0x88, 0xc6, 0xfa, 0, 0, 0 };
	const uint8_t signs [ 8 ] = { 0x7f, 0x81, 0x08, 0, 0, 0, 0, 0 };
	uint16_t rgba [ 64 ] = { };

	image::bc3_ramp ( falling, 3, rgba );
	report.expect ( rgba [ 3 ] == 70 && rgba [ 7 ] == 0 && rgba [ 11 ] == 60 && rgba [ 15 ] == 50 && rgba [ 19 ] == 40 && rgba [ 23 ] == 30 && rgba [ 27 ] == 20 && rgba [ 31 ] == 10, "eight steps from 70 to 0" );
	image::bc3_ramp ( rising, 3, rgba );
	report.expect ( rgba [ 11 ] == 10 && rgba [ 23 ] == 40 && rgba [ 27 ] == 0 && rgba [ 31 ] == 255, "or six steps, none and full" );
	image::bc4_signed_ramp ( signs, 0, rgba );
	report.expect ( rgba [ 0 ] == 255 && rgba [ 4 ] == 0, "one and minus one become white and black" );

}

void tests::blocks_of_bc7_mix_by_weight ( check& report ) {

	block_writer made;
	uint16_t rgba [ 64 ];

	made.put ( 1 << 6, 7 );

	for ( int32_t c = 0; c < 4; c++ ) {

		made.put ( c == 0 ? 0 : 127, 7 );
		made.put ( 127, 7 );

	}

	made.put ( 2, 2 );
	made.put ( 0, 3 );

	for ( uint32_t i = 1; i < 16; i++ )
		made.put ( i, 4 );

	report.same ( made.at, 128, "a block is 128 bits" );
	image::bc7_block ( made.bytes, rgba );
	report.expect ( block_texel ( rgba, 0, 0, 254, 254, 254 ) && block_texel ( rgba, 15, 255, 255, 255, 255 ), "the ends carry their low bit" );
	report.same ( rgba [ 8 * 4 ], 135, "the eighth weight is 34 of 64" );
	report.expect ( image::bc7_subset ( 2, 13, 7 ) == 0 && image::bc7_subset ( 2, 13, 8 ) == 1 && image::bc7_anchor ( 2, 13, 1 ) == 15, "the shape that splits top from bottom" );

	for ( int32_t shape = 0; shape < BC7_SHAPES; shape++ )
		for ( int32_t subsets = 2; subsets < 4; subsets++ )
			for ( int32_t subset = 0; subset < subsets; subset++ )
				if ( image::bc7_subset ( subsets, shape, image::bc7_anchor ( subsets, shape, subset ) ) != subset )
					report.expect ( false, "every anchor lies in its own subset" );

	uint8_t reserved [ 16 ] = { 0, 9, 9, 9 };

	image::bc7_block ( reserved, rgba );
	report.expect ( block_texel ( rgba, 5, 0, 0, 0, 0 ), "a reserved block is clear" );

}

void tests::blocks_of_bc6_hold_bright_light ( check& report ) {

	image::bc6_layouts layouts;
	uint16_t rgba [ 64 ];
	bool fine = true;

	for ( const image::bc6_layout& one : layouts.modes ) {

		int32_t wanted = one.mode.base_bits * 3;

		for ( uint8_t bits : one.mode.move_bits )
			wanted += bits * ( one.mode.two ? 3 : 1 );

		fine = fine && one.count == wanted && one.count + one.mode.code_bits + ( one.mode.two ? 5 : 0 ) == ( one.mode.two ? 82 : 65 );

		for ( int32_t i = 0; i < one.count; i++ )
			for ( int32_t j = i + 1; j < one.count; j++ )
				fine = fine && ( one.places [ i ].end != one.places [ j ].end || one.places [ i ].channel != one.places [ j ].channel || one.places [ i ].bit != one.places [ j ].bit );

	}

	report.expect ( fine, "every mode places each bit once and fills its header" );

	block_writer made;

	made.put ( 3, 5 );

	for ( int32_t i = 0; i < 6; i++ )
		made.put ( i < 3 ? 0 : 1023, 10 );

	made.put ( 0, 3 );

	for ( uint32_t i = 1; i < 16; i++ )
		made.put ( i, 4 );

	image::bc6_block ( made.bytes, layouts, false, rgba );
	report.expect ( block_texel ( rgba, 0, 0, 0, 0, 0x3c00 ) && block_texel ( rgba, 15, 0x7bff, 0x7bff, 0x7bff, 0x3c00 ), "from black to the brightest half" );
	image::bc6_block ( made.bytes, layouts, true, rgba );
	report.same ( rgba [ 15 * 4 ], 0x8000 | ( ( 96 * 31 ) >> 5 ), "with signs all ones is the smallest step below black" );

}

void tests::blocks_of_etc_add_steps ( check& report ) {

	const uint8_t apart [ 8 ] = { 0x84, 0x48, 0x00, 0x04, 0x00, 0x02, 0x00, 0x03 };
	const uint8_t near [ 8 ] = { 0x81, 0x87, 0x80, 0x03, 0, 0, 0, 0 };
	uint16_t rgba [ 64 ];

	image::etc_colors ( apart, false, rgba );
	report.expect ( block_texel ( rgba, 0, 144, 76, 8, 255 ), "the first texel takes the large step of the first table" );
	report.expect ( block_texel ( rgba, 4, 128, 60, 0, 255 ), "the one below it takes the large step down" );
	report.expect ( block_texel ( rgba, 8, 138, 70, 2, 255 ), "the next the small step" );
	report.expect ( block_texel ( rgba, 2, 73, 141, 5, 255 ), "and the right half has its own color and table" );
	image::etc_colors ( near, false, rgba );
	report.expect ( block_texel ( rgba, 3, 134, 134, 134, 255 ) && block_texel ( rgba, 12, 142, 125, 134, 255 ), "colors kept as a difference, split top from bottom" );

}

void tests::blocks_of_etc_have_three_more_forms ( check& report ) {

	const uint8_t t_form [ 8 ] = { 0x04, 0x21, 0x43, 0x52, 0x00, 0x04, 0x00, 0x02 };
	const uint8_t planar [ 8 ] = { 0x00, 0x00, 0x04, 0x7f, 0x00, 0x07, 0xe0, 0x00 };
	const uint8_t holes [ 8 ] = { 0x80, 0x80, 0x80, 0x00, 0x00, 0x01, 0x00, 0x02 };
	uint16_t rgba [ 64 ];

	image::etc_colors ( t_form, false, rgba );
	report.expect ( block_texel ( rgba, 0, 0, 34, 17, 255 ), "a red that leaves its range means one color" );
	report.expect ( block_texel ( rgba, 4, 71, 54, 88, 255 ), "and another with a step up" );
	report.expect ( block_texel ( rgba, 8, 68, 51, 85, 255 ), "without a step" );
	image::etc_colors ( planar, false, rgba );
	report.expect ( block_texel ( rgba, 0, 0, 0, 0, 255 ) && block_texel ( rgba, 1, 64, 0, 0, 255 ) && block_texel ( rgba, 3, 191, 0, 0, 255 ), "a blue that leaves its range means a slope to the right" );
	report.expect ( block_texel ( rgba, 4, 64, 0, 0, 255 ) && block_texel ( rgba, 15, 255, 0, 0, 255 ), "and down" );
	image::etc_colors ( holes, true, rgba );
	report.expect ( block_texel ( rgba, 0, 0, 0, 0, 0 ) && block_texel ( rgba, 4, 140, 140, 140, 255 ) && block_texel ( rgba, 8, 132, 132, 132, 255 ), "a format with holes has a clear texel in place of the small step down" );

}

void tests::blocks_of_eac_step_one_channel ( check& report ) {

	const uint8_t steps [ 8 ] = { 100, 0x20, 0x9c, 0, 0, 0, 0, 0 };
	const uint8_t still [ 8 ] = { 0, 0x0d, 0x92, 0x49, 0x24, 0x92, 0x49, 0x24 };
	const uint8_t signs [ 8 ] = { 0x80, 0xf0, 0x6d, 0xb6, 0xdb, 0x6d, 0xb6, 0xdb };
	uint16_t rgba [ 64 ] = { };

	image::etc_alphas ( steps, rgba );
	report.expect ( rgba [ 3 ] == 104 && rgba [ 4 * 4 + 3 ] == 128 && rgba [ 8 * 4 + 3 ] == 94, "steps of the first table, twice as large, going down the columns" );
	image::etc_eleven_bits ( still, 0, false, rgba );
	report.same ( rgba [ 0 ], 128, "four of 2047 spread over sixteen bits" );
	image::etc_eleven_bits ( signs, 0, true, rgba );
	report.same ( rgba [ 0 ], 0, "the lowest signed value is none" );

}

void tests::blocks_of_astc_pack_threes_and_fives ( check& report ) {

	bool threes [ 243 ] = { };
	bool fives [ 125 ] = { };
	int32_t found_threes = 0;
	int32_t found_fives = 0;

	for ( uint32_t packed = 0; packed < 256; packed++ ) {

		uint8_t out [ 5 ];

		image::astc_trits ( packed, out );

		int32_t which = out [ 0 ] + out [ 1 ] * 3 + out [ 2 ] * 9 + out [ 3 ] * 27 + out [ 4 ] * 81;

		if ( out [ 0 ] < 3 && out [ 1 ] < 3 && out [ 2 ] < 3 && out [ 3 ] < 3 && out [ 4 ] < 3 && !threes [ which ] ) {

			threes [ which ] = true;
			found_threes++;

		}

		if ( packed >= 128 )
			continue;

		image::astc_quints ( packed, out );
		which = out [ 0 ] + out [ 1 ] * 5 + out [ 2 ] * 25;

		if ( out [ 0 ] < 5 && out [ 1 ] < 5 && out [ 2 ] < 5 && !fives [ which ] ) {

			fives [ which ] = true;
			found_fives++;

		}

	}

	report.same ( found_threes, 243, "eight bits give every five numbers of zero to two" );
	report.same ( found_fives, 125, "seven bits give every three numbers of zero to four" );

}

void tests::blocks_of_astc_widen_evenly ( check& report ) {

	for ( int32_t kind = 0; kind < 3; kind++ )
		for ( int32_t bits = 0; bits < 7; bits++ ) {

			image::astc_range range;

			range.bits = static_cast < uint8_t > ( bits );
			range.trits = kind == 1;
			range.quints = kind == 2;

			int32_t count = ( kind == 0 ? 1 : kind == 1 ? 3 : 5 ) << bits;

			for ( int32_t weights = 0; weights < 2; weights++ ) {

				int32_t top = weights ? 64 : 255;

				if ( count > ( weights ? 32 : 192 ) || count < ( weights ? 2 : 6 ) )
					continue;

				stock::list < int32_t > values;

				for ( int32_t i = 0; i < count; i++ )
					values.push ( weights ? image::astc_weight_widen ( range, static_cast < uint8_t > ( i ) ) : image::astc_color_widen ( range, static_cast < uint8_t > ( i ) ) );

				stock::sort_stable ( values, [ ] ( int32_t a, int32_t b ) {

					return a < b;

				} );

				bool fine = true;

				for ( int32_t i = 0; i < count; i++ )
					fine = fine && values [ i ] + values [ count - 1 - i ] == top && stock::abs ( values [ i ] * ( count - 1 ) - i * top ) <= 2 * ( count - 1 );

				report.expect ( fine, stock::writer ( ).number ( count ).add ( weights ? " weights" : " colors" ).add ( " are spread evenly and mirror each other" ).get ( ) );

			}

		}

}

void tests::blocks_of_astc_mix_by_a_grid ( check& report ) {

	const uint8_t whole [ 16 ] = { 0xfc, 0xfd, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0x40, 0, 0x80, 0, 0xc0, 0xff, 0xff };
	block_writer made;
	uint16_t rgba [ 144 * 4 ];

	image::astc_block ( whole, 12, 12, image::astc_finish::LINEAR, rgba );
	report.expect ( block_texel ( rgba, 0, 64, 128, 192, 255 ) && block_texel ( rgba, 143, 64, 128, 192, 255 ), "a block of one color" );
	image::astc_block ( whole, 12, 12, image::astc_finish::HALVES, rgba );
	report.expect ( block_texel ( rgba, 143, 0x3400, 0x3800, 0x3a00, 0x3c00 ), "and as halves" );

	const uint8_t colors [ 6 ] = { 10, 250, 0, 255, 20, 30 };

	made.put ( 0x42, 11 );
	made.put ( 0, 2 );
	made.put ( 8, 4 );

	for ( uint8_t one : colors )
		made.put ( one, 8 );

	for ( int32_t i = 0; i < 16; i++ )
		for ( int32_t bit = 0; bit < 2; bit++ ) {

			made.at = 127 - i * 2 - bit;
			made.put ( static_cast < uint32_t > ( i >> bit ) & 1, 1 );

		}

	image::astc_block ( made.bytes, 4, 4, image::astc_finish::LINEAR, rgba );
	report.expect ( block_texel ( rgba, 0, 10, 0, 20, 255 ) && block_texel ( rgba, 3, 250, 255, 30, 255 ), "a weight for every texel" );
	report.expect ( rgba [ 4 ] == 89 && rgba [ 8 ] == 171, "of 21 and 43 of 64 between" );
	image::astc_block ( made.bytes, 8, 8, image::astc_finish::LINEAR, rgba );
	report.expect ( block_texel ( rgba, 0, 10, 0, 20, 255 ) && block_texel ( rgba, 7, 250, 255, 30, 255 ), "the same grid stretched over a larger block" );
	report.expect ( rgba [ 2 * 4 ] > 10 && rgba [ 2 * 4 ] < rgba [ 4 * 4 ] && rgba [ 4 * 4 ] < rgba [ 6 * 4 ], "slopes between its weights" );

	const uint8_t nothing [ 16 ] = { };

	image::astc_block ( nothing, 4, 4, image::astc_finish::LINEAR, rgba );
	report.expect ( block_texel ( rgba, 0, 255, 0, 255, 255 ), "a block that breaks the rules is magenta" );

}

void tests::blocks_of_astc_match_another_decoder ( check& report ) {

	const int32_t sides [ 3 ] = { 4, 6, 8 };
	const image::astc_finish finishes [ 3 ] = { image::astc_finish::LINEAR, image::astc_finish::SCREEN, image::astc_finish::HALVES };
	const uint32_t expected [ 3 ] [ 3 ] = { { 0xa626a14c, 0x3cc7ac75, 0x73601321 }, { 0x3e37e65b, 0xfe32c199, 0x0ed4e9b5 }, { 0x1127ea42, 0x54bb6e17, 0xcf687255 } };
	const char* const told [ 3 ] = { "plain colors are what Arm's decoder gives", "so are screen colors, with alpha widened as the format says", "and so is light" };
	stock::list < uint8_t > noise;
	uint32_t state = 35;

	for ( int32_t i = 0; i < BLOCKS_NOISE * 16; i++ )
		noise.push ( static_cast < uint8_t > ( image_files_noise ( state ) ) );

	for ( int32_t s = 0; s < 3; s++ )
		for ( int32_t f = 0; f < 3; f++ ) {

			uint32_t sum = 0;

			for ( int32_t i = 0; i < BLOCKS_NOISE; i++ ) {

				uint16_t rgba [ SURFACE_TEXELS_MOST * 4 ];

				image::astc_block ( noise.data ( ) + i * 16, sides [ s ], sides [ s ], finishes [ f ], rgba );
				sum = stock::crc32 ( rgba, sides [ s ] * sides [ s ] * 8, sum );

			}

			report.expect ( sum == expected [ s ] [ f ], told [ f ] );

		}

}

void tests::blocks_of_noise_never_harm ( check& report ) {

	const image::surface_form shapes [ 3 ] = { { image::surface_kind::ASTC, 5, 4 }, { image::surface_kind::ASTC, 12, 12 }, { image::surface_kind::ASTC_HALVES, 8, 6 } };
	uint32_t state = 5;
	bool fine = true;

	for ( int32_t kind = 1; kind < 21; kind++ ) {

		image::surface_form form;

		if ( kind < 18 )
			form.kind = static_cast < image::surface_kind > ( kind );
		else
			form = shapes [ kind - 18 ];

		stock::list < uint8_t > noise;
		image::picture made;

		noise.resize ( static_cast < int32_t > ( image::surface_bytes ( form, 398, 401 ) ) );

		for ( uint8_t& one : noise )
			one = static_cast < uint8_t > ( image_files_noise ( state ) >> 7 );

		fine = image::surface_read ( noise.data ( ), noise.count ( ), form, 398, 401, made ) == image::status::OK && made.width == 398 && fine;
		fine = image::surface_read ( noise.data ( ), noise.count ( ) - 1, form, 398, 401, made ) == image::status::TRUNCATED && fine;

	}

	report.expect ( fine, "every kind reads any bits, at a size that is no whole number of blocks" );

}

void tests::blocks_tests ( suite& into ) {

	into.add ( "blocks_mix_two_colors", blocks_mix_two_colors );
	into.add ( "blocks_mix_one_channel", blocks_mix_one_channel );
	into.add ( "blocks_of_bc7_mix_by_weight", blocks_of_bc7_mix_by_weight );
	into.add ( "blocks_of_bc6_hold_bright_light", blocks_of_bc6_hold_bright_light );
	into.add ( "blocks_of_etc_add_steps", blocks_of_etc_add_steps );
	into.add ( "blocks_of_etc_have_three_more_forms", blocks_of_etc_have_three_more_forms );
	into.add ( "blocks_of_eac_step_one_channel", blocks_of_eac_step_one_channel );
	into.add ( "blocks_of_astc_pack_threes_and_fives", blocks_of_astc_pack_threes_and_fives );
	into.add ( "blocks_of_astc_widen_evenly", blocks_of_astc_widen_evenly );
	into.add ( "blocks_of_astc_mix_by_a_grid", blocks_of_astc_mix_by_a_grid );
	into.add ( "blocks_of_astc_match_another_decoder", blocks_of_astc_match_another_decoder );
	into.add ( "blocks_of_noise_never_harm", blocks_of_noise_never_harm );

}