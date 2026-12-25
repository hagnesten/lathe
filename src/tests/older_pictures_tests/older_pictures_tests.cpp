#include "tests/older_pictures_tests/older_pictures_tests.h"
#include "tests/image_files_tests/image_files_tests.h"
#include "image/decoding/decoding.h"
#include "image/iff/iff.h"
#include "image/output/output.h"
#include "image/pcx/pcx.h"
#include "image/pict/pict.h"
#include "image/png/png.h"
#include "stock/essentials/endian/endian.h"

void tests::pcx_put ( stock::list < uint8_t >& into, int32_t bits, int32_t planes, int32_t width, int32_t height, int32_t line ) {

	into.clear ( );
	image::put8 ( into, 10 );
	image::put8 ( into, 5 );
	image::put8 ( into, 1 );
	image::put8 ( into, static_cast < uint32_t > ( bits ) );
	image::put_le16 ( into, 2 );
	image::put_le16 ( into, 3 );
	image::put_le16 ( into, static_cast < uint32_t > ( width + 1 ) );
	image::put_le16 ( into, static_cast < uint32_t > ( height + 2 ) );
	image::put_le32 ( into, 0 );

	for ( int32_t i = 0; i < 48; i++ )
		image::put8 ( into, static_cast < uint32_t > ( i * 5 ) );

	image::put8 ( into, 0 );
	image::put8 ( into, static_cast < uint32_t > ( planes ) );
	image::put_le16 ( into, static_cast < uint32_t > ( line ) );
	image::put_zeros ( into, 60 );

}

void tests::pcx_reads_every_depth ( check& report ) {

	stock::list < uint8_t > file;
	image::picture made;

	const uint8_t plain [ 2 ] = { 0xA0, 0x00 };

	pcx_put ( file, 1, 1, 3, 1, 2 );
	image::put_bytes ( file, plain, 2 );
	report.expect ( image::pcx_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.width == 3 && image_files_pixel ( made, 0, 0, 255, 255, 255, 255 ) && image_files_pixel ( made, 1, 0, 0, 0, 0, 255 ), "black and white" );

	const uint8_t planes [ 8 ] = { 0x80, 0, 0x40, 0, 0x80, 0, 0x80, 0 };

	pcx_put ( file, 1, 4, 2, 1, 2 );
	image::put_bytes ( file, planes, 8 );
	report.expect ( image::pcx_read ( file.data ( ), file.count ( ), made ) == image::status::OK && image_files_pixel ( made, 0, 0, 195, 200, 205, 255 ) && image_files_pixel ( made, 1, 0, 30, 35, 40, 255 ), "sixteen colors in four planes" );

	const uint8_t named [ 4 ] = { 0xC3, 2, 0xC1, 0xC8 };

	pcx_put ( file, 8, 1, 4, 1, 4 );
	image::put_bytes ( file, named, 4 );
	image::put8 ( file, PCX_COLORS_MARK );

	for ( int32_t i = 0; i < 768; i++ )
		image::put8 ( file, static_cast < uint32_t > ( i / 3 ) );

	report.expect ( image::pcx_read ( file.data ( ), file.count ( ), made ) == image::status::OK && image_files_pixel ( made, 2, 0, 2, 2, 2, 255 ) && image_files_pixel ( made, 3, 0, 200, 200, 200, 255 ), "256 colors in runs" );

	const uint8_t real [ 9 ] = { 10, 11, 0, 20, 21, 0, 30, 31, 0 };

	pcx_put ( file, 8, 3, 2, 1, 3 );
	image::put_bytes ( file, real, 9 );
	report.expect ( image::pcx_read ( file.data ( ), file.count ( ), made ) == image::status::OK && image_files_pixel ( made, 0, 0, 10, 20, 30, 255 ) && image_files_pixel ( made, 1, 0, 11, 21, 31, 255 ), "true color" );

	stock::text why;

	report.expect ( image::decoding_plain ( file.data ( ), file.count ( ), made, why ) && made.width == 2, "every place that reads pictures reads it" );

}

void tests::iff_put_chunk ( stock::list < uint8_t >& into, const char* name, const stock::list < uint8_t >& data ) {

	image::put_bytes ( into, name, 4 );
	image::put_be32 ( into, static_cast < uint32_t > ( data.count ( ) ) );
	into.add ( data.data ( ), data.count ( ) );
	image::put_zeros ( into, data.count ( ) & 1 );

}

