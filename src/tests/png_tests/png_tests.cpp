#include "tests/png_tests/png_tests.h"
#include "image/png/png.h"
#include "stock/codecs/deflate/deflate.h"

void tests::png_build ( const png_plan& plan, const uint16_t* samples, stock::list < uint8_t >& out ) {

	const int32_t channels_of [ 7 ] = { 1, 0, 3, 1, 2, 0, 4 };
	const int32_t passes [ 7 ] [ 4 ] = { { 0, 0, 8, 8 }, { 4, 0, 8, 8 }, { 0, 4, 4, 8 }, { 2, 0, 4, 4 }, { 0, 2, 2, 4 }, { 1, 0, 2, 2 }, { 0, 1, 1, 2 } };
	const int32_t single [ 1 ] [ 4 ] = { { 0, 0, 1, 1 } };
	const int32_t ( *order ) [ 4 ] = plan.interlace ? passes : single;
	int32_t channels = channels_of [ plan.color ];
	stock::list < uint8_t > raw;

	for ( int32_t p = 0; p < ( plan.interlace ? 7 : 1 ); p++ ) {

		int32_t pass_width = ( plan.width - order [ p ] [ 0 ] + order [ p ] [ 2 ] - 1 ) / order [ p ] [ 2 ];
		int32_t pass_height = ( plan.height - order [ p ] [ 1 ] + order [ p ] [ 3 ] - 1 ) / order [ p ] [ 3 ];

		if ( pass_width <= 0 || pass_height <= 0 )
			continue;

		for ( int32_t j = 0; j < pass_height; j++ ) {

			stock::list < uint8_t > row;
			int32_t bit = 0;

			row.fill ( ( pass_width * channels * plan.depth + 7 ) / 8, 0 );
			raw.push ( 0 );

			for ( int32_t i = 0; i < pass_width; i++ ) {

				int32_t x = order [ p ] [ 0 ] + i * order [ p ] [ 2 ];
				int32_t y = order [ p ] [ 1 ] + j * order [ p ] [ 3 ];

				for ( int32_t c = 0; c < channels; c++ ) {

					uint16_t value = samples [ ( y * plan.width + x ) * channels + c ];

					if ( plan.depth == 16 ) {

						row [ bit / 8 ] = static_cast < uint8_t > ( value >> 8 );
						row [ bit / 8 + 1 ] = static_cast < uint8_t > ( value );

					} else {

						row [ bit / 8 ] = static_cast < uint8_t > ( row [ bit / 8 ] | value << ( 8 - plan.depth - bit % 8 ) );

					}

					bit += plan.depth;

				}

			}

			raw.add ( row.data ( ), row.count ( ) );

		}

	}

	stock::list < uint8_t > packed;
	stock::list < uint8_t > head;
	const uint8_t signature [ 8 ] = { 137, 80, 78, 71, 13, 10, 26, 10 };

	stock::deflate_zlib ( raw.data ( ), raw.count ( ), packed );
	image::png_store32 ( head, static_cast < uint32_t > ( plan.width ) );
	image::png_store32 ( head, static_cast < uint32_t > ( plan.height ) );
	head.push ( static_cast < uint8_t > ( plan.depth ) );
	head.push ( static_cast < uint8_t > ( plan.color ) );
	head.push ( 0 );
	head.push ( 0 );
	head.push ( static_cast < uint8_t > ( plan.interlace ) );
	out.clear ( );
	out.add ( signature, 8 );
	image::png_chunk ( out, "IHDR", head.data ( ), head.count ( ) );

	if ( !plan.palette.empty ( ) )
		image::png_chunk ( out, "PLTE", plan.palette.data ( ), plan.palette.count ( ) );

	if ( !plan.transparency.empty ( ) )
		image::png_chunk ( out, "tRNS", plan.transparency.data ( ), plan.transparency.count ( ) );

	image::png_chunk ( out, "IDAT", packed.data ( ), packed.count ( ) );
	image::png_chunk ( out, "IEND", nullptr, 0 );

}

void tests::png_round_trips_every_layout ( check& report ) {

	const image::layout forms [ 8 ] = { image::layout::GRAY8, image::layout::GRAY_ALPHA8, image::layout::RGB8, image::layout::RGBA8, image::layout::GRAY16, image::layout::GRAY_ALPHA16, image::layout::RGB16, image::layout::RGBA16 };
	bool every = true;

	for ( image::layout form : forms ) {

		image::picture made;
		image::picture back;
		stock::list < uint8_t > bytes;

		made.create ( 37, 23, form );
		made.srgb = form != image::layout::RGB16;

		for ( int64_t i = 0; i < made.bytes ( ); i++ )
			made.pixels [ i ] = static_cast < uint8_t > ( ( i * 7 + ( i / made.row_bytes ( ) ) * 13 ) ^ ( i >> 5 ) );

		bool fine = image::png_write ( made, bytes ) && image::png_read ( bytes.data ( ), bytes.count ( ), back ) == image::status::OK;

		every = every && fine && back.form == made.form && back.same ( made ) && back.srgb == made.srgb;

	}

	report.expect ( every, "every 8 and 16-bit layout writes and reads back exactly, with its sRGB flag" );

	image::picture floats;
	stock::list < uint8_t > bytes;

	floats.create ( 2, 2, image::layout::RGBA32F );
	report.expect ( !image::png_write ( floats, bytes ), "float pictures are refused" );

}

