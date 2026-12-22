#include "tests/image_files_tests/image_files_tests.h"
#include "image/bmp/bmp.h"
#include "image/tga/tga.h"
#include "image/hdr/hdr.h"
#include "stock/math/scalar/scalar.h"
#include "image/convert/convert.h"
#include "image/output/output.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/endian/endian.h"
#include "stock/essentials/basics/basics.h"

uint32_t tests::image_files_noise ( uint32_t& seed ) {

	seed = seed * 1664525u + 1013904223u;

	return seed >> 8;

}

void tests::image_files_random ( image::picture& made, int32_t wide, int32_t high, image::layout form, uint32_t seed ) {

	uint32_t state = seed;

	made.create ( wide, high, form );

	for ( int64_t i = 0; i < made.bytes ( ); i++ )
		made.pixels [ i ] = static_cast < uint8_t > ( image_files_noise ( state ) );

}

bool tests::image_files_pixel ( const image::picture& from, int32_t x, int32_t y, uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha ) {

	if ( from.empty ( ) || x >= from.width || y >= from.height )
		return false;

	float pixel [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
	int32_t wanted [ 4 ] = { red, green, blue, alpha };

	from.read ( x, y, pixel );

	for ( int32_t i = 0; i < 4; i++ )
		if ( static_cast < int32_t > ( pixel [ i ] * 255.0f + 0.5f ) != wanted [ i ] )
			return false;

	return true;

}

void tests::bmp_head ( stock::list < uint8_t >& into, int32_t info, int32_t wide, int32_t high, int32_t bits, uint32_t compression, int32_t colors, int32_t extra ) {

	into.clear ( );
	image::put8 ( into, 'B' );
	image::put8 ( into, 'M' );
	image::put_le32 ( into, 0 );
	image::put_le32 ( into, 0 );
	image::put_le32 ( into, static_cast < uint32_t > ( 14 + info + extra + colors * ( info == 12 ? 3 : 4 ) ) );
	image::put_le32 ( into, static_cast < uint32_t > ( info ) );

	if ( info == 12 ) {

		image::put_le16 ( into, static_cast < uint32_t > ( wide ) );
		image::put_le16 ( into, static_cast < uint32_t > ( high ) );
		image::put_le16 ( into, 1 );
		image::put_le16 ( into, static_cast < uint32_t > ( bits ) );

		return;

	}

	image::put_le32 ( into, static_cast < uint32_t > ( wide ) );
	image::put_le32 ( into, static_cast < uint32_t > ( high ) );
	image::put_le16 ( into, 1 );
	image::put_le16 ( into, static_cast < uint32_t > ( bits ) );
	image::put_le32 ( into, compression );
	image::put_le32 ( into, 0 );
	image::put_le32 ( into, 0 );
	image::put_le32 ( into, 0 );
	image::put_le32 ( into, static_cast < uint32_t > ( colors ) );
	image::put_le32 ( into, 0 );
	image::put_zeros ( into, info - 40 );

}

void tests::tga_head ( stock::list < uint8_t >& into, int32_t kind, int32_t map_first, int32_t map_length, int32_t map_bits, int32_t wide, int32_t high, int32_t bits, int32_t descriptor ) {

	into.clear ( );
	image::put8 ( into, 0 );
	image::put8 ( into, map_length > 0 ? 1 : 0 );
	image::put8 ( into, static_cast < uint32_t > ( kind ) );
	image::put_le16 ( into, static_cast < uint32_t > ( map_first ) );
	image::put_le16 ( into, static_cast < uint32_t > ( map_length ) );
	image::put8 ( into, static_cast < uint32_t > ( map_bits ) );
	image::put_le16 ( into, 0 );
	image::put_le16 ( into, 0 );
	image::put_le16 ( into, static_cast < uint32_t > ( wide ) );
	image::put_le16 ( into, static_cast < uint32_t > ( high ) );
	image::put8 ( into, static_cast < uint32_t > ( bits ) );
	image::put8 ( into, static_cast < uint32_t > ( descriptor ) );

}

bool tests::image_files_survive_damage ( const stock::list < uint8_t >& good, image_reader read, uint32_t seed ) {

	image::picture made;
	bool fine = true;

	for ( int32_t cut = 0; cut < good.count ( ); cut++ ) {

		image::status found = read ( good.data ( ), cut, made );

		fine = fine && ( found == image::status::OK ? !made.empty ( ) : made.empty ( ) );

	}

	stock::list < uint8_t > broken;
	uint32_t state = seed;

	for ( int32_t round = 0; round < 3000; round++ ) {

		broken = good;

		int32_t changes = 1 + static_cast < int32_t > ( image_files_noise ( state ) % 4 );

		for ( int32_t i = 0; i < changes; i++ )
			broken [ static_cast < int32_t > ( image_files_noise ( state ) % static_cast < uint32_t > ( broken.count ( ) ) ) ] = static_cast < uint8_t > ( image_files_noise ( state ) );

		image::status found = read ( broken.data ( ), broken.count ( ), made );

		fine = fine && ( found == image::status::OK ? !made.empty ( ) && image::size_allowed ( made.width, made.height ) : made.empty ( ) );

	}

	return fine;

}

void tests::bmp_reads_palette_depths ( check& report ) {

	stock::list < uint8_t > file;
	image::picture made;

	const uint8_t two_colors [ 8 ] = { 30, 20, 10, 0, 50, 100, 200, 0 };
	const uint8_t one_bit [ 8 ] = { 0xA0, 0, 0, 0, 0x60, 0, 0, 0 };

	bmp_head ( file, 40, 3, 2, 1, BMP_RGB, 2, 0 );
	image::put_bytes ( file, two_colors, 8 );
	image::put_bytes ( file, one_bit, 8 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::OK, "a one-bit picture reads" );
	report.expect ( made.width == 3 && made.height == 2 && made.form == image::layout::RGB8 && made.srgb && !made.premultiplied, "as sRGB color with its size" );
	report.expect ( image_files_pixel ( made, 0, 0, 10, 20, 30, 255 ) && image_files_pixel ( made, 1, 0, 200, 100, 50, 255 ) && image_files_pixel ( made, 2, 0, 200, 100, 50, 255 ), "the last file row is the top row" );
	report.expect ( image_files_pixel ( made, 0, 1, 200, 100, 50, 255 ) && image_files_pixel ( made, 1, 1, 10, 20, 30, 255 ) && image_files_pixel ( made, 2, 1, 200, 100, 50, 255 ), "the first file row is the bottom row" );

	const uint8_t four_colors [ 16 ] = { 3, 2, 1, 0, 6, 5, 4, 0, 9, 8, 7, 0, 12, 11, 10, 0 };
	const uint8_t two_bit [ 4 ] = { 0xE4, 0, 0, 0 };

	bmp_head ( file, 40, 4, 1, 2, BMP_RGB, 4, 0 );
	image::put_bytes ( file, four_colors, 16 );
	image::put_bytes ( file, two_bit, 4 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::OK, "a two-bit picture reads" );
	report.expect ( image_files_pixel ( made, 0, 0, 10, 11, 12, 255 ) && image_files_pixel ( made, 3, 0, 1, 2, 3, 255 ), "two-bit indices go from the high bits down" );

	bmp_head ( file, 40, 3, 1, 4, BMP_RGB, 16, 0 );

	for ( int32_t i = 0; i < 16; i++ ) {

		uint8_t entry [ 4 ] = { static_cast < uint8_t > ( i * 17 ), static_cast < uint8_t > ( i * 17 ), static_cast < uint8_t > ( i * 17 ), 0 };

		image::put_bytes ( file, entry, 4 );

	}

	const uint8_t four_bit [ 4 ] = { 0x1F, 0x70, 0, 0 };

	image::put_bytes ( file, four_bit, 4 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.form == image::layout::GRAY8, "a gray palette gives a gray picture" );
	report.expect ( made.pixels [ 0 ] == 17 && made.pixels [ 1 ] == 255 && made.pixels [ 2 ] == 119, "four-bit indices take high then low nibbles" );

	const uint8_t three_colors [ 12 ] = { 3, 2, 1, 0, 6, 5, 4, 0, 9, 8, 7, 0 };
	const uint8_t eight_bit [ 8 ] = { 2, 0, 0, 0, 1, 200, 0, 0 };

	bmp_head ( file, 40, 2, -2, 8, BMP_RGB, 3, 0 );
	image::put_bytes ( file, three_colors, 12 );
	image::put_bytes ( file, eight_bit, 8 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::OK, "a top-down eight-bit picture reads" );
	report.expect ( image_files_pixel ( made, 0, 0, 7, 8, 9, 255 ) && image_files_pixel ( made, 1, 0, 1, 2, 3, 255 ) && image_files_pixel ( made, 0, 1, 4, 5, 6, 255 ), "top-down rows come in order" );
	report.expect ( image_files_pixel ( made, 1, 1, 0, 0, 0, 255 ), "an index past the palette is black" );

	const uint8_t core_colors [ 6 ] = { 0, 0, 255, 255, 0, 0 };
	const uint8_t core_pixel [ 4 ] = { 1, 0, 0, 0 };

	bmp_head ( file, 12, 1, 1, 8, BMP_RGB, 2, 0 );
	image::put_bytes ( file, core_colors, 6 );
	image::put_bytes ( file, core_pixel, 4 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::OK && image_files_pixel ( made, 0, 0, 0, 0, 255, 255 ), "the old core header with three-byte palette entries" );

}

void tests::bmp_reads_true_color_and_bit_fields ( check& report ) {

	stock::list < uint8_t > file;
	image::picture made;
	image::picture flipped;

	const uint8_t bottom_up [ 16 ] = { 255, 0, 0, 7, 8, 9, 0, 0, 0, 0, 255, 0, 255, 0, 0, 0 };
	const uint8_t top_down [ 16 ] = { 0, 0, 255, 0, 255, 0, 0, 0, 255, 0, 0, 7, 8, 9, 0, 0 };

	bmp_head ( file, 40, 2, 2, 24, BMP_RGB, 0, 0 );
	image::put_bytes ( file, bottom_up, 16 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.form == image::layout::RGB8, "a 24-bit picture reads" );
	report.expect ( image_files_pixel ( made, 0, 0, 255, 0, 0, 255 ) && image_files_pixel ( made, 1, 0, 0, 255, 0, 255 ) && image_files_pixel ( made, 0, 1, 0, 0, 255, 255 ) && image_files_pixel ( made, 1, 1, 9, 8, 7, 255 ), "blue, green, red order and padded rows" );
	bmp_head ( file, 124, 2, -2, 24, BMP_RGB, 0, 0 );
	image::put_bytes ( file, top_down, 16 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), flipped ) == image::status::OK && flipped.same ( made ), "a top-down file with a version 5 header gives the same picture" );

	bmp_head ( file, 40, 4, 1, 16, BMP_RGB, 0, 0 );
	image::put_le16 ( file, 0x7C00 );
	image::put_le16 ( file, 0x03E0 );
	image::put_le16 ( file, 0x001F );
	image::put_le16 ( file, 0x4210 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::OK, "a 16-bit picture reads" );
	report.expect ( image_files_pixel ( made, 0, 0, 255, 0, 0, 255 ) && image_files_pixel ( made, 1, 0, 0, 255, 0, 255 ) && image_files_pixel ( made, 2, 0, 0, 0, 255, 255 ) && image_files_pixel ( made, 3, 0, 132, 132, 132, 255 ), "five bits a channel by default, scaled to the full range" );

	bmp_head ( file, 40, 2, 1, 16, BMP_BITFIELDS, 0, 12 );
	image::put_le32 ( file, 0xF800 );
	image::put_le32 ( file, 0x07E0 );
	image::put_le32 ( file, 0x001F );
	image::put_le16 ( file, 0xF800 );
	image::put_le16 ( file, 0x0400 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::OK, "16-bit bit fields read" );
	report.expect ( image_files_pixel ( made, 0, 0, 255, 0, 0, 255 ) && image_files_pixel ( made, 1, 0, 0, 130, 0, 255 ), "a six-bit green field" );
	file [ 54 ] = 0x0F;
	file [ 55 ] = 0xF0;
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::BAD_HEADER && made.empty ( ), "a mask with a gap is refused" );

	const uint8_t no_alpha [ 8 ] = { 1, 2, 3, 0, 4, 5, 6, 0 };
	const uint8_t some_alpha [ 8 ] = { 1, 2, 3, 128, 4, 5, 6, 0 };

	bmp_head ( file, 40, 2, 1, 32, BMP_RGB, 0, 0 );
	image::put_bytes ( file, no_alpha, 8 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.form == image::layout::RGB8, "a 32-bit picture with an empty fourth byte has no alpha" );
	report.expect ( image_files_pixel ( made, 0, 0, 3, 2, 1, 255 ) && image_files_pixel ( made, 1, 0, 6, 5, 4, 255 ), "and its colors read" );
	bmp_head ( file, 40, 2, 1, 32, BMP_RGB, 0, 0 );
	image::put_bytes ( file, some_alpha, 8 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.form == image::layout::RGBA8, "a 32-bit picture with a used fourth byte keeps it as alpha" );
	report.expect ( image_files_pixel ( made, 0, 0, 3, 2, 1, 128 ) && image_files_pixel ( made, 1, 0, 6, 5, 4, 0 ), "alpha values are kept" );

	const uint8_t fields [ 8 ] = { 10, 20, 30, 0, 40, 50, 60, 255 };

	bmp_head ( file, 108, 2, 1, 32, BMP_BITFIELDS, 0, 0 );
	stock::write_le32 ( file.data ( ) + 54, 0x000000FF );
	stock::write_le32 ( file.data ( ) + 58, 0x0000FF00 );
	stock::write_le32 ( file.data ( ) + 62, 0x00FF0000 );
	stock::write_le32 ( file.data ( ) + 66, 0xFF000000 );
	image::put_bytes ( file, fields, 8 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.form == image::layout::RGBA8, "a version 4 header with an alpha mask" );
	report.expect ( image_files_pixel ( made, 0, 0, 10, 20, 30, 0 ) && image_files_pixel ( made, 1, 0, 40, 50, 60, 255 ), "masks in any order, and a declared alpha of zero is kept" );

}

