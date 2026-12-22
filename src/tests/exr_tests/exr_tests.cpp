#include "tests/exr_tests/exr_tests.h"
#include "tests/image_files_tests/image_files_tests.h"
#include "image/decoding/decoding.h"
#include "image/exr/unpacking/unpacking.h"
#include "image/output/output.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/half/half.h"
#include "stock/strings/writer/writer.h"

bool tests::exr_holds ( const image::picture& read, const exr_paper& paper, const int32_t* sources ) {

	int32_t channels = read.channels ( );

	for ( int32_t y = 0; y < read.height; y++ ) {

		for ( int32_t x = 0; x < read.width; x++ ) {

			for ( int32_t i = 0; i < channels; i++ ) {

				image::exr_sample kind = paper.kinds [ sources [ i ] ];
				uint32_t bits = exr_value ( sources [ i ], x + paper.shown [ 0 ], y + paper.shown [ 1 ], kind );
				uint32_t found = stock::read_le32 ( read.row ( y ) + ( x * channels + i ) * 4 );
				float wanted = kind == image::exr_sample::HALF ? stock::half_to_float ( static_cast < uint16_t > ( bits ) ) : static_cast < float > ( bits );

				if ( found != ( kind == image::exr_sample::FLOAT32 ? bits : __builtin_bit_cast ( uint32_t, wanted ) ) )
					return false;

			}

		}

	}

	return !read.empty ( );

}

void tests::exr_blocks ( image::exr_packing packing, stock::list < uint8_t >& into ) {

	const char* names [ 1 ] = { "Y" };
	const image::exr_sample kinds [ 1 ] = { image::exr_sample::HALF };
	const uint32_t firsts [ 4 ] = { 0xBC00, 0xC000, 0xC400, 0xC800 };
	exr_paper paper;

	paper.names = names;
	paper.kinds = kinds;
	paper.channels = 1;
	paper.data [ 2 ] = paper.shown [ 2 ] = 4;
	paper.data [ 3 ] = paper.shown [ 3 ] = 5;
	paper.packing = packing;
	into.clear ( );
	image::put_le32 ( into, EXR_MAGIC );
	image::put_le32 ( into, 2 );
	exr_put_header ( into, paper, nullptr, 0 );
	image::put_le32 ( into, static_cast < uint32_t > ( into.count ( ) + 8 ) );
	image::put_le32 ( into, 0 );
	image::put_le32 ( into, 0 );
	image::put_le32 ( into, 12 );

	for ( uint32_t first : firsts ) {

		image::put_be16 ( into, first );
		image::put8 ( into, EXR_B44_FLAT_MARK );

	}

}

void tests::exr_reads_every_kind_of_number ( check& report ) {

	const char* names [ 3 ] = { "B", "G", "R" };
	const image::exr_sample kinds [ 3 ] = { image::exr_sample::UINT32, image::exr_sample::FLOAT32, image::exr_sample::HALF };
	exr_paper paper;
	stock::list < uint8_t > file;
	image::picture read;
	stock::text why;
	float pixel [ 4 ] = { };

	paper.names = names;
	paper.kinds = kinds;
	paper.channels = 3;
	exr_write ( paper, file );

	int32_t at = file.count ( ) - 10;

	stock::write_le32 ( file.data ( ) + at, 70000 );
	stock::write_le32 ( file.data ( ) + at + 4, 0xBE800000u );
	stock::write_le16 ( file.data ( ) + at + 8, 0x4900 );
	report.expect ( image::decoding_read ( file.data ( ), file.count ( ), nullptr, read, why ), why.get ( ) );
	read.read ( 0, 0, pixel );
	report.expect ( pixel [ 0 ] == 10.0f && pixel [ 1 ] == -0.25f && pixel [ 2 ] == 70000.0f, "a half of 10, a float of -0.25 and a whole 70000 come back as they were" );
	report.expect ( !read.srgb, "and are light, not screen values" );

}

void tests::exr_reads_every_packing ( check& report ) {

	const char* names [ 4 ] = { "A", "B", "G", "R" };
	const image::exr_sample kinds [ 4 ] = { image::exr_sample::HALF, image::exr_sample::UINT32, image::exr_sample::FLOAT32, image::exr_sample::HALF };
	const int32_t sources [ 4 ] = { 3, 2, 1, 0 };
	const char* packings [ 6 ] = { "nothing", "runs", "a zipped line", "zipped lines", "waves", "24-bit floats" };
	const int32_t sizes [ 3 ] [ 2 ] = { { 93, 70 }, { 64, 32 }, { 1, 5 } };

	for ( const int32_t* size : sizes ) {

		for ( int32_t packing = 0; packing < 6; packing++ ) {

			exr_paper paper;
			stock::list < uint8_t > file;
			image::picture read;

			paper.names = names;
			paper.kinds = kinds;
			paper.channels = 4;
			paper.data [ 2 ] = paper.shown [ 2 ] = size [ 0 ] - 1;
			paper.data [ 3 ] = paper.shown [ 3 ] = size [ 1 ] - 1;
			paper.packing = static_cast < image::exr_packing > ( packing );
			exr_write ( paper, file );
			report.expect ( image::exr_read ( file.data ( ), file.count ( ), read ) == image::status::OK && read.width == size [ 0 ] && read.height == size [ 1 ] && exr_holds ( read, paper, sources ), stock::writer ( ).add ( "every number comes back from " ).add ( packings [ packing ] ).add ( ", " ).number ( size [ 0 ] ).add ( " by " ).number ( size [ 1 ] ).get ( ) );

		}

	}

}

