#include "tests/inks_tests/inks_tests.h"
#include "tests/jpeg_tools/jpeg_tools.h"
#include "tests/tiff_tests/tiff_tests.h"
#include "image/jpeg/jpeg.h"
#include "image/output/output.h"
#include "image/tiff/tiff.h"
#include "image/transfer/transfer.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

void tests::inks_number ( stock::list < uint8_t >& out, double value, int32_t bytes ) {

	double most = bytes == 1 ? 255.0 : 65535.0;
	uint32_t whole = static_cast < uint32_t > ( stock::clamp ( value, 0.0, 1.0 ) * most + 0.5 );

	if ( bytes == 1 )
		image::put8 ( out, whole );
	else
		image::put_be16 ( out, whole );

}

void tests::inks_corner ( int32_t which, inks_shape shape, double* out ) {

	double cyan = which >> 3 & 1;
	double magenta = which >> 2 & 1;
	double yellow = which >> 1 & 1;
	double paper = 1 - ( which & 1 );
	double bright = 100.0 * paper * ( 1.0 - ( cyan + magenta + yellow ) / 3.0 );
	double across = 60.0 * magenta * paper;
	double along = 40.0 * yellow * paper;

	if ( shape == inks_shape::LIGHT ) {

		out [ 0 ] = 0.9642 * bright / 100.0 * 32768.0 / 65535.0;
		out [ 1 ] = bright / 100.0 * 32768.0 / 65535.0;
		out [ 2 ] = 0.8249 * bright / 100.0 * 32768.0 / 65535.0;

		return;

	}

	bool old = shape == inks_shape::WIDE;

	out [ 0 ] = old ? bright * 652.8 / 65535.0 : bright / 100.0;
	out [ 1 ] = old ? ( across + 128.0 ) * 256.0 / 65535.0 : ( across + 128.0 ) / 255.0;
	out [ 2 ] = old ? ( along + 128.0 ) * 256.0 / 65535.0 : ( along + 128.0 ) / 255.0;

}

void tests::inks_table ( inks_shape shape, stock::list < uint8_t >& out ) {

	bool wide = shape == inks_shape::WIDE;
	bool stages = shape == inks_shape::STAGES || shape == inks_shape::LIGHT;
	int32_t bytes = shape == inks_shape::NARROW ? 1 : 2;
	int32_t steps = shape == inks_shape::NARROW ? 256 : 2;

	image::put_bytes ( out, stages ? "mAB " : wide ? "mft2" : "mft1", 4 );
	image::put_zeros ( out, 4 );
	image::put8 ( out, 4 );
	image::put8 ( out, 3 );

	if ( stages ) {

		image::put_zeros ( out, 14 );
		image::put_be32 ( out, 32 );
		image::put_be32 ( out, 0 );

		for ( int32_t i = 0; i < 16; i++ )
			image::put8 ( out, i < 4 ? 2 : 0 );

		image::put8 ( out, 2 );
		image::put_zeros ( out, 3 );

	} else {

		image::put8 ( out, 2 );
		image::put_zeros ( out, 37 );

		if ( wide ) {

			image::put_be16 ( out, 2 );
			image::put_be16 ( out, 2 );

		}

		for ( int32_t i = 0; i < 4 * steps; i++ )
			inks_number ( out, static_cast < double > ( i % steps ) / static_cast < double > ( steps - 1 ), bytes );

	}

	for ( int32_t which = 0; which < 16; which++ ) {

		double made [ 3 ] = { };

		inks_corner ( which, shape, made );

		for ( double one : made )
			inks_number ( out, one, bytes );

	}

	for ( int32_t i = 0; !stages && i < 3 * steps; i++ )
		inks_number ( out, static_cast < double > ( i % steps ) / static_cast < double > ( steps - 1 ), bytes );

}

void tests::inks_make ( inks_shape shape, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > table;

	inks_table ( shape, table );
	out.clear ( );
	image::put_be32 ( out, static_cast < uint32_t > ( 144 + table.count ( ) ) );
	image::put_zeros ( out, 8 );
	image::put_bytes ( out, "prtrCMYK", 8 );
	image::put_bytes ( out, shape == inks_shape::LIGHT ? "XYZ " : "Lab ", 4 );
	image::put_zeros ( out, 12 );
	image::put_bytes ( out, "acsp", 4 );
	image::put_zeros ( out, 88 );
	image::put_be32 ( out, 1 );
	image::put_bytes ( out, "A2B0", 4 );
	image::put_be32 ( out, 144 );
	image::put_be32 ( out, static_cast < uint32_t > ( table.count ( ) ) );
	out.add ( table.data ( ), table.count ( ) );

}

bool tests::inks_near ( const image::inks_profile& profile, float cyan, float magenta, float yellow, float black, int32_t red, int32_t green, int32_t blue ) {

	const float inks [ 4 ] = { cyan, magenta, yellow, black };
	const int32_t wanted [ 3 ] = { red, green, blue };
	float linear [ 3 ] = { };
	bool near = true;

	image::inks_linear ( profile, inks, linear );

	for ( int32_t i = 0; i < 3; i++ )
		near = near && stock::abs ( static_cast < int32_t > ( image::srgb8_from_linear ( linear [ i ] ) ) - wanted [ i ] ) <= 1;

	return near;

}