void tests::bmp_reads_run_length_pixels ( check& report ) {

	stock::list < uint8_t > file;
	image::picture made;

	const uint8_t four_colors [ 16 ] = { 3, 2, 1, 0, 6, 5, 4, 0, 9, 8, 7, 0, 12, 11, 10, 0 };
	const uint8_t eight [ 20 ] = { 4, 1, 0, 0, 0, 3, 2, 3, 2, 0, 1, 1, 0, 0, 0, 2, 2, 0, 2, 3 };

	bmp_head ( file, 40, 4, 3, 8, BMP_RLE8, 4, 0 );
	image::put_bytes ( file, four_colors, 16 );
	image::put_bytes ( file, eight, 20 );
	image::put8 ( file, 0 );
	image::put8 ( file, 1 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::OK, "an RLE8 picture reads" );
	report.expect ( made.form == image::layout::RGBA8, "skipped pixels make the picture carry alpha" );
	report.expect ( image_files_pixel ( made, 0, 2, 4, 5, 6, 255 ) && image_files_pixel ( made, 3, 2, 4, 5, 6, 255 ), "a run fills the bottom row" );
	report.expect ( image_files_pixel ( made, 0, 1, 7, 8, 9, 255 ) && image_files_pixel ( made, 1, 1, 10, 11, 12, 255 ) && image_files_pixel ( made, 2, 1, 7, 8, 9, 255 ) && image_files_pixel ( made, 3, 1, 4, 5, 6, 255 ), "an absolute run with its padding byte, then a run" );
	report.expect ( image_files_pixel ( made, 0, 0, 0, 0, 0, 0 ) && image_files_pixel ( made, 1, 0, 0, 0, 0, 0 ) && image_files_pixel ( made, 2, 0, 10, 11, 12, 255 ), "a delta skips pixels and leaves them clear" );

	const uint8_t nibbles [ 4 ] = { 4, 0x12, 0, 1 };

	bmp_head ( file, 40, 4, 1, 4, BMP_RLE4, 4, 0 );
	image::put_bytes ( file, four_colors, 16 );
	image::put_bytes ( file, nibbles, 4 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.form == image::layout::RGB8, "an RLE4 picture with every pixel set has no alpha" );
	report.expect ( image_files_pixel ( made, 0, 0, 4, 5, 6, 255 ) && image_files_pixel ( made, 1, 0, 7, 8, 9, 255 ) && image_files_pixel ( made, 2, 0, 4, 5, 6, 255 ), "an RLE4 run alternates its two nibbles" );

	const uint8_t absolute [ 8 ] = { 0, 3, 0x12, 0x30, 1, 0x00, 0, 1 };

	bmp_head ( file, 40, 4, 1, 4, BMP_RLE4, 4, 0 );
	image::put_bytes ( file, four_colors, 16 );
	image::put_bytes ( file, absolute, 8 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::OK, "an RLE4 absolute run" );
	report.expect ( image_files_pixel ( made, 0, 0, 4, 5, 6, 255 ) && image_files_pixel ( made, 2, 0, 10, 11, 12, 255 ) && image_files_pixel ( made, 3, 0, 1, 2, 3, 255 ), "takes nibbles in order" );

	const uint8_t over [ 8 ] = { 4, 1, 0, 0, 4, 1, 0, 1 };

	bmp_head ( file, 40, 4, 1, 8, BMP_RLE8, 4, 0 );
	image::put_bytes ( file, four_colors, 16 );
	image::put_bytes ( file, over, 8 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::BAD_DATA && made.empty ( ), "pixels past the last row are refused" );
	file.cut ( file.count ( ) - 6 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::TRUNCATED, "a stream that stops early is truncated" );

}