void tests::png_reads_small_depths_palettes_and_keys ( check& report ) {

	png_plan plan;
	stock::list < uint8_t > bytes;
	image::picture back;
	const uint16_t bits [ 6 ] = { 1, 0, 1, 0, 0, 1 };

	plan.width = 3;
	plan.height = 2;
	plan.depth = 1;
	png_build ( plan, bits, bytes );
	report.expect ( image::png_read ( bytes.data ( ), bytes.count ( ), back ) == image::status::OK && back.form == image::layout::GRAY8, "a one-bit gray file reads as 8-bit gray" );
	report.expect ( back.pixels [ 0 ] == 255 && back.pixels [ 1 ] == 0 && back.pixels [ 5 ] == 255, "with its bits spread to 0 and 255" );

	const uint16_t indexes [ 4 ] = { 0, 1, 2, 3 };
	const uint8_t colors [ 12 ] = { 255, 0, 0, 0, 255, 0, 0, 0, 255, 9, 9, 9 };
	const uint8_t alphas [ 2 ] = { 255, 128 };

	plan = png_plan ( );
	plan.width = 4;
	plan.height = 1;
	plan.depth = 2;
	plan.color = 3;
	plan.palette.add ( colors, 12 );
	plan.transparency.add ( alphas, 2 );
	png_build ( plan, indexes, bytes );
	report.expect ( image::png_read ( bytes.data ( ), bytes.count ( ), back ) == image::status::OK && back.form == image::layout::RGBA8, "a two-bit palette file with transparency reads as RGBA" );
	report.expect ( back.pixels [ 0 ] == 255 && back.pixels [ 3 ] == 255 && back.pixels [ 5 ] == 255 && back.pixels [ 7 ] == 128 && back.pixels [ 15 ] == 255 && back.pixels [ 12 ] == 9, "each index takes its palette color and alpha" );

	const uint16_t rgb [ 6 ] = { 10, 20, 30, 40, 50, 60 };
	const uint8_t key [ 6 ] = { 0, 40, 0, 50, 0, 60 };

	plan = png_plan ( );
	plan.width = 2;
	plan.height = 1;
	plan.color = 2;
	plan.transparency.add ( key, 6 );
	png_build ( plan, rgb, bytes );
	report.expect ( image::png_read ( bytes.data ( ), bytes.count ( ), back ) == image::status::OK && back.form == image::layout::RGBA8 && back.pixels [ 3 ] == 255 && back.pixels [ 4 ] == 40 && back.pixels [ 7 ] == 0, "an RGB color key turns matching pixels clear" );

}

void tests::png_reads_interlaced_files ( check& report ) {

	png_plan plan;
	stock::list < uint8_t > plain_bytes;
	stock::list < uint8_t > laced_bytes;
	stock::list < uint16_t > samples;
	image::picture plain;
	image::picture laced;

	plan.width = 13;
	plan.height = 11;
	plan.color = 6;
	plan.depth = 16;

	for ( int32_t i = 0; i < 13 * 11 * 4; i++ )
		samples.push ( static_cast < uint16_t > ( i * 2654435761u >> 16 ) );

	png_build ( plan, samples.data ( ), plain_bytes );
	plan.interlace = 1;
	png_build ( plan, samples.data ( ), laced_bytes );
	report.expect ( image::png_read ( plain_bytes.data ( ), plain_bytes.count ( ), plain ) == image::status::OK && image::png_read ( laced_bytes.data ( ), laced_bytes.count ( ), laced ) == image::status::OK, "the same pixels read from a plain and an interlaced file" );
	report.expect ( laced.same ( plain ) && laced.form == image::layout::RGBA16, "the seven interlace passes put every pixel back in place" );

	bool exact = true;

	for ( int32_t i = 0; i < 13 * 11 * 4; i++ )
		exact = exact && image::load16 ( plain.pixels + i * 2 ) == samples [ i ];

	report.expect ( exact, "16-bit samples come back exactly" );

}

void tests::png_refuses_damaged_files ( check& report ) {

	image::picture made;
	image::picture back;
	stock::list < uint8_t > bytes;

	made.create ( 9, 9, image::layout::RGB8 );

	for ( int64_t i = 0; i < made.bytes ( ); i++ )
		made.pixels [ i ] = static_cast < uint8_t > ( i );

	image::png_write ( made, bytes );

	stock::list < uint8_t > broken = bytes;

	broken [ 20 ] ^= 1;
	report.same ( static_cast < int64_t > ( image::png_read ( broken.data ( ), broken.count ( ), back ) ), static_cast < int64_t > ( image::status::BAD_CHECKSUM ), "a changed byte fails its chunk's checksum" );

	bool never_crashes = true;

	for ( int32_t cut = 0; cut < bytes.count ( ); cut++ ) {

		image::status got = image::png_read ( bytes.data ( ), cut, back );

		never_crashes = never_crashes && got != image::status::OK;

	}

	report.expect ( never_crashes, "a file cut off at any length is refused" );
	report.same ( static_cast < int64_t > ( image::png_read ( bytes.data ( ) + 1, bytes.count ( ) - 1, back ) ), static_cast < int64_t > ( image::status::NOT_THIS_FORMAT ), "bytes without the signature are not a PNG" );

}

void tests::png_tests ( suite& into ) {

	into.add ( "png_round_trips_every_layout", png_round_trips_every_layout );
	into.add ( "png_reads_small_depths_palettes_and_keys", png_reads_small_depths_palettes_and_keys );
	into.add ( "png_reads_interlaced_files", png_reads_interlaced_files );
	into.add ( "png_refuses_damaged_files", png_refuses_damaged_files );

}