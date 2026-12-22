#include "tests/webp_tests/webp_tests.h"
#include "tests/image_files_tests/image_files_tests.h"
#include "image/decoding/decoding.h"
#include "image/output/output.h"
#include "image/webp/reading/reading.h"
#include "image/webp/softening/softening.h"
#include "image/webp/transforms/transforms.h"
#include "stock/strings/writer/writer.h"

bool tests::webp_shows ( const image::picture& read, const uint32_t* colors ) {

	for ( int32_t i = 0; i < read.width * read.height; i++ )
		if ( !image_files_pixel ( read, i % read.width, i / read.width, static_cast < uint8_t > ( colors [ i ] >> 16 ), static_cast < uint8_t > ( colors [ i ] >> 8 ), static_cast < uint8_t > ( colors [ i ] ), static_cast < uint8_t > ( colors [ i ] >> 24 ) ) )
			return false;

	return !read.empty ( );

}

image::status tests::webp_sheet ( const uint8_t* bytes, int64_t size, image::picture& into ) {

	stock::text why;

	into.reset ( );

	return image::decoding_read ( bytes, size, nullptr, into, why ) ? image::status::OK : image::status::BAD_DATA;

}

void tests::webp_square_put ( webp_coins& into, bool skipped, image::webp_mode mode ) {

	bool second = mode == image::webp_mode::ACROSS || mode == image::webp_mode::SLOPE;

	into.put ( skipped, 128 );
	into.put ( true, 145 );
	into.put ( second, 156 );
	into.put ( mode == image::webp_mode::DOWN || mode == image::webp_mode::SLOPE, second ? 128 : 163 );
	into.put ( false, 142 );

}

void tests::webp_step_put ( webp_coins& into ) {

	const uint8_t* first = image::webp_token_odds [ 1 ] [ 0 ] [ 0 ];

	into.put ( true, first [ 0 ] );
	into.put ( true, first [ 1 ] );
	into.put ( false, first [ 2 ] );
	into.put ( false, 128 );
	into.put ( false, image::webp_token_odds [ 1 ] [ 1 ] [ 1 ] [ 0 ] );

	for ( int32_t i = 0; i < 16; i++ )
		into.put ( false, image::webp_token_odds [ 0 ] [ 1 ] [ 0 ] [ 0 ] );

	for ( int32_t i = 0; i < 8; i++ )
		into.put ( false, image::webp_token_odds [ 2 ] [ 0 ] [ 0 ] [ 0 ] );

}

void tests::webp_reads_pixels_and_copies ( check& report ) {

	const uint32_t plain [ 6 ] = { 0xFF102030, 0x80FF0001, 0x00000000, 0xFFFFFFFF, 0x7F010203, 0xFE800180 };
	const uint32_t copied [ 8 ] = { 0xFF010702, 0xFF010902, 0xFF010902, 0xFF010902, 0xFF010902, 0xFF010702, 0xFF010902, 0xFF010702 };
	const int32_t remembered = 280 + static_cast < int32_t > ( 0xFF010702u * 0x1E35A7BDu >> 31 );
	const int32_t symbols [ 4 ] = { 7, 9, 258, remembered };
	stock::list < uint8_t > chunks;
	stock::list < uint8_t > file;
	image::picture read;
	stock::text why;
	webp_bits bits;

	webp_plain ( 3, 2, plain, chunks );
	webp_file ( chunks, file );
	report.expect ( image::decoding_read ( file.data ( ), file.count ( ), nullptr, read, why ) && read.width == 3 && read.height == 2 && webp_shows ( read, plain ), "six pixels with their alpha come back" );

	webp_lossless_head ( bits, 4, 2 );
	bits.put ( 0, 1 );
	bits.put ( 1, 1 );
	bits.put ( 1, 4 );
	bits.put ( 0, 1 );
	bits.four_symbols ( 282, symbols );
	bits.one_symbol ( 1 );
	bits.one_symbol ( 2 );
	bits.one_symbol ( 255 );
	bits.one_symbol ( 1 );

	const int32_t order [ 6 ] = { 0, 1, 2, 3, 1, 3 };

	for ( int32_t one : order )
		bits.put ( stock::huffman_reverse ( static_cast < uint16_t > ( one ), 2 ), 2 );

	chunks.clear ( );
	webp_chunk_put ( chunks, "VP8L", bits.bytes );
	webp_file ( chunks, file );
	report.expect ( image::webp_read ( file.data ( ), file.count ( ), read ) == image::status::OK && webp_shows ( read, copied ), "two pixels, three copies of the one before, and the first again out of the color cache" );

}