void tests::bmp_writes_and_reads_back ( check& report ) {

	stock::list < uint8_t > file;
	image::picture start;
	image::picture back;

	image_files_random ( start, 5, 3, image::layout::RGB8, 7 );
	report.expect ( image::bmp_write ( start, file ), "a color picture is written" );
	report.same ( file.count ( ), 54 + 16 * 3, "as 24 bits with rows padded to four bytes" );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), back ) == image::status::OK && back.same ( start ), "and reads back the same" );

	image_files_random ( start, 6, 4, image::layout::RGBA8, 8 );
	start.pixels [ 3 ] = 0;
	report.expect ( image::bmp_write ( start, file ), "a picture with alpha is written" );
	report.same ( file.count ( ), 14 + 108 + 6 * 4 * 4, "as 32 bits with a version 4 header" );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), back ) == image::status::OK && back.same ( start ), "and reads back the same, alpha too" );

	image_files_random ( start, 3, 3, image::layout::GRAY8, 9 );
	report.expect ( image::bmp_write ( start, file ) && image::bmp_read ( file.data ( ), file.count ( ), back ) == image::status::OK && back.form == image::layout::RGB8, "a gray picture is written as color" );
	report.expect ( image_files_pixel ( back, 2, 1, start.pixels [ 5 ], start.pixels [ 5 ], start.pixels [ 5 ], 255 ), "with its gray in every channel" );

	image::picture light;
	const float half [ 4 ] = { 0.5f, 0.5f, 0.5f, 1.0f };

	light.create ( 1, 1, image::layout::RGB32F );
	light.srgb = false;
	light.write ( 0, 0, half );
	report.expect ( image::bmp_write ( light, file ) && image::bmp_read ( file.data ( ), file.count ( ), back ) == image::status::OK, "a linear float picture is written" );
	report.expect ( image_files_pixel ( back, 0, 0, 188, 188, 188, 255 ), "encoded as sRGB bytes" );

	image::picture covered;
	const uint8_t pixel [ 4 ] = { 50, 100, 150, 128 };

	covered.create ( 1, 1, image::layout::RGBA8 );
	covered.srgb = false;
	covered.premultiplied = true;
	stock::bytes_copy ( covered.pixels, pixel, 4 );
	report.expect ( image::bmp_write ( covered, file ) && image::bmp_read ( file.data ( ), file.count ( ), back ) == image::status::OK && !back.premultiplied, "a premultiplied picture is written straight" );
	report.expect ( back.pixels [ 3 ] == 128 && back.pixels [ 1 ] > 220, "its color is divided by alpha" );
	report.expect ( !image::bmp_write ( image::picture ( ), file ), "an empty picture is not written" );

}