void tests::iff_put ( stock::list < uint8_t >& into, const char* kind, int32_t width, int32_t height, int32_t planes, int32_t mask, int32_t packing, uint32_t mode, const stock::list < uint8_t >& colors, const stock::list < uint8_t >& body ) {

	stock::list < uint8_t > head;
	stock::list < uint8_t > shown;

	image::put_be16 ( head, static_cast < uint32_t > ( width ) );
	image::put_be16 ( head, static_cast < uint32_t > ( height ) );
	image::put_be32 ( head, 0 );
	image::put8 ( head, static_cast < uint32_t > ( planes ) );
	image::put8 ( head, static_cast < uint32_t > ( mask ) );
	image::put8 ( head, static_cast < uint32_t > ( packing ) );
	image::put8 ( head, 0 );
	image::put_be16 ( head, 1 );
	image::put_be16 ( head, 0x0101 );
	image::put_be32 ( head, 0 );
	image::put_be32 ( shown, mode );
	into.clear ( );
	image::put_bytes ( into, "FORM", 4 );
	image::put_be32 ( into, 0 );
	image::put_bytes ( into, kind, 4 );
	iff_put_chunk ( into, "BMHD", head );
	iff_put_chunk ( into, "CAMG", shown );
	iff_put_chunk ( into, "CMAP", colors );
	iff_put_chunk ( into, "BODY", body );
	stock::write_be32 ( into.data ( ) + 4, static_cast < uint32_t > ( into.count ( ) - 8 ) );

}

void tests::iff_reads_planes_and_modes ( check& report ) {

	stock::list < uint8_t > file;
	stock::list < uint8_t > colors;
	stock::list < uint8_t > body;
	image::picture made;

	for ( int32_t i = 0; i < 96; i++ )
		image::put8 ( colors, static_cast < uint32_t > ( i * 2 ) );

	const uint8_t two [ 6 ] = { 0xFF, 0xA0, 1, 0x60, 0, 0x80 };

	image::put_bytes ( body, two, 5 );
	iff_put ( file, "ILBM", 3, 1, 2, 2, 1, 0, colors, body );
	report.expect ( image::iff_read ( file.data ( ), file.count ( ), made ) == image::status::OK && image_files_pixel ( made, 0, 0, 6, 8, 10, 0 ) && image_files_pixel ( made, 1, 0, 12, 14, 16, 255 ) && image_files_pixel ( made, 2, 0, 18, 20, 22, 255 ), "two packed planes and a clear color" );

	const uint8_t masked [ 4 ] = { 0xC0, 0, 0x40, 0 };

	body.clear ( );
	image::put_bytes ( body, masked, 4 );
	iff_put ( file, "ILBM", 2, 1, 1, 1, 0, 0, colors, body );
	report.expect ( image::iff_read ( file.data ( ), file.count ( ), made ) == image::status::OK && image_files_pixel ( made, 0, 0, 6, 8, 10, 0 ) && image_files_pixel ( made, 1, 0, 6, 8, 10, 255 ), "a plane that masks" );

	const uint8_t six [ 12 ] = { 0xA0, 0, 0xE0, 0, 0, 0, 0, 0, 0x40, 0, 0x60, 0 };

	body.clear ( );
	image::put_bytes ( body, six, 12 );
	iff_put ( file, "ILBM", 3, 1, 6, 0, 0, IFF_HALVES, colors, body );
	report.expect ( image::iff_read ( file.data ( ), file.count ( ), made ) == image::status::OK && image_files_pixel ( made, 0, 0, 18, 20, 22, 255 ) && image_files_pixel ( made, 2, 0, 9, 10, 11, 255 ), "half-bright colors" );
	iff_put ( file, "ILBM", 3, 1, 6, 0, 0, IFF_HOLDS, colors, body );
	report.expect ( image::iff_read ( file.data ( ), file.count ( ), made ) == image::status::OK && image_files_pixel ( made, 0, 0, 18, 20, 22, 255 ) && image_files_pixel ( made, 1, 0, 18, 34, 22, 255 ) && image_files_pixel ( made, 2, 0, 51, 34, 22, 255 ), "colors held from the pixel before, with one part changed" );

	body.clear ( );

	for ( int32_t p = 0; p < 32; p++ )
		image::put_be16 ( body, p == 0 || p == 9 || p == 18 || p == 31 ? 0x8000 : 0 );

	iff_put ( file, "ILBM", 1, 1, 32, 0, 0, 0, stock::list < uint8_t > ( ), body );
	report.expect ( image::iff_read ( file.data ( ), file.count ( ), made ) == image::status::OK && image_files_pixel ( made, 0, 0, 1, 2, 4, 128 ), "true color with alpha" );

	const uint8_t bytes [ 4 ] = { 2, 1, 0, 0 };

	body.clear ( );
	image::put_bytes ( body, bytes, 4 );
	iff_put ( file, "PBM ", 3, 1, 8, 0, 0, 0, colors, body );
	report.expect ( image::iff_read ( file.data ( ), file.count ( ), made ) == image::status::OK && image_files_pixel ( made, 0, 0, 12, 14, 16, 255 ) && image_files_pixel ( made, 1, 0, 6, 8, 10, 255 ), "a byte for each pixel" );

}