void tests::webp_undoes_what_a_writer_did ( check& report ) {

	image::webp_transform transform;
	stock::list < uint32_t > pixels;
	const uint32_t above [ 3 ] = { 0xFF646464, 0xFF0A1428, 0xFF1E3C50 };
	const uint32_t left = 0xFF6E5A64;

	transform.kind = image::webp_transform_kind::GREEN;
	pixels.push ( 0xFF050AFAu );
	image::webp_transform_undo ( transform, 1, pixels );
	report.expect ( pixels [ 0 ] == 0xFF0F0A04u, "green of 10 goes back onto red and blue, past 255 around to 4" );

	transform.kind = image::webp_transform_kind::COLOR;
	transform.bits = 2;
	transform.width = 1;
	transform.values.push ( 0xFF10F020u );
	pixels [ 0 ] = 0xFF054064u;
	image::webp_transform_undo ( transform, 1, pixels );
	report.expect ( pixels [ 0 ] == 0xFF454066u, "red gets one times green 64, blue half of it off and half of red 69 on" );

	report.expect ( image::webp_guess ( 1, left, above + 1 ) == left && image::webp_guess ( 2, left, above + 1 ) == above [ 1 ] && image::webp_guess ( 3, left, above + 1 ) == above [ 2 ] && image::webp_guess ( 4, left, above + 1 ) == above [ 0 ], "a guess is a neighbor" );
	report.expect ( image::webp_guess ( 5, left, above + 1 ) == 0xFF282F41u && image::webp_guess ( 7, left, above + 1 ) == 0xFF3C3746u && image::webp_guess ( 10, left, above + 1 ) == 0xFF3E4350u, "or neighbors averaged, each average cut down to a whole number" );
	report.expect ( image::webp_guess ( 11, left, above + 1 ) == above [ 1 ], "or the one nearer to left and above less corner" );
	report.expect ( image::webp_guess ( 12, left, above + 1 ) == 0xFF140A28u, "or left and above less corner itself" );
	report.expect ( image::webp_guess ( 13, left, above + 1 ) == 0xFF282137u, "or half of the way past their average" );

}

void tests::webp_reads_a_palette ( check& report ) {

	webp_bits bits;
	stock::list < uint8_t > chunks;
	stock::list < uint8_t > file;
	image::picture read;
	const uint32_t red = 0xFFFF0000;
	const uint32_t blue = 0xFF0000FF;
	const uint32_t wanted [ 20 ] = { red, blue, red, blue, blue, red, red, red, blue, red, blue, blue, blue, blue, blue, blue, blue, blue, red, red };

	webp_lossless_head ( bits, 10, 2 );
	bits.put ( 1, 1 );
	bits.put ( 3, 2 );
	bits.put ( 1, 8 );
	bits.put ( 0, 1 );
	bits.every_channel ( );
	bits.pixel ( red );
	bits.pixel ( 0x000100FF );
	bits.put ( 0, 3 );
	bits.every_channel ( );
	bits.pixel ( 0x1A << 8 );
	bits.pixel ( 0x01 << 8 );
	bits.pixel ( 0xFF << 8 );
	bits.pixel ( 0x00 << 8 );
	webp_chunk_put ( chunks, "VP8L", bits.bytes );
	webp_file ( chunks, file );
	report.expect ( image::webp_read ( file.data ( ), file.count ( ), read ) == image::status::OK && read.width == 10 && webp_shows ( read, wanted ), "two colors are kept as one bit a pixel, eight to a stored pixel, the second as its distance from the first" );

}

void tests::webp_guesses_blocks ( check& report ) {

	const uint8_t right [ 4 ] = { 50, 60, 70, 80 };
	const int32_t wanted [ 26 ] [ 4 ] = {

		{ 0, 0, 0, 75 }, { 0, 3, 3, 75 }, { 1, 0, 0, 20 }, { 1, 3, 3, 80 }, { 2, 1, 0, 35 }, { 2, 2, 3, 40 }, { 3, 0, 2, 110 }, { 3, 3, 1, 138 },
		{ 4, 0, 0, 20 }, { 4, 3, 3, 78 }, { 5, 3, 0, 130 }, { 5, 0, 3, 30 }, { 6, 3, 0, 120 }, { 6, 0, 0, 55 }, { 6, 0, 3, 35 }, { 7, 0, 0, 15 },
		{ 7, 2, 3, 60 }, { 7, 3, 3, 70 }, { 8, 3, 0, 135 }, { 8, 0, 3, 20 }, { 8, 0, 0, 105 }, { 9, 0, 0, 115 }, { 9, 3, 3, 140 }, { 9, 2, 1, 138 },
		{ 5, 0, 0, 80 }, { 8, 1, 3, 80 }

	};

	for ( const int32_t* one : wanted ) {

		uint8_t field [ 25 ] = { 100, 10, 20, 30, 40, 110, 0, 0, 0, 0, 120, 0, 0, 0, 0, 130, 0, 0, 0, 0, 140, 0, 0, 0, 0 };

		image::webp_guess_block ( field + 6, 5, right, static_cast < image::webp_block_mode > ( one [ 0 ] ) );
		report.expect ( field [ 6 + one [ 1 ] * 5 + one [ 2 ] ] == one [ 3 ], stock::writer ( ).add ( "mode " ).number ( one [ 0 ] ).add ( " row " ).number ( one [ 1 ] ).add ( " column " ).number ( one [ 2 ] ).add ( " is " ).number ( one [ 3 ] ).add ( ", read " ).number ( field [ 6 + one [ 1 ] * 5 + one [ 2 ] ] ).get ( ) );

	}

}