void tests::exr_reads_blocks_of_sixteen ( check& report ) {

	const uint8_t steps [ 14 ] = { 0xBC, 0x00, 0x06, 0x18, 0x20, 0x82, 0x08, 0x20, 0x82, 0x08, 0x20, 0x82, 0x08, 0x20 };
	const uint8_t flat [ 3 ] = { 0x3F, 0xFF, 0xFC };
	uint16_t out [ 16 ];
	bool fine = true;

	image::exr_unpack_block ( steps, false, out );

	for ( int32_t i = 0; i < 16; i++ )
		fine = fine && out [ i ] == ( i < 4 ? 0x3C00 : 0x3C02 );

	report.expect ( fine, "a first value of 1.0 and one step of one, doubled, down the first column lifts the three lower rows by two" );
	image::exr_unpack_block ( flat, true, out );
	fine = true;

	for ( uint16_t value : out )
		fine = fine && value == 0xC000;

	report.expect ( fine, "three bytes hold sixteen times -2" );

	stock::list < uint8_t > file;
	image::picture read;
	const float corners [ 4 ] = { 1.0f, 2.0f, 4.0f, 8.0f };

	exr_blocks ( image::exr_packing::B44A, file );
	fine = image::exr_read ( file.data ( ), file.count ( ), read ) == image::status::OK && read.width == 5 && read.height == 6;

	for ( int32_t i = 0; fine && i < 30; i++ ) {

		float pixel [ 4 ] = { };

		read.read ( i % 5, i / 5, pixel );
		fine = pixel [ 0 ] == corners [ ( i % 5 ) / 4 + i / 20 * 2 ];

	}

	report.expect ( fine, "a picture of 5 by 6 is four blocks, cut at its right and lower edges" );

}

void tests::exr_reads_tiles_and_leaves_smaller_levels ( check& report ) {

	const char* names [ 1 ] = { "Y" };
	const image::exr_sample kinds [ 1 ] = { image::exr_sample::HALF };
	const int32_t sources [ 1 ] = { 0 };

	for ( int32_t levels = 0; levels < 2; levels++ ) {

		exr_paper paper;
		stock::list < uint8_t > file;
		image::picture read;

		paper.names = names;
		paper.kinds = kinds;
		paper.channels = 1;
		paper.data [ 2 ] = paper.shown [ 2 ] = 74;
		paper.data [ 3 ] = paper.shown [ 3 ] = 40;
		paper.tile = 16;
		paper.levels = levels == 1;
		paper.packing = image::exr_packing::ZIP;
		exr_write ( paper, file );
		report.expect ( image::exr_read ( file.data ( ), file.count ( ), read ) == image::status::OK && read.form == image::layout::GRAY32F && exr_holds ( read, paper, sources ), levels == 1 ? "with smaller levels stored behind it, the full size is what is read" : "15 tiles of 16 by 16, cut at the edges, make one gray picture" );

	}

}

void tests::exr_shows_the_display_window ( check& report ) {

	const char* names [ 3 ] = { "B", "G", "R" };
	const image::exr_sample kinds [ 3 ] = { image::exr_sample::HALF, image::exr_sample::HALF, image::exr_sample::HALF };
	const int32_t sources [ 3 ] = { 2, 1, 0 };
	exr_paper paper;
	stock::list < uint8_t > file;
	image::picture read;
	float inside [ 4 ] = { };
	float outside [ 4 ] = { };

	paper.names = names;
	paper.kinds = kinds;
	paper.channels = 3;
	paper.data [ 0 ] = -5;
	paper.data [ 1 ] = -3;
	paper.data [ 2 ] = 30;
	paper.data [ 3 ] = 40;
	paper.shown [ 0 ] = 2;
	paper.shown [ 1 ] = 1;
	paper.shown [ 2 ] = 21;
	paper.shown [ 3 ] = 12;
	exr_write ( paper, file );
	report.expect ( image::exr_read ( file.data ( ), file.count ( ), read ) == image::status::OK && read.width == 20 && read.height == 12 && read.form == image::layout::RGB32F && exr_holds ( read, paper, sources ), "a render wider than what is shown is cut to it" );

	paper.data [ 0 ] = 4;
	paper.data [ 1 ] = 5;
	paper.data [ 2 ] = 9;
	paper.data [ 3 ] = 7;
	exr_write ( paper, file );
	report.expect ( image::exr_read ( file.data ( ), file.count ( ), read ) == image::status::OK && read.width == 20 && read.height == 12, "a smaller one keeps the shown size" );
	read.read ( 2, 4, inside );
	read.read ( 1, 4, outside );
	report.expect ( inside [ 0 ] == stock::half_to_float ( static_cast < uint16_t > ( exr_value ( 2, 4, 5, image::exr_sample::HALF ) ) ) && inside [ 3 ] == 1.0f && outside [ 0 ] == 0.0f && outside [ 3 ] == 0.0f, "clear outside what was rendered" );

}