void tests::pict_put_box ( stock::list < uint8_t >& into, int32_t top, int32_t left, int32_t bottom, int32_t right ) {

	image::put_be16 ( into, static_cast < uint32_t > ( top ) );
	image::put_be16 ( into, static_cast < uint32_t > ( left ) );
	image::put_be16 ( into, static_cast < uint32_t > ( bottom ) );
	image::put_be16 ( into, static_cast < uint32_t > ( right ) );

}

void tests::pict_put_head ( stock::list < uint8_t >& into, int32_t width, int32_t height ) {

	into.clear ( );
	image::put_zeros ( into, PICT_LEAD + 2 );
	pict_put_box ( into, 10, 20, 10 + height, 20 + width );
	image::put_be32 ( into, 0x001102FF );
	image::put_be16 ( into, 0x0C00 );
	image::put_zeros ( into, 24 );
	image::put_be16 ( into, 1 );
	image::put_be16 ( into, 10 );
	pict_put_box ( into, 10, 20, 10 + height, 20 + width );
	image::put_be16 ( into, 0xA1 );
	image::put_be16 ( into, 7 );
	image::put_be16 ( into, 3 );
	image::put_be32 ( into, 0x41424300 );
	image::put_be16 ( into, 0x28 );
	image::put_be32 ( into, 0 );
	image::put8 ( into, 2 );
	image::put_be16 ( into, 0x4142 );
	image::put8 ( into, 0 );

}

void tests::pict_put_pixels ( stock::list < uint8_t >& into, int32_t code, int32_t line, int32_t width, int32_t height, int32_t packing, int32_t bits, int32_t parts ) {

	image::put_be16 ( into, static_cast < uint32_t > ( code ) );

	if ( code >= 0x9A )
		image::put_be32 ( into, 255 );

	image::put_be16 ( into, static_cast < uint32_t > ( line | 0x8000 ) );
	pict_put_box ( into, 0, 0, height, width );
	image::put_be16 ( into, 0 );
	image::put_be16 ( into, static_cast < uint32_t > ( packing ) );
	image::put_zeros ( into, 14 );
	image::put_be16 ( into, static_cast < uint32_t > ( bits ) );
	image::put_be16 ( into, static_cast < uint32_t > ( parts ) );
	image::put_zeros ( into, 14 );

}

void tests::pict_put_places ( stock::list < uint8_t >& into, int32_t width, int32_t height, int32_t top, int32_t left, int32_t bottom, int32_t right ) {

	pict_put_box ( into, 0, 0, height, width );
	pict_put_box ( into, top, left, bottom, right );
	image::put_be16 ( into, 0 );

}

void tests::pict_put_two_bands ( stock::list < uint8_t >& into ) {

	const uint8_t band [ 10 ] = { 9, 0xFE, 255, 0xFE, 10, 0xFE, 20, 0xFE, 30, 0x80 };

	pict_put_head ( into, 3, 2 );

	for ( int32_t i = 0; i < 2; i++ ) {

		pict_put_pixels ( into, 0x9A, 12, 3, 1, 4, 32, 4 );
		pict_put_places ( into, 3, 1, 10 + i, 20, 11 + i, 23 );
		image::put_bytes ( into, band, 10 );
		into [ into.count ( ) - 6 ] = static_cast < uint8_t > ( 10 + i );

	}

	image::put_be16 ( into, 0xFF );

}

