#include "tests/pict_words_tests/pict_words_tests.h"
#include "tests/image_files_tests/image_files_tests.h"
#include "tests/older_pictures_tests/older_pictures_tests.h"
#include "fonts/builtin/strokes/strokes.h"
#include "image/output/output.h"
#include "image/pict/pict.h"
#include "image/pict_words/pict_words.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

void tests::pict_put_words ( stock::list < uint8_t >& into, int32_t down, int32_t across, const char* words ) {

	int32_t count = stock::length ( words );

	image::put_be16 ( into, 0x28 );
	image::put_be16 ( into, static_cast < uint32_t > ( down + 10 ) );
	image::put_be16 ( into, static_cast < uint32_t > ( across + 20 ) );
	image::put8 ( into, static_cast < uint32_t > ( count ) );
	image::put_bytes ( into, words, count );

	if ( count % 2 == 0 )
		image::put8 ( into, 0 );

}

void tests::pict_put_type ( stock::list < uint8_t >& into, int32_t font, int32_t face, int32_t size ) {

	image::put_be16 ( into, 0x03 );
	image::put_be16 ( into, static_cast < uint32_t > ( font ) );
	image::put_be16 ( into, 0x04 );
	image::put8 ( into, static_cast < uint32_t > ( face ) );
	image::put8 ( into, 0 );
	image::put_be16 ( into, 0x0D );
	image::put_be16 ( into, static_cast < uint32_t > ( size ) );

}

double tests::pict_ink_sum ( const image::picture& made, int32_t left, int32_t top, int32_t right, int32_t bottom ) {

	double sum = 0.0;

	for ( int32_t y = stock::max ( top, 0 ); y < stock::min ( bottom, made.height ); y++ )
		for ( int32_t x = stock::max ( left, 0 ); x < stock::min ( right, made.width ); x++ )
			sum += ( 255 - made.row ( y ) [ x * 4 + 1 ] ) / 255.0;

	return sum;

}

bool tests::pict_words_shown ( const stock::list < uint8_t >& body, image::picture& made ) {

	stock::list < uint8_t > file;

	pict_put_head ( file, 120, 60 );
	file.add ( body.data ( ), body.count ( ) );
	image::put_be16 ( file, 0xFF );

	return image::pict_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.width == 120 && made.height == 60;

}

void tests::strokes_draw_every_letter ( check& report ) {

	fonts::flat lines;
	stock::list < uint32_t > codes;
	int32_t missing = 0;
	int32_t outside = 0;
	float wide = 0.0f;

	for ( uint32_t code = 33; code < 127; code++ )
		codes.push ( code );

	for ( const fonts::stroke_letter& one : fonts::stroke_more )
		codes.push ( one.code );

	for ( const fonts::stroke_mixed& one : fonts::stroke_mixes )
		codes.push ( one.code );

	for ( uint32_t code : codes ) {

		bool drawn = fonts::strokes_letter ( code, lines, wide ) && !lines.points.empty ( ) && !lines.ends.empty ( ) && lines.ends.back ( ) == lines.points.count ( ) && wide > 0.1f && wide <= 1.0f;

		missing += drawn ? 0 : 1;

		for ( const fonts::point& one : lines.points )
			if ( one.x < -0.01f || one.x > wide + 0.01f || one.y < -0.3f || one.y > 1.0f ) {

				outside = static_cast < int32_t > ( code );

				break;

			}

	}

	report.expect ( missing == 0, "every letter has lines and a width" );
	report.expect ( outside == 0, stock::writer ( ).add ( "that stay in its room, unlike " ).number ( outside ).take ( ).get ( ) );
	report.expect ( fonts::strokes_letter ( ' ', lines, wide ) && lines.points.empty ( ) && wide > 0.2f, "a space has only a width" );
	report.expect ( !fonts::strokes_letter ( 0x4E00, lines, wide ), "and what it does not have is said" );
	fonts::strokes_letter ( 'o', lines, wide );

	float least = 1.0f;
	float most = 0.0f;

	for ( const fonts::point& one : lines.points ) {

		least = stock::min ( least, one.y );
		most = stock::max ( most, one.y );

	}

	report.expect ( least > 0.0f && least < 0.05f && most > 0.44f && most < 0.48f, "an o stands on the line" );

}