void tests::inks_follow_every_kind_of_table ( check& report ) {

	const char* names [ INKS_TESTS_SHAPES ] = { "an 8-bit table", "a 16-bit table", "a table with stages", "a table of light" };

	for ( int32_t i = 0; i < INKS_TESTS_SHAPES; i++ ) {

		stock::list < uint8_t > bytes;
		image::inks_profile profile;

		inks_make ( static_cast < inks_shape > ( i ), bytes );

		if ( !report.expect ( image::inks_open ( bytes.data ( ), bytes.count ( ), profile ), names [ i ] ) )
			continue;

		report.expect ( inks_near ( profile, 0.0f, 0.0f, 0.0f, 0.0f, 255, 255, 255 ) && inks_near ( profile, 0.0f, 0.0f, 0.0f, 1.0f, 0, 0, 0 ), stock::writer ( ).add ( names [ i ] ).add ( ": paper is white and black is black" ).get ( ) );

		if ( i == static_cast < int32_t > ( inks_shape::LIGHT ) ) {

			report.expect ( inks_near ( profile, 0.0f, 0.0f, 0.0f, 0.5f, 188, 188, 188 ), "half the light is 188" );

			continue;

		}

		report.expect ( inks_near ( profile, 0.0f, 0.0f, 0.0f, 0.5f, 119, 119, 119 ), stock::writer ( ).add ( names [ i ] ).add ( ": half the black ink is a lightness of 50" ).get ( ) );
		report.expect ( inks_near ( profile, 0.0f, 1.0f, 0.0f, 0.0f, 255, 111, 165 ) && inks_near ( profile, 0.0f, 0.0f, 1.0f, 0.0f, 180, 161, 88 ) && inks_near ( profile, 0.0f, 1.0f, 1.0f, 0.0f, 162, 0, 20 ), stock::writer ( ).add ( names [ i ] ).add ( ": inks take the profile's colors" ).get ( ) );
		report.expect ( inks_near ( profile, 0.0f, 0.5f, 0.0f, 0.0f, 255, 187, 209 ), stock::writer ( ).add ( names [ i ] ).add ( ": and are blended between its steps" ).get ( ) );

	}

}

void tests::inks_follow_curves ( check& report ) {

	stock::list < uint8_t > bytes;
	image::inks_tag tag;
	const double wanted [ 5 ] = { 0.25, 0.36, 0.46, 0.05, 0.15 };
	const int32_t counts [ 5 ] = { 1, 3, 4, 5, 7 };
	const double given [ 5 ] [ 7 ] = {
		{ 2.0 },
		{ 2.0, 0.8, 0.2 },
		{ 2.0, 0.8, 0.2, 0.1 },
		{ 2.0, 1.0, 0.0, 0.1, 0.75 },
		{ 2.0, 1.0, 0.0, 0.1, 0.75, 0.1, 0.1 }
	};

	for ( int32_t i = 0; i < 5; i++ ) {

		image::put_bytes ( bytes, "para", 4 );
		image::put_zeros ( bytes, 4 );
		image::put_be16 ( bytes, static_cast < uint32_t > ( i ) );
		image::put_zeros ( bytes, 2 );

		for ( int32_t k = 0; k < counts [ i ]; k++ )
			image::put_be32 ( bytes, static_cast < uint32_t > ( given [ i ] [ k ] * 65536.0 + 0.5 ) );

	}

	image::put_bytes ( bytes, "curv", 4 );
	image::put_zeros ( bytes, 4 );
	image::put_be32 ( bytes, 1 );
	image::put_be16 ( bytes, 512 );
	image::put_zeros ( bytes, 2 );
	image::put_bytes ( bytes, "curv", 4 );
	image::put_zeros ( bytes, 4 );
	image::put_be32 ( bytes, 3 );
	image::put_be16 ( bytes, 65535 );
	image::put_be16 ( bytes, 13107 );
	image::put_be16 ( bytes, 0 );
	image::put_zeros ( bytes, 2 );
	image::put_bytes ( bytes, "curv", 4 );
	image::put_zeros ( bytes, 8 );
	tag.at = bytes.data ( );
	tag.size = bytes.count ( );

	int64_t at = 0;

	for ( int32_t i = 0; i < 8; i++ ) {

		stock::list < float > curve;
		double value = i < 5 ? wanted [ i ] : i == 5 ? 0.25 : i == 6 ? 0.2 : 0.5;

		report.expect ( image::inks_curve ( tag, at, curve ) && stock::abs ( static_cast < double > ( image::inks_bend ( curve, 0.5f ) ) - value ) < 0.001, stock::writer ( ).add ( "curve " ).number ( i ).get ( ) );

	}

	report.expect ( at == bytes.count ( ), "each curve ends where the next begins" );

}