void tests::pict_reads_the_pictures_inside ( check& report ) {

	stock::list < uint8_t > file;
	image::picture made;
	stock::text why;

	pict_put_two_bands ( file );
	report.expect ( image::pict_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.width == 3 && made.height == 2 && image_files_pixel ( made, 2, 0, 10, 20, 30, 255 ) && image_files_pixel ( made, 0, 1, 11, 20, 30, 255 ), "true color in two bands" );
	report.expect ( image::decoding_plain ( file.data ( ), file.count ( ), made, why ) && made.height == 2, "every place that reads pictures reads it" );

	const uint8_t shorts [ 12 ] = { 0xFD, 0x7C, 0x00, 1, 0x03, 0xE0, 0x00, 0x1F };

	pict_put_head ( file, 3, 1 );
	pict_put_pixels ( file, 0x9A, 12, 6, 1, 3, 16, 3 );
	pict_put_places ( file, 6, 1, 10, 20, 11, 23 );
	image::put8 ( file, 8 );
	image::put_bytes ( file, shorts, 8 );
	image::put8 ( file, 0 );
	image::put_be16 ( file, 0xFF );
	report.expect ( image::pict_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.width == 6 && image_files_pixel ( made, 3, 0, 255, 0, 0, 255 ) && image_files_pixel ( made, 4, 0, 0, 255, 0, 255 ) && image_files_pixel ( made, 5, 0, 0, 0, 255, 255 ), "sixteen bits, at the size of the picture and not of the page" );

	pict_put_head ( file, 4, 1 );
	pict_put_pixels ( file, 0x98, 2, 4, 1, 0, 4, 1 );
	image::put_be32 ( file, 0 );
	image::put_be16 ( file, 0 );
	image::put_be16 ( file, 1 );

	const uint16_t colors [ 8 ] = { 3, 0x0A00, 0x1400, 0x1E00, 5, 0xFFFF, 0, 0 };

	for ( uint16_t one : colors )
		image::put_be16 ( file, one );

	pict_put_places ( file, 4, 1, 10, 20, 11, 24 );
	image::put_be16 ( file, 0x3553 );
	image::put_be16 ( file, 0xFF );
	report.expect ( image::pict_read ( file.data ( ), file.count ( ), made ) == image::status::OK && image_files_pixel ( made, 0, 0, 10, 20, 30, 255 ) && image_files_pixel ( made, 1, 0, 255, 0, 0, 255 ) && image_files_pixel ( made, 3, 0, 10, 20, 30, 255 ), "four bits that name a color" );

	file.clear ( );
	image::put_zeros ( file, PICT_LEAD + 2 );
	pict_put_box ( file, 0, 0, 1, 8 );
	image::put_be16 ( file, 0x1101 );
	image::put8 ( file, 0x90 );
	image::put_be16 ( file, 2 );
	pict_put_box ( file, 0, 0, 1, 8 );
	pict_put_places ( file, 8, 1, 0, 0, 1, 8 );
	image::put_be16 ( file, 0x4000 );
	image::put8 ( file, 0xFF );
	report.expect ( image::pict_read ( file.data ( ), file.count ( ), made ) == image::status::OK && image_files_pixel ( made, 0, 0, 255, 255, 255, 255 ) && image_files_pixel ( made, 1, 0, 0, 0, 0, 255 ), "the first version, black on white" );

	pict_put_head ( file, 4, 4 );
	file.cut ( file.count ( ) - 10 );
	image::put_be16 ( file, 0xFF );
	report.expect ( image::pict_read ( file.data ( ), file.count ( ), made ) == image::status::UNSUPPORTED && made.empty ( ), "a drawing with nothing in it is refused" );

}

void tests::pict_put_shape ( stock::list < uint8_t >& into, int32_t code, int32_t top, int32_t left, int32_t bottom, int32_t right ) {

	image::put_be16 ( into, static_cast < uint32_t > ( code ) );
	pict_put_box ( into, top + 10, left + 20, bottom + 10, right + 20 );

}

bool tests::pict_shows ( const image::picture& made, int32_t from, const char* rows ) {

	bool same = true;

	for ( int32_t i = 0; rows [ i ] != 0; i++ )
		same = same && made.row ( from + i / 8 ) [ i % 8 * 4 + 1 ] == ( rows [ i ] == '#' ? 0 : rows [ i ] == '+' ? 128 : 255 );

	return same;

}