void tests::bmp_refuses_damaged_files ( check& report ) {

	stock::list < uint8_t > file;
	image::picture start;
	image::picture made;

	image_files_random ( start, 5, 4, image::layout::RGBA8, 10 );
	image::bmp_write ( start, file );
	report.expect ( image_files_survive_damage ( file, image::bmp_read, 11 ), "cut and scrambled 32-bit files fail cleanly or read" );

	const uint8_t four_colors [ 16 ] = { 3, 2, 1, 0, 6, 5, 4, 0, 9, 8, 7, 0, 12, 11, 10, 0 };
	const uint8_t eight [ 22 ] = { 4, 1, 0, 0, 0, 3, 2, 3, 2, 0, 1, 1, 0, 0, 0, 2, 2, 0, 2, 3, 0, 1 };

	bmp_head ( file, 40, 4, 3, 8, BMP_RLE8, 4, 0 );
	image::put_bytes ( file, four_colors, 16 );
	image::put_bytes ( file, eight, 22 );
	report.expect ( image_files_survive_damage ( file, image::bmp_read, 12 ), "cut and scrambled RLE8 files fail cleanly or read" );

	const uint8_t nibbles [ 8 ] = { 0, 3, 0x12, 0x30, 1, 0x00, 0, 1 };

	bmp_head ( file, 40, 4, 1, 4, BMP_RLE4, 4, 0 );
	image::put_bytes ( file, four_colors, 16 );
	image::put_bytes ( file, nibbles, 8 );
	report.expect ( image_files_survive_damage ( file, image::bmp_read, 13 ), "cut and scrambled RLE4 files fail cleanly or read" );

	const uint8_t not_bmp [ 4 ] = { 'G', 'I', 'F', '8' };

	report.expect ( image::bmp_read ( not_bmp, 4, made ) == image::status::NOT_THIS_FORMAT, "other files are not BMP" );
	bmp_head ( file, 40, 100000, 1, 24, BMP_RGB, 0, 0 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::TOO_LARGE, "a huge width is refused before anything is allocated" );
	bmp_head ( file, 40, 30000, 30000, 24, BMP_RGB, 0, 0 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::TOO_LARGE, "too many pixels are refused" );
	bmp_head ( file, 40, 4, 4, 24, BMP_RGB, 0, 0 );
	image::put_zeros ( file, 40 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::TRUNCATED, "missing rows are truncated" );
	file [ 26 ] = 2;
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::BAD_HEADER, "two planes are refused" );
	bmp_head ( file, 40, 0, 4, 24, BMP_RGB, 0, 0 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::BAD_HEADER, "zero width is refused" );
	bmp_head ( file, 40, 1, 1, 24, BMP_PNG, 0, 0 );
	image::put_zeros ( file, 8 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::UNSUPPORTED, "embedded PNG is not supported" );
	bmp_head ( file, 40, 1, 1, 64, BMP_RGB, 0, 0 );
	image::put_zeros ( file, 8 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::UNSUPPORTED, "64-bit pixels are not supported" );
	bmp_head ( file, 40, 1, 1, 8, BMP_RLE4, 0, 0 );
	image::put_zeros ( file, 1100 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::BAD_HEADER, "RLE4 on eight-bit pixels is refused" );
	bmp_head ( file, 40, 1, 1, 24, BMP_RGB, 0, 0 );
	image::put_zeros ( file, 4 );
	stock::write_le32 ( file.data ( ) + 10, 9999 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::TRUNCATED, "pixels past the end are truncated" );
	stock::write_le32 ( file.data ( ) + 10, 20 );
	report.expect ( image::bmp_read ( file.data ( ), file.count ( ), made ) == image::status::BAD_HEADER && made.empty ( ), "pixels inside the header are refused" );

}