void tests::pict_words_stand_where_they_should ( check& report ) {

	stock::list < uint8_t > body;
	image::picture made;

	pict_put_type ( body, 3, 0, 20 );
	pict_put_words ( body, 30, 10, "HIH" );
	report.expect ( pict_words_shown ( body, made ) && pict_ink_sum ( made, 10, 15, 50, 31 ) > 80.0 && pict_ink_sum ( made, 0, 0, 120, 14 ) == 0.0 && pict_ink_sum ( made, 0, 32, 120, 60 ) == 0.0 && pict_ink_sum ( made, 0, 0, 10, 60 ) == 0.0, "words stand on their line, from their place on" );
	image::put_be16 ( body, 0x29 );
	image::put8 ( body, 60 );
	image::put8 ( body, 1 );
	image::put_bytes ( body, "H", 1 );
	image::put8 ( body, 0 );
	image::put_be16 ( body, 0x2B );
	image::put8 ( body, 10 );
	image::put8 ( body, 25 );
	image::put8 ( body, 1 );
	image::put_bytes ( body, "H", 1 );
	image::put_be16 ( body, 0x2A );
	image::put8 ( body, 3 );
	image::put8 ( body, 0 );
	report.expect ( pict_words_shown ( body, made ) && pict_ink_sum ( made, 70, 15, 90, 31 ) > 25.0 && pict_ink_sum ( made, 80, 40, 100, 56 ) > 25.0 && pict_ink_sum ( made, 0, 34, 79, 60 ) == 0.0, "the next words are placed from the last" );
	body.clear ( );
	image::put_be16 ( body, 0x10 );
	image::put_be16 ( body, 2 );
	image::put_be16 ( body, 3 );
	image::put_be16 ( body, 1 );
	image::put_be16 ( body, 1 );
	pict_put_type ( body, 3, 0, 20 );
	pict_put_words ( body, 50, 10, "H" );
	report.expect ( pict_words_shown ( body, made ) && pict_ink_sum ( made, 0, 21, 120, 26 ) > 10.0 && pict_ink_sum ( made, 45, 0, 56, 60 ) > 25.0, "a ratio makes them wider and higher" );
	body.clear ( );
	pict_put_type ( body, 4, 0, 20 );
	pict_put_words ( body, 30, 10, "iiiiii" );
	pict_put_type ( body, 3, 0, 20 );
	pict_put_words ( body, 55, 10, "iiiiii" );
	report.expect ( pict_words_shown ( body, made ) && pict_ink_sum ( made, 60, 10, 90, 31 ) > 10.0 && pict_ink_sum ( made, 45, 36, 120, 56 ) == 0.0, "Monaco keeps every letter as wide as the next" );

}

void tests::pict_words_take_every_style ( check& report ) {

	const int32_t faces [ 7 ] = { 0, PICT_FACE_BOLD, PICT_FACE_LEANING, PICT_FACE_LINED, PICT_FACE_OUTLINED, PICT_FACE_SHADED, PICT_FACE_NARROW };
	double sums [ 7 ] = { };
	double under [ 7 ] = { };
	double right [ 7 ] = { };

	for ( int32_t i = 0; i < 7; i++ ) {

		stock::list < uint8_t > body;
		image::picture made;

		pict_put_type ( body, 3, faces [ i ], 30 );
		pict_put_words ( body, 40, 10, "HT" );
		report.expect ( pict_words_shown ( body, made ), "a style opens" );
		sums [ i ] = pict_ink_sum ( made, 0, 0, 120, 60 );
		under [ i ] = pict_ink_sum ( made, 0, 43, 120, 47 );

		for ( int32_t x = 0; x < 120; x++ )
			right [ i ] = pict_ink_sum ( made, x, 0, x + 1, 60 ) > 0.0 ? x : right [ i ];

	}

	report.expect ( sums [ 1 ] > sums [ 0 ] * 1.5, "bold is thicker" );
	report.expect ( right [ 2 ] > right [ 0 ] + 2.0 && stock::abs ( sums [ 2 ] - sums [ 0 ] ) < sums [ 0 ] * 0.1, "italic leans" );
	report.expect ( under [ 0 ] == 0.0 && under [ 3 ] > 60.0, "a line runs under" );
	report.expect ( sums [ 4 ] > 0.0 && stock::abs ( sums [ 4 ] - sums [ 0 ] ) > 5.0 && sums [ 5 ] > sums [ 4 ], "outlined is hollow, and shaded has a shadow" );
	report.expect ( right [ 6 ] < right [ 0 ] - 3.0, "condensed is narrower" );

}