void tests::pict_put_drawing ( stock::list < uint8_t >& into ) {

	const int32_t corners [ 8 ] = { 34, 20, 34, 28, 42, 20, 34, 20 };
	const uint32_t region [ 15 ] = { 48, 21, 27, PICT_REGION_END, 50, 23, 25, PICT_REGION_END, 52, 21, 23, 25, 27, PICT_REGION_END, PICT_REGION_END };

	pict_put_head ( into, 8, 48 );
	pict_put_shape ( into, 0x30, 0, 0, 8, 8 );
	image::put_be16 ( into, 0x1A );
	image::put_be16 ( into, 0x8080 );
	image::put_be16 ( into, 0x8080 );
	image::put_be16 ( into, 0x8080 );
	pict_put_shape ( into, 0x31, 2, 2, 4, 6 );
	image::put_be16 ( into, 0x3B );
	image::put_be16 ( into, 0x3A );
	image::put_be16 ( into, 0x0E );
	image::put_be32 ( into, 33 );
	image::put_be16 ( into, 0x20 );
	image::put_be16 ( into, 12 );
	image::put_be16 ( into, 21 );
	image::put_be16 ( into, 16 );
	image::put_be16 ( into, 25 );
	pict_put_shape ( into, 0x51, 8, 0, 16, 8 );
	pict_put_shape ( into, 0x61, 16, 0, 24, 8 );
	image::put_be16 ( into, 0 );
	image::put_be16 ( into, 90 );
	image::put_be16 ( into, 0x71 );
	image::put_be16 ( into, 26 );
	pict_put_box ( into, 34, 20, 42, 28 );

	for ( int32_t one : corners )
		image::put_be16 ( into, static_cast < uint32_t > ( one ) );

	image::put_be16 ( into, 0x09 );
	image::put_be32 ( into, 0xAA55AA55 );
	image::put_be32 ( into, 0xAA55AA55 );
	pict_put_shape ( into, 0x31, 32, 0, 34, 8 );
	image::put_be16 ( into, 0x09 );
	image::put_be32 ( into, 0xFFFFFFFF );
	image::put_be32 ( into, 0xFFFFFFFF );
	image::put_be16 ( into, 0x81 );
	image::put_be16 ( into, 40 );
	pict_put_box ( into, 48, 21, 52, 27 );

	for ( uint32_t one : region )
		image::put_be16 ( into, one );
	image::put_be16 ( into, 0x01 );
	image::put_be16 ( into, 10 );
	pict_put_box ( into, 54, 20, 56, 24 );
	pict_put_shape ( into, 0x31, 42, 0, 48, 8 );
	image::put_be16 ( into, 0xFF );

}

void tests::pict_draws_shapes ( check& report ) {

	stock::list < uint8_t > file;
	image::picture made;

	pict_put_drawing ( file );

	if ( !report.expect ( image::pict_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.width == 8 && made.height == 48, "a drawing without a picture opens at one pixel a point" ) )
		return;

	report.expect ( pict_shows ( made, 0, "#########......###.....##.#....##..#...##...#..##....#.#########" ), "a frame, a box turned over and wiped, and a line" );
	report.expect ( pict_shows ( made, 8, "..####...######.################################.######...####.." ), "an oval" );
	report.expect ( pict_shows ( made, 16, "....##......###.....####....####................................" ), "a quarter of a pie" );
	report.expect ( pict_shows ( made, 24, "#######.######..#####...####....###.....##......#..............." ), "a polygon" );
	report.expect ( pict_shows ( made, 32, "#.#.#.#..#.#.#.#" ), "a pattern" );
	report.expect ( pict_shows ( made, 38, ".######..######..##..##..##..##." ), "a region with a gap" );
	report.expect ( pict_shows ( made, 42, "................####....####...................." ), "and nothing outside the clip" );

}

void tests::quick_put_head ( stock::list < uint8_t >& into, const char* name, int32_t width, int32_t height, int32_t depth, const stock::list < uint32_t >& colors ) {

	bool own = !colors.empty ( );

	image::put_be32 ( into, static_cast < uint32_t > ( PICT_CODED_LINE + ( own ? 8 + colors.count ( ) * 8 : 0 ) ) );
	image::put_bytes ( into, name, 4 );
	image::put_zeros ( into, 24 );
	image::put_be16 ( into, static_cast < uint32_t > ( width ) );
	image::put_be16 ( into, static_cast < uint32_t > ( height ) );
	image::put_zeros ( into, 46 );
	image::put_be16 ( into, static_cast < uint32_t > ( depth ) );
	image::put_be16 ( into, own ? 0 : 0xFFFF );

	if ( !own )
		return;

	image::put_zeros ( into, 6 );
	image::put_be16 ( into, static_cast < uint32_t > ( colors.count ( ) - 1 ) );

	for ( int32_t i = 0; i < colors.count ( ); i++ ) {

		image::put_be16 ( into, static_cast < uint32_t > ( i ) );

		for ( int32_t k = 0; k < 3; k++ )
			image::put_be16 ( into, ( colors [ i ] >> ( 16 - k * 8 ) & 255 ) * 257 );

	}

}