void tests::tga_reads_true_color_gray_and_both_origins ( check& report ) {

	stock::list < uint8_t > file;
	image::picture made;
	image::picture other;

	const uint8_t bottom_left [ 12 ] = { 255, 0, 0, 7, 8, 9, 0, 0, 255, 0, 255, 0 };
	const uint8_t top_left [ 12 ] = { 0, 0, 255, 0, 255, 0, 255, 0, 0, 7, 8, 9 };
	const uint8_t top_right [ 12 ] = { 0, 255, 0, 0, 0, 255, 7, 8, 9, 255, 0, 0 };

	tga_head ( file, TGA_TRUE_COLOR, 0, 0, 0, 2, 2, 24, 0 );
	image::put_bytes ( file, bottom_left, 12 );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.form == image::layout::RGB8 && made.srgb, "a 24-bit picture reads" );
	report.expect ( image_files_pixel ( made, 0, 0, 255, 0, 0, 255 ) && image_files_pixel ( made, 1, 0, 0, 255, 0, 255 ) && image_files_pixel ( made, 0, 1, 0, 0, 255, 255 ) && image_files_pixel ( made, 1, 1, 9, 8, 7, 255 ), "the first rows in the file are the bottom by default" );
	tga_head ( file, TGA_TRUE_COLOR, 0, 0, 0, 2, 2, 24, TGA_TOP_TO_BOTTOM );
	image::put_bytes ( file, top_left, 12 );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), other ) == image::status::OK && other.same ( made ), "a top-left origin gives the same picture" );
	tga_head ( file, TGA_TRUE_COLOR, 0, 0, 0, 2, 2, 24, TGA_TOP_TO_BOTTOM | TGA_RIGHT_TO_LEFT );
	image::put_bytes ( file, top_right, 12 );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), other ) == image::status::OK && other.same ( made ), "a top-right origin gives the same picture" );

	tga_head ( file, TGA_TRUE_COLOR, 0, 0, 0, 2, 1, 16, 1 );
	image::put_le16 ( file, 0xFC00 );
	image::put_le16 ( file, 0x03E0 );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.form == image::layout::RGBA8, "16 bits with one alpha bit" );
	report.expect ( image_files_pixel ( made, 0, 0, 255, 0, 0, 255 ) && image_files_pixel ( made, 1, 0, 0, 255, 0, 0 ), "five bits a channel and the top bit as alpha" );
	file [ 16 ] = 15;
	file [ 17 ] = 0;
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.form == image::layout::RGB8 && image_files_pixel ( made, 1, 0, 0, 255, 0, 255 ), "15 bits have no alpha" );

	const uint8_t four [ 4 ] = { 1, 2, 3, 4 };

	tga_head ( file, TGA_TRUE_COLOR, 0, 0, 0, 1, 1, 32, 8 );
	image::put_bytes ( file, four, 4 );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.form == image::layout::RGBA8 && image_files_pixel ( made, 0, 0, 3, 2, 1, 4 ), "32 bits with eight alpha bits" );

	const uint8_t grays [ 2 ] = { 7, 250 };
	const uint8_t gray_alpha [ 4 ] = { 7, 100, 250, 0 };

	tga_head ( file, TGA_GRAY, 0, 0, 0, 2, 1, 8, 0 );
	image::put_bytes ( file, grays, 2 );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.form == image::layout::GRAY8 && made.pixels [ 0 ] == 7 && made.pixels [ 1 ] == 250, "an eight-bit gray picture" );
	tga_head ( file, TGA_GRAY, 0, 0, 0, 2, 1, 16, 8 );
	image::put_bytes ( file, gray_alpha, 4 );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.form == image::layout::GRAY_ALPHA8 && stock::bytes_equal ( made.pixels, gray_alpha, 4 ), "gray with alpha" );

	tga_head ( file, TGA_GRAY, 0, 0, 0, 2, 1, 8, 0 );
	file [ 0 ] = 5;
	image::put_bytes ( file, "lathe", 5 );
	image::put_bytes ( file, grays, 2 );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.pixels [ 0 ] == 7, "the image id is skipped" );

}