void tests::webp_reads_lossy_squares ( check& report ) {

	webp_coins head;
	webp_coins tokens;
	stock::list < uint8_t > chunks;
	stock::list < uint8_t > file;
	image::picture read;

	webp_lossy_head ( head, 0, 127 );
	webp_square_put ( head, true, image::webp_mode::DOWN );
	webp_square_put ( head, false, image::webp_mode::FLAT );
	webp_square_put ( head, true, image::webp_mode::ACROSS );
	webp_step_put ( tokens );
	webp_lossy_body ( 40, 9, head, tokens, chunks );
	webp_file ( chunks, file );
	report.expect ( image::webp_read ( file.data ( ), file.count ( ), read ) == image::status::OK && read.width == 40 && read.height == 9, "a picture of 40 by 9 is three squares" );
	report.expect ( image_files_pixel ( read, 0, 0, 129, 129, 129, 255 ) && image_files_pixel ( read, 15, 8, 129, 129, 129, 255 ), "above the first row everything is 127, shown as 129" );
	report.expect ( image_files_pixel ( read, 16, 0, 135, 135, 135, 255 ) && image_files_pixel ( read, 31, 8, 135, 135, 135, 255 ), "one step of 314 on the mean of a square's means lifts it by 5, to 132, shown as 135" );
	report.expect ( image_files_pixel ( read, 32, 4, 135, 135, 135, 255 ) && image_files_pixel ( read, 39, 8, 135, 135, 135, 255 ), "and the next square carries its edge across" );

}

void tests::webp_softens_edges ( check& report ) {

	image::webp_plane plane;
	image::webp_limits limits;
	const uint8_t wanted [ 10 ] = { 128, 129, 129, 130, 131, 132, 132, 133, 133, 133 };
	bool fine = true;

	limits.outer = 64;
	limits.inner = 60;
	limits.beside = 20;
	limits.busy = 1;
	plane.create ( 32, 16 );

	for ( int32_t i = 0; i < 512; i++ )
		*plane.place ( i % 32, i / 32 ) = i % 32 < 16 ? 128 : 133;

	image::webp_soften_edges ( plane, 1, 0, 16, limits, false, false );

	for ( int32_t i = 0; i < 160; i++ )
		fine = fine && *plane.place ( 12 + i % 10, i / 10 ) == wanted [ i % 10 ];

	report.expect ( fine, "a step of 5 between squares is spread over three pixels on each side" );

	for ( int32_t i = 0; i < 512; i++ )
		*plane.place ( i % 32, i / 32 ) = i % 32 < 16 ? 128 : 200;

	image::webp_soften_edges ( plane, 1, 0, 16, limits, false, false );
	report.expect ( *plane.place ( 15, 7 ) == 128 && *plane.place ( 16, 7 ) == 200, "a step past the limit is part of the picture and stays" );

}

void tests::webp_reads_a_clear_layer ( check& report ) {

	webp_coins head;
	webp_coins tokens;
	stock::list < uint8_t > chunks;
	stock::list < uint8_t > file;
	stock::list < uint8_t > clear;
	image::picture read;
	const uint8_t stored [ 7 ] = { 3 << 2, 10, 5, 5, 20, 1, 1 };
	const uint8_t wanted [ 6 ] = { 10, 15, 20, 30, 36, 42 };
	bool fine = true;

	clear.add ( stored, 7 );
	webp_canvas ( 3, 2, 16, chunks );
	webp_chunk_put ( chunks, "ALPH", clear );
	webp_lossy_head ( head, 0, 0 );
	webp_square_put ( head, true, image::webp_mode::FLAT );
	webp_lossy_body ( 3, 2, head, tokens, chunks );
	webp_file ( chunks, file );
	fine = image::webp_read ( file.data ( ), file.count ( ), read ) == image::status::OK;

	for ( int32_t i = 0; fine && i < 6; i++ )
		fine = image_files_pixel ( read, i % 3, i / 3, 130, 130, 130, wanted [ i ] );

	report.expect ( fine, "alpha is stored beside a lossy picture, here as what is left after guessing from left, above and corner" );

}