void tests::pict_words_mix_with_what_is_there ( check& report ) {

	stock::list < uint8_t > body;
	image::picture made;

	pict_put_shape ( body, 0x31, 0, 0, 60, 60 );
	image::put_be16 ( body, 0x05 );
	image::put_be16 ( body, 3 );
	pict_put_type ( body, 3, 1, 40 );
	pict_put_words ( body, 50, 40, "HH" );
	report.expect ( pict_words_shown ( body, made ) && pict_ink_sum ( made, 40, 15, 60, 50 ) < 20.0 * 35.0 - 30.0 && pict_ink_sum ( made, 60, 0, 120, 60 ) == 0.0, "cleared letters show the paper" );
	image::put_be16 ( body, 0x05 );
	image::put_be16 ( body, 0 );
	image::put_be16 ( body, 0x1B );
	image::put_be16 ( body, 0xFFFF );
	image::put_be16 ( body, 0 );
	image::put_be16 ( body, 0 );
	pict_put_words ( body, 50, 5, "I" );
	report.expect ( pict_words_shown ( body, made ) && image_files_pixel ( made, 6, 30, 255, 0, 0, 255 ), "copied letters bring their paper with them" );
	body.clear ( );
	image::put_be16 ( body, 0x01 );
	image::put_be16 ( body, 10 );
	pict_put_box ( body, 10, 20, 70, 40 );
	pict_put_type ( body, 3, 1, 40 );
	pict_put_words ( body, 50, 5, "HHH" );
	report.expect ( pict_words_shown ( body, made ) && pict_ink_sum ( made, 0, 0, 20, 60 ) > 50.0 && pict_ink_sum ( made, 20, 0, 120, 60 ) == 0.0, "and none of them leave the clip" );

}

void tests::pict_words_survive_damage ( check& report ) {

	stock::list < uint8_t > file;

	pict_put_head ( file, 40, 30 );
	image::put_be16 ( file, 0x2C );
	image::put_be16 ( file, 9 );
	image::put_be16 ( file, 300 );
	image::put8 ( file, 6 );
	image::put_bytes ( file, "Monaco", 6 );
	image::put8 ( file, 0 );
	image::put_be16 ( file, 0x2D );
	image::put_be16 ( file, 8 );
	image::put_be32 ( file, 0x8000 );
	image::put_be32 ( file, 0 );
	image::put_be16 ( file, 0x06 );
	image::put_be32 ( file, 0x18000 );
	image::put_be16 ( file, 0x16 );
	image::put_be16 ( file, 0x100 );
	pict_put_type ( file, 300, 28, 14 );
	pict_put_words ( file, 20, 2, "a \x8A\xDE\xFF" );
	image::put_be16 ( file, 0xFF );
	report.expect ( image_files_survive_damage ( file, image::pict_read, 87 ), "a drawing with words can be damaged" );

}

void tests::pict_words_tests ( suite& into ) {

	into.add ( "strokes_draw_every_letter", strokes_draw_every_letter );
	into.add ( "pict_words_stand_where_they_should", pict_words_stand_where_they_should );
	into.add ( "pict_words_take_every_style", pict_words_take_every_style );
	into.add ( "pict_words_mix_with_what_is_there", pict_words_mix_with_what_is_there );
	into.add ( "pict_words_survive_damage", pict_words_survive_damage );

}