void tests::inks_color_jpeg_and_tiff ( check& report ) {

	stock::list < uint8_t > profile;
	stock::list < uint8_t > file;
	stock::list < uint8_t > whole;
	stock::list < uint64_t > held;
	image::picture source;
	image::picture read;
	jpeg_options options;

	inks_make ( inks_shape::WIDE, profile );
	source.create ( 8, 8, image::layout::RGBA8 );

	for ( int32_t k = 0; k < 256; k++ )
		source.pixels [ k ] = k % 4 == 1 ? 0 : 255;

	options.quality = 100;
	options.adobe = true;
	jpeg_write ( source, options, file );
	whole.add ( file.data ( ), 2 );

	int32_t half = profile.count ( ) / 2;

	for ( int32_t i = 0; i < 2; i++ ) {

		int32_t size = i == 0 ? half : profile.count ( ) - half;

		image::put_be16 ( whole, 0xFFE2 );
		image::put_be16 ( whole, static_cast < uint32_t > ( size + 16 ) );
		image::put_bytes ( whole, "ICC_PROFILE", 12 );
		image::put8 ( whole, static_cast < uint32_t > ( i + 1 ) );
		image::put8 ( whole, 2 );
		whole.add ( profile.data ( ) + i * half, size );

	}

	whole.add ( file.data ( ) + 2, file.count ( ) - 2 );
	report.expect ( image::jpeg_read ( whole.data ( ), whole.count ( ), read ) == image::status::OK && stock::abs ( read.pixels [ 0 ] - 255 ) <= 2 && stock::abs ( read.pixels [ 1 ] - 111 ) <= 2 && stock::abs ( read.pixels [ 2 ] - 165 ) <= 2, "a JPEG's inks take the colors of the profile in it, stored in two pieces" );
	report.expect ( image::jpeg_read ( file.data ( ), file.count ( ), read ) == image::status::OK && read.pixels [ 0 ] >= 253 && read.pixels [ 1 ] <= 2 && read.pixels [ 2 ] >= 253, "without a profile they are mixed plainly" );

	const uint8_t inks [ 8 ] = { 0, 255, 0, 0, 0, 0, 0, 128 };
	stock::list < uint8_t > data;
	tiff_maker made;

	for ( uint8_t one : profile )
		held.push ( one );

	data.add ( inks, 8 );
	made.basics ( 2, 1, 8, 4, TIFF_CMYK, TIFF_PLAIN );
	made.many ( TIFF_PROFILE, 7, held.data ( ), held.count ( ) );
	made.chunks.push ( data );
	made.finish ( file );
	report.expect ( image::tiff_read ( file.data ( ), file.count ( ), read ) == image::status::OK && stock::abs ( read.pixels [ 1 ] - 111 ) <= 1 && stock::abs ( read.pixels [ 2 ] - 165 ) <= 1 && stock::abs ( read.pixels [ 3 ] - 119 ) <= 1, "and so do a TIFF's" );

}

void tests::inks_survive_damage ( check& report ) {

	stock::random_state luck = stock::random_seeded ( 319 );
	int32_t opened = 0;
	bool fine = true;

	for ( int32_t turn = 0; turn < INKS_TESTS_DAMAGE; turn++ ) {

		stock::list < uint8_t > bytes;
		image::inks_profile profile;

		inks_make ( static_cast < inks_shape > ( turn % INKS_TESTS_SHAPES ), bytes );

		for ( int32_t i = stock::random_range ( luck, 1, 4 ); i > 0; i-- )
			bytes [ stock::random_range ( luck, i % 2 == 0 ? 0 : 128, stock::min ( bytes.count ( ) - 1, 230 ) ) ] = static_cast < uint8_t > ( stock::random_range ( luck, 0, 255 ) );

		if ( turn % 3 == 0 )
			bytes.resize ( stock::random_range ( luck, 0, bytes.count ( ) ) );

		if ( !image::inks_open ( bytes.data ( ), bytes.count ( ), profile ) )
			continue;

		opened++;

		for ( int32_t i = 0; i < 8; i++ ) {

			float inks [ 4 ] = { };
			float linear [ 3 ] = { };

			for ( float& one : inks )
				one = static_cast < float > ( stock::random_range ( luck, 0, 4 ) ) / 4.0f;

			image::inks_linear ( profile, inks, linear );

			for ( float one : linear )
				fine = fine && one >= 0.0f && one <= 1.0f;

		}

	}

	report.expect ( fine && opened > 0 && opened < INKS_TESTS_DAMAGE, "damaged profiles are refused or give a color" );

}

void tests::inks_tests ( suite& into ) {

	into.add ( "inks_follow_every_kind_of_table", inks_follow_every_kind_of_table );
	into.add ( "inks_follow_curves", inks_follow_curves );
	into.add ( "inks_color_jpeg_and_tiff", inks_color_jpeg_and_tiff );
	into.add ( "inks_survive_damage", inks_survive_damage );

}