void tests::webp_becomes_an_animated_sheet ( check& report ) {

	const uint32_t red [ 4 ] = { 0xFFFF0000, 0xFFFF0000, 0xFFFF0000, 0xFFFF0000 };
	const uint32_t half [ 1 ] = { 0x800000FF };
	const uint32_t none [ 1 ] = { 0x00000000 };
	const int32_t whole [ 4 ] = { 0, 0, 2, 2 };
	const int32_t corner [ 4 ] = { 0, 0, 1, 1 };
	stock::list < uint8_t > chunks;
	stock::list < uint8_t > file;
	image::aseprite_file read;
	stock::text why;

	webp_canvas ( 2, 2, 18, chunks );
	webp_moment ( whole, 40, 0, red, chunks );
	webp_moment ( corner, 80, 1, half, chunks );
	webp_moment ( corner, 120, 2, none, chunks );
	webp_file ( chunks, file );

	bool fine = image::decoding_frames ( file.data ( ), file.count ( ), read, why ) && read.frames.count ( ) == 3;

	report.expect ( fine, why.empty ( ) ? "three frames" : why.get ( ) );

	if ( !fine )
		return;

	const uint8_t* second = read.cels [ 1 ].data.data ( );
	const uint8_t* third = read.cels [ 2 ].data.data ( );

	report.expect ( read.frames [ 0 ].duration == 40 && read.frames [ 1 ].duration == 80 && read.frames [ 2 ].duration == 120, "each keeps its own time" );
	report.expect ( second [ 0 ] == 127 && second [ 2 ] == 128 && second [ 3 ] == 255 && second [ 4 ] == 255, "blue at half strength is laid over red in one corner" );
	report.expect ( third [ 0 ] == 0 && third [ 3 ] == 0 && third [ 4 ] == 255 && third [ 7 ] == 255, "the corner is cleared when its frame is over, and the rest stays" );

}

void tests::webp_survives_damage ( check& report ) {

	uint32_t colors [ 96 ];
	uint32_t seed = 21;
	const int32_t whole [ 4 ] = { 0, 0, 12, 8 };
	stock::list < uint8_t > chunks;
	stock::list < uint8_t > file;
	webp_coins head;
	webp_coins tokens;

	for ( uint32_t& color : colors )
		color = image_files_noise ( seed ) * 251u;

	webp_plain ( 12, 8, colors, chunks );
	webp_file ( chunks, file );
	report.expect ( image_files_survive_damage ( file, image::webp_read, 31 ), "a lossless file cut anywhere or scrambled 3000 times never harms" );

	chunks.clear ( );
	webp_lossy_head ( head, 30, 60 );

	for ( int32_t i = 0; i < 9; i++ )
		webp_square_put ( head, i % 3 == 0, static_cast < image::webp_mode > ( i % 4 ) );

	for ( int32_t i = 0; i < 400; i++ )
		tokens.number ( image_files_noise ( seed ) & 255, 8 );

	webp_lossy_body ( 48, 48, head, tokens, chunks );
	webp_file ( chunks, file );
	report.expect ( image_files_survive_damage ( file, image::webp_read, 32 ), "nor does a lossy one" );

	chunks.clear ( );
	webp_canvas ( 12, 8, 18, chunks );

	for ( int32_t i = 0; i < 3; i++ )
		webp_moment ( whole, 50, i, colors, chunks );

	webp_file ( chunks, file );
	report.expect ( image_files_survive_damage ( file, webp_sheet, 33 ), "nor an animated one" );

}

void tests::webp_tests ( suite& into ) {

	into.add ( "webp_reads_pixels_and_copies", webp_reads_pixels_and_copies );
	into.add ( "webp_undoes_what_a_writer_did", webp_undoes_what_a_writer_did );
	into.add ( "webp_reads_a_palette", webp_reads_a_palette );
	into.add ( "webp_guesses_blocks", webp_guesses_blocks );
	into.add ( "webp_reads_lossy_squares", webp_reads_lossy_squares );
	into.add ( "webp_softens_edges", webp_softens_edges );
	into.add ( "webp_reads_a_clear_layer", webp_reads_a_clear_layer );
	into.add ( "webp_becomes_an_animated_sheet", webp_becomes_an_animated_sheet );
	into.add ( "webp_survives_damage", webp_survives_damage );

}