void tests::exr_reads_a_layer_and_the_first_part ( check& report ) {

	const char* names [ 4 ] = { "beauty.B", "beauty.G", "beauty.R", "depth.Z" };
	const char* plain [ 3 ] = { "B", "G", "R" };
	const image::exr_sample kinds [ 4 ] = { image::exr_sample::HALF, image::exr_sample::HALF, image::exr_sample::HALF, image::exr_sample::FLOAT32 };
	const int32_t sources [ 3 ] = { 2, 1, 0 };
	exr_paper first;
	exr_paper second;
	stock::list < uint8_t > file;
	image::picture read;

	first.names = names;
	first.kinds = kinds;
	first.channels = 4;
	first.data [ 2 ] = first.shown [ 2 ] = 11;
	first.data [ 3 ] = first.shown [ 3 ] = 6;
	exr_write ( first, file );
	report.expect ( image::exr_read ( file.data ( ), file.count ( ), read ) == image::status::OK && read.channels ( ) == 3 && exr_holds ( read, first, sources ), "colors kept in a named layer are found" );

	second = first;
	second.names = plain;
	second.channels = 3;
	second.data [ 3 ] = second.shown [ 3 ] = 3;
	file.clear ( );
	image::put_le32 ( file, EXR_MAGIC );
	image::put_le32 ( file, 2u | EXR_PARTS );
	exr_put_header ( file, first, "scanlineimage", 7 );
	exr_put_header ( file, second, "scanlineimage", 4 );
	image::put8 ( file, 0 );

	int32_t table = file.count ( );

	image::put_zeros ( file, 11 * 8 );
	exr_put_part ( file, first, 0, table, 7 );
	exr_put_part ( file, second, 1, table + 56, 4 );
	report.expect ( image::exr_read ( file.data ( ), file.count ( ), read ) == image::status::OK && read.height == 7 && exr_holds ( read, first, sources ), "a file of two pictures gives its first" );

	stock::list < uint8_t > deep;

	image::put_le32 ( deep, EXR_MAGIC );
	image::put_le32 ( deep, 2u | EXR_PARTS );
	exr_put_header ( deep, first, "deepscanline", 7 );
	exr_put_header ( deep, second, "scanlineimage", 4 );
	image::put8 ( deep, 0 );
	table = deep.count ( );
	image::put_zeros ( deep, 11 * 8 );
	exr_put_part ( deep, second, 1, table + 56, 4 );
	report.expect ( image::exr_read ( deep.data ( ), deep.count ( ), read ) == image::status::OK && read.height == 4 && exr_holds ( read, second, sources ), "or its first that is not deep" );

}

void tests::exr_survives_damage ( check& report ) {

	const char* names [ 3 ] = { "B", "G", "R" };
	const image::exr_sample kinds [ 3 ] = { image::exr_sample::HALF, image::exr_sample::FLOAT32, image::exr_sample::HALF };

	for ( int32_t packing = 0; packing < EXR_PACKINGS; packing++ ) {

		exr_paper paper;
		stock::list < uint8_t > file;

		paper.names = names;
		paper.kinds = kinds;
		paper.channels = 3;
		paper.data [ 2 ] = paper.shown [ 2 ] = packing == 4 ? 63 : 18;
		paper.data [ 3 ] = paper.shown [ 3 ] = packing == 4 ? 31 : 10;
		paper.tile = packing % 2 == 1 ? 8 : 0;
		paper.packing = static_cast < image::exr_packing > ( packing );

		if ( packing < 6 )
			exr_write ( paper, file );
		else
			exr_blocks ( static_cast < image::exr_packing > ( packing ), file );

		report.expect ( image_files_survive_damage ( file, image::exr_read, 17u + static_cast < uint32_t > ( packing ) ), stock::writer ( ).add ( "packing " ).number ( packing ).add ( " cut anywhere or scrambled 3000 times never harms" ).get ( ) );

	}

}

void tests::exr_tests ( suite& into ) {

	into.add ( "exr_reads_every_kind_of_number", exr_reads_every_kind_of_number );
	into.add ( "exr_reads_every_packing", exr_reads_every_packing );
	into.add ( "exr_reads_blocks_of_sixteen", exr_reads_blocks_of_sixteen );
	into.add ( "exr_reads_tiles_and_leaves_smaller_levels", exr_reads_tiles_and_leaves_smaller_levels );
	into.add ( "exr_shows_the_display_window", exr_shows_the_display_window );
	into.add ( "exr_reads_a_layer_and_the_first_part", exr_reads_a_layer_and_the_first_part );
	into.add ( "exr_survives_damage", exr_survives_damage );

}