void tests::pict_put_coded ( stock::list < uint8_t >& into, int32_t width, int32_t height, uint32_t scale, const stock::list < uint8_t >& head, const stock::list < uint8_t >& coded ) {

	image::put_be16 ( into, PICT_CODED );
	image::put_be32 ( into, static_cast < uint32_t > ( PICT_CODED_HEAD + head.count ( ) + coded.count ( ) ) );
	image::put_be16 ( into, 0 );
	image::put_be32 ( into, scale );
	image::put_zeros ( into, 12 );
	image::put_be32 ( into, scale );
	image::put_zeros ( into, 4 );
	image::put_be32 ( into, 20 << 16 );
	image::put_be32 ( into, 10 << 16 );
	image::put_be32 ( into, 0x40000000 );
	image::put_zeros ( into, 14 );
	pict_put_box ( into, 0, 0, height, width );
	image::put_zeros ( into, 8 );
	into.add ( head.data ( ), head.count ( ) );
	into.add ( coded.data ( ), coded.count ( ) );

	if ( ( into.count ( ) - PICT_LEAD ) % 2 != 0 )
		image::put8 ( into, 0 );

}

void tests::pict_reads_coded_pictures ( check& report ) {

	stock::list < uint8_t > file;
	stock::list < uint8_t > coded;
	stock::list < uint8_t > head;
	image::picture source;
	image::picture made;

	source.create ( 6, 4, image::layout::RGB8 );

	for ( int32_t i = 0; i < 72; i++ )
		source.pixels [ i ] = static_cast < uint8_t > ( i * 3 );

	image::png_write ( source, coded );
	quick_put_head ( head, "png ", 6, 4, 24, stock::list < uint32_t > ( ) );
	pict_put_head ( file, 3, 2 );
	pict_put_coded ( file, 6, 4, 0x8000, head, coded );
	image::put_be16 ( file, 0xFF );

	bool same = image::pict_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.width == 6 && made.height == 4;

	for ( int32_t i = 0; same && i < 24; i++ )
		same = image_files_pixel ( made, i % 6, i / 6, i * 9, i * 9 + 3, i * 9 + 6, 255 );

	report.expect ( same, "a PNG packed by QuickTime, at its own size" );
	report.expect ( image_files_survive_damage ( file, image::pict_read, 84 ), "and it can be damaged" );

}

void tests::older_pictures_survive_damage ( check& report ) {

	stock::list < uint8_t > file;
	stock::list < uint8_t > colors;
	stock::list < uint8_t > body;
	uint32_t state = 9;

	pcx_put ( file, 8, 3, 20, 9, 20 );

	for ( int32_t i = 0; i < 540; i++ )
		image::put8 ( file, image_files_noise ( state ) & 127 );

	report.expect ( image_files_survive_damage ( file, image::pcx_read, 81 ), "a PCX file cut anywhere or scrambled never harms" );

	for ( int32_t i = 0; i < 288; i++ )
		image::put8 ( body, image_files_noise ( state ) );

	image::put_zeros ( colors, 96 );
	iff_put ( file, "ILBM", 20, 12, 6, 0, 0, IFF_HOLDS, colors, body );
	report.expect ( image_files_survive_damage ( file, image::iff_read, 82 ), "nor does an IFF file" );
	pict_put_two_bands ( file );
	report.expect ( image_files_survive_damage ( file, image::pict_read, 83 ), "nor does a PICT file" );
	pict_put_drawing ( file );
	report.expect ( image_files_survive_damage ( file, image::pict_read, 85 ), "nor does a drawing" );

}

void tests::older_pictures_tests ( suite& into ) {

	into.add ( "pcx_reads_every_depth", pcx_reads_every_depth );
	into.add ( "iff_reads_planes_and_modes", iff_reads_planes_and_modes );
	into.add ( "pict_reads_the_pictures_inside", pict_reads_the_pictures_inside );
	into.add ( "pict_draws_shapes", pict_draws_shapes );
	into.add ( "pict_reads_coded_pictures", pict_reads_coded_pictures );
	into.add ( "older_pictures_survive_damage", older_pictures_survive_damage );

}