void tests::tga_reads_color_maps_and_run_length ( check& report ) {

	stock::list < uint8_t > file;
	image::picture made;

	const uint8_t map [ 9 ] = { 3, 2, 1, 6, 5, 4, 9, 8, 7 };
	const uint8_t indices [ 3 ] = { 2, 4, 3 };

	tga_head ( file, TGA_MAPPED, 2, 3, 24, 3, 1, 8, 0 );
	image::put_bytes ( file, map, 9 );
	image::put_bytes ( file, indices, 3 );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.form == image::layout::RGB8, "a color-mapped picture reads" );
	report.expect ( image_files_pixel ( made, 0, 0, 1, 2, 3, 255 ) && image_files_pixel ( made, 1, 0, 7, 8, 9, 255 ) && image_files_pixel ( made, 2, 0, 4, 5, 6, 255 ), "indices count from the first map entry" );
	file [ file.count ( ) - 1 ] = 1;
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), made ) == image::status::BAD_DATA && made.empty ( ), "an index below the map is refused" );
	file [ file.count ( ) - 1 ] = 5;
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), made ) == image::status::BAD_DATA, "an index past the map is refused" );

	tga_head ( file, TGA_MAPPED, 0, 2, 32, 2, 1, 16, 8 );

	const uint8_t wide_map [ 8 ] = { 10, 20, 30, 40, 50, 60, 70, 80 };

	image::put_bytes ( file, wide_map, 8 );
	image::put_le16 ( file, 1 );
	image::put_le16 ( file, 0 );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.form == image::layout::RGBA8, "sixteen-bit indices into a map with alpha" );
	report.expect ( image_files_pixel ( made, 0, 0, 70, 60, 50, 80 ) && image_files_pixel ( made, 1, 0, 30, 20, 10, 40 ), "the map entries carry the alpha" );

	const uint8_t packets [ 11 ] = { 0x83, 0, 0, 255, 0x01, 0, 255, 0, 255, 0, 0 };

	tga_head ( file, TGA_TRUE_COLOR | TGA_PACKED, 0, 0, 0, 3, 2, 24, 0 );
	image::put_bytes ( file, packets, 11 );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), made ) == image::status::OK, "a run-length picture reads" );
	report.expect ( image_files_pixel ( made, 0, 1, 255, 0, 0, 255 ) && image_files_pixel ( made, 2, 1, 255, 0, 0, 255 ) && image_files_pixel ( made, 0, 0, 255, 0, 0, 255 ), "a run carries on into the next row" );
	report.expect ( image_files_pixel ( made, 1, 0, 0, 255, 0, 255 ) && image_files_pixel ( made, 2, 0, 0, 0, 255, 255 ), "a raw packet follows" );

	const uint8_t gray_run [ 2 ] = { 0x81, 77 };

	tga_head ( file, TGA_GRAY | TGA_PACKED, 0, 0, 0, 2, 1, 8, 0 );
	image::put_bytes ( file, gray_run, 2 );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.form == image::layout::GRAY8 && made.pixels [ 0 ] == 77 && made.pixels [ 1 ] == 77, "a run-length gray picture" );

	const uint8_t mapped_run [ 2 ] = { 0x81, 3 };

	tga_head ( file, TGA_MAPPED | TGA_PACKED, 2, 3, 24, 2, 1, 8, 0 );
	image::put_bytes ( file, map, 9 );
	image::put_bytes ( file, mapped_run, 2 );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), made ) == image::status::OK && image_files_pixel ( made, 1, 0, 4, 5, 6, 255 ), "a run-length color-mapped picture" );

	const uint8_t too_long [ 2 ] = { 0x82, 77 };

	tga_head ( file, TGA_GRAY | TGA_PACKED, 0, 0, 0, 2, 1, 8, 0 );
	image::put_bytes ( file, too_long, 2 );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), made ) == image::status::BAD_DATA && made.empty ( ), "a run past the last pixel is refused" );

}

void tests::tga_follows_the_extension_alpha_kind ( check& report ) {

	stock::list < uint8_t > file;
	image::picture made;
	const uint8_t clear [ 4 ] = { 1, 2, 3, 0 };
	const int32_t kinds [ 4 ] = { -1, TGA_ALPHA_USEFUL, TGA_ALPHA_NONE, TGA_ALPHA_PREMULTIPLIED };

	for ( int32_t k = 0; k < 4; k++ ) {

		tga_head ( file, TGA_TRUE_COLOR, 0, 0, 0, 1, 1, 32, 8 );
		image::put_bytes ( file, clear, 4 );

		if ( kinds [ k ] == TGA_ALPHA_NONE )
			file [ file.count ( ) - 1 ] = 77;

		uint32_t extension = 0;

		if ( kinds [ k ] >= 0 ) {

			extension = static_cast < uint32_t > ( file.count ( ) );
			image::put_le16 ( file, TGA_EXTENSION );
			image::put_zeros ( file, TGA_EXTENSION - 3 );
			image::put8 ( file, static_cast < uint32_t > ( kinds [ k ] ) );

		}

		image::put_le32 ( file, extension );
		image::put_le32 ( file, 0 );
		image::put_bytes ( file, image::tga_signature, 18 );

		image::status found = image::tga_read ( file.data ( ), file.count ( ), made );

		if ( k == 0 )
			report.expect ( found == image::status::OK && made.form == image::layout::RGB8, "without an extension, alpha that is zero everywhere is ignored" );
		else if ( k == 1 )
			report.expect ( found == image::status::OK && made.form == image::layout::RGBA8 && image_files_pixel ( made, 0, 0, 3, 2, 1, 0 ), "useful alpha is kept even when zero" );
		else if ( k == 2 )
			report.expect ( found == image::status::OK && made.form == image::layout::RGB8, "an extension saying no alpha drops it" );
		else
			report.expect ( found == image::status::OK && made.form == image::layout::RGBA8 && made.premultiplied, "premultiplied alpha is flagged" );

	}

}

void tests::tga_writes_and_reads_back ( check& report ) {

	stock::list < uint8_t > file;
	image::picture start;
	image::picture back;

	image_files_random ( start, 7, 5, image::layout::RGB8, 21 );
	report.expect ( image::tga_write ( start, file ) && file.count ( ) == 18 + 7 * 5 * 3 + 26, "a color picture is written as 24 bits with a footer" );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), back ) == image::status::OK && back.same ( start ), "and reads back the same" );
	report.expect ( image::tga_write ( start, file, true ) && image::tga_read ( file.data ( ), file.count ( ), back ) == image::status::OK && back.same ( start ), "run-length noise reads back the same" );

	image_files_random ( start, 9, 4, image::layout::RGBA8, 22 );
	start.pixels [ 3 ] = 0;

	for ( int32_t x = 0; x < 6; x++ )
		stock::bytes_copy ( start.row ( 2 ) + x * 4, start.row ( 1 ), 4 );

	report.expect ( image::tga_write ( start, file ) && image::tga_read ( file.data ( ), file.count ( ), back ) == image::status::OK && back.same ( start ), "a picture with alpha reads back the same" );
	report.expect ( image::tga_write ( start, file, true ) && image::tga_read ( file.data ( ), file.count ( ), back ) == image::status::OK && back.same ( start ), "and with runs too" );

	image::picture flat;

	flat.create ( 200, 2, image::layout::RGB8 );
	stock::bytes_fill ( flat.pixels, 90, flat.bytes ( ) );
	report.expect ( image::tga_write ( flat, file, true ), "a flat picture is written with runs" );
	report.same ( file.count ( ), 18 + 2 * 2 * 4 + 26, "each row is a run of 128 and a run of 72" );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), back ) == image::status::OK && back.same ( flat ), "and reads back" );
	flat.create ( 3, 2, image::layout::RGBA8 );
	report.expect ( image::tga_write ( flat, file, true ) && file.count ( ) == 18 + 2 * 5 + TGA_EXTENSION + 26, "runs stop at the end of each row" );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), back ) == image::status::OK && back.same ( flat ), "a clear picture keeps its alpha through the extension area" );

}

void tests::tga_refuses_damaged_files ( check& report ) {

	stock::list < uint8_t > file;
	image::picture start;
	image::picture made;

	image_files_random ( start, 6, 5, image::layout::RGBA8, 31 );

	for ( int32_t x = 0; x < 4; x++ )
		stock::bytes_copy ( start.row ( 3 ) + x * 4, start.row ( 0 ), 4 );

	image::tga_write ( start, file, true );
	report.expect ( image_files_survive_damage ( file, image::tga_read, 32 ), "cut and scrambled run-length files fail cleanly or read" );
	image::tga_write ( start, file );
	report.expect ( image_files_survive_damage ( file, image::tga_read, 33 ), "cut and scrambled plain files fail cleanly or read" );

	const uint8_t map [ 9 ] = { 3, 2, 1, 6, 5, 4, 9, 8, 7 };
	const uint8_t indices [ 3 ] = { 0x82, 2, 0 };

	tga_head ( file, TGA_MAPPED | TGA_PACKED, 2, 3, 24, 3, 1, 8, 0 );
	image::put_bytes ( file, map, 9 );
	image::put_bytes ( file, indices, 2 );
	report.expect ( image_files_survive_damage ( file, image::tga_read, 34 ), "cut and scrambled color-mapped files fail cleanly or read" );

	tga_head ( file, 0, 0, 0, 0, 1, 1, 24, 0 );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), made ) == image::status::NOT_THIS_FORMAT, "a file without an image is not a TGA picture" );
	tga_head ( file, 32, 0, 0, 0, 1, 1, 24, 0 );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), made ) == image::status::NOT_THIS_FORMAT, "Huffman-coded kinds are not read" );
	tga_head ( file, TGA_TRUE_COLOR, 0, 0, 0, 0, 1, 24, 0 );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), made ) == image::status::BAD_HEADER, "zero width is refused" );
	tga_head ( file, TGA_TRUE_COLOR, 0, 0, 0, 1, 1, 20, 0 );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), made ) == image::status::BAD_HEADER, "an odd depth is refused" );
	tga_head ( file, TGA_TRUE_COLOR, 0, 0, 0, 1, 1, 24, 0x40 );
	image::put_zeros ( file, 3 );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), made ) == image::status::UNSUPPORTED, "interleaved rows are not supported" );
	tga_head ( file, TGA_TRUE_COLOR, 0, 0, 0, 60000, 60000, 24, 0 );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), made ) == image::status::TOO_LARGE, "a huge picture is refused before anything is allocated" );
	tga_head ( file, TGA_TRUE_COLOR, 0, 0, 0, 4, 4, 24, 0 );
	image::put_zeros ( file, 47 );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), made ) == image::status::TRUNCATED && made.empty ( ), "a missing pixel is truncated" );
	tga_head ( file, TGA_MAPPED, 0, 300, 24, 1, 1, 8, 0 );
	report.expect ( image::tga_read ( file.data ( ), file.count ( ), made ) == image::status::TRUNCATED, "a missing color map is truncated" );

}

void tests::hdr_writes_and_reads_back ( check& report ) {

	const int32_t widths [ 2 ] = { 20, 5 };

	for ( int32_t w = 0; w < 2; w++ ) {

		image::picture made;
		image::picture read;
		stock::list < uint8_t > file;

		made.create ( widths [ w ], 3, image::layout::RGB32F );

		for ( int32_t y = 0; y < 3; y++ ) {

			for ( int32_t x = 0; x < widths [ w ]; x++ ) {

				float rgb [ 3 ] = { static_cast < float > ( x ) * 0.37f, y == 1 ? 1000.0f : 0.25f, x < 4 ? 0.0f : 0.001f * static_cast < float > ( x + y ) };

				stock::bytes_copy ( made.row ( y ) + x * 12, rgb, 12 );

			}

		}

		bool fine = image::hdr_write ( made, file ) && image::hdr_read ( file.data ( ), file.count ( ), read ) == image::status::OK && read.width == made.width && read.height == 3 && read.form == image::layout::RGB32F;

		for ( int32_t y = 0; fine && y < 3; y++ ) {

			for ( int32_t x = 0; fine && x < made.width; x++ ) {

				float wanted [ 3 ] = { };
				float got [ 3 ] = { };

				stock::bytes_copy ( wanted, made.row ( y ) + x * 12, 12 );
				stock::bytes_copy ( got, read.row ( y ) + x * 12, 12 );

				float largest = stock::max ( stock::max ( wanted [ 0 ], wanted [ 1 ] ), wanted [ 2 ] );

				for ( int32_t c = 0; c < 3; c++ )
					fine = fine && stock::abs ( got [ c ] - wanted [ c ] ) <= largest / 128.0f;

			}

		}

		report.expect ( fine, w == 0 ? "a float picture written as RGBE with per-channel runs reads back within the format's precision" : "and so does one too narrow for runs, written flat" );

	}

}

void tests::hdr_reads_old_runs_and_bottom_up ( check& report ) {

	stock::list < uint8_t > file;
	image::picture read;
	const char* head = "#?RADIANCE\nGAMMA=1\nFORMAT=32-bit_rle_rgbe\n\n+Y 2 +X 3\n";
	const uint8_t bottom [ 8 ] = { 128, 64, 32, 129, 1, 1, 1, 2 };
	const uint8_t top [ 12 ] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

	file.add ( reinterpret_cast < const uint8_t* > ( head ), stock::text ( head ).size ( ) );
	file.add ( bottom, 8 );
	file.add ( top, 12 );

	bool fine = image::hdr_read ( file.data ( ), file.count ( ), read ) == image::status::OK && !read.srgb && read.width == 3 && read.height == 2;
	float corner [ 3 ] = { };
	float above [ 3 ] = { 1.0f, 1.0f, 1.0f };

	if ( fine ) {

		stock::bytes_copy ( corner, read.row ( 1 ) + 24, 12 );
		stock::bytes_copy ( above, read.row ( 0 ), 12 );

	}

	report.expect ( fine && stock::abs ( corner [ 0 ] - 128.5f / 128.0f ) < 0.0001f && stock::abs ( corner [ 1 ] - 64.5f / 128.0f ) < 0.0001f, "an old-style run repeats the pixel before it, and +Y puts the first line at the bottom" );
	report.expect ( fine && above [ 0 ] == 0.0f && above [ 2 ] == 0.0f, "a zero exponent is black" );

}

void tests::hdr_refuses_damaged_files ( check& report ) {

	image::picture read;
	stock::list < uint8_t > file;
	const char* wrong = "P6\n1 1\n255\n";
	const char* xyz = "#?RADIANCE\nFORMAT=32-bit_rle_xyze\n\n-Y 1 +X 1\n";
	const char* short_pixels = "#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y 2 +X 2\n";
	const char* no_size = "#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y +X 2\n";
	const char* runs = "#?RADIANCE\n\n-Y 1 +X 8\n";
	const uint8_t overlong [ 6 ] = { 2, 2, 0, 8, 200, 7 };

	report.expect ( image::hdr_read ( reinterpret_cast < const uint8_t* > ( wrong ), stock::text ( wrong ).size ( ), read ) == image::status::NOT_THIS_FORMAT, "a file without the Radiance signature is another format" );
	report.expect ( image::hdr_read ( reinterpret_cast < const uint8_t* > ( xyz ), stock::text ( xyz ).size ( ), read ) == image::status::UNSUPPORTED, "XYZE pictures are not read" );
	report.expect ( image::hdr_read ( reinterpret_cast < const uint8_t* > ( short_pixels ), stock::text ( short_pixels ).size ( ), read ) == image::status::TRUNCATED && read.empty ( ), "missing pixels are truncated" );
	report.expect ( image::hdr_read ( reinterpret_cast < const uint8_t* > ( no_size ), stock::text ( no_size ).size ( ), read ) == image::status::BAD_HEADER, "a size line without a number is a bad header" );
	file.add ( reinterpret_cast < const uint8_t* > ( runs ), stock::text ( runs ).size ( ) );
	file.add ( overlong, 6 );
	report.expect ( image::hdr_read ( file.data ( ), file.count ( ), read ) == image::status::BAD_DATA, "a run longer than the line is bad data" );

}

void tests::image_files_tests ( suite& into ) {

	into.add ( "bmp_reads_palette_depths", bmp_reads_palette_depths );
	into.add ( "bmp_reads_true_color_and_bit_fields", bmp_reads_true_color_and_bit_fields );
	into.add ( "bmp_reads_run_length_pixels", bmp_reads_run_length_pixels );
	into.add ( "bmp_writes_and_reads_back", bmp_writes_and_reads_back );
	into.add ( "bmp_refuses_damaged_files", bmp_refuses_damaged_files );
	into.add ( "tga_reads_true_color_gray_and_both_origins", tga_reads_true_color_gray_and_both_origins );
	into.add ( "tga_reads_color_maps_and_run_length", tga_reads_color_maps_and_run_length );
	into.add ( "tga_follows_the_extension_alpha_kind", tga_follows_the_extension_alpha_kind );
	into.add ( "tga_writes_and_reads_back", tga_writes_and_reads_back );
	into.add ( "tga_refuses_damaged_files", tga_refuses_damaged_files );
	into.add ( "hdr_writes_and_reads_back", hdr_writes_and_reads_back );
	into.add ( "hdr_reads_old_runs_and_bottom_up", hdr_reads_old_runs_and_bottom_up );
	into.add ( "hdr_refuses_damaged_files", hdr_refuses_damaged_files );

}