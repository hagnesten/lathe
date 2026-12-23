#include "tests/picture_tests/picture_tests.h"
#include "image/arrange/arrange.h"
#include "image/convert/convert.h"
#include "image/curves/curves.h"
#include "image/transfer/transfer.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "stock/numbers/random/random.h"

void tests::picture_fill_gray ( image::picture& made, int32_t wide, int32_t high, image::layout form, const float* values ) {

	made.create ( wide, high, form );

	for ( int32_t y = 0; y < high; y++ ) {

		for ( int32_t x = 0; x < wide; x++ ) {

			float value = values [ y * wide + x ];
			float pixel [ 4 ] = { value, value, value, 1.0f };

			made.write ( x, y, pixel );

		}

	}

}

float tests::picture_gray_at ( const image::picture& from, int32_t x, int32_t y ) {

	float pixel [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

	from.read ( x, y, pixel );

	return pixel [ 0 ];

}

double tests::picture_resample ( const float* values, int32_t from, int32_t to, int32_t at, image::filter how ) {

	double scale = static_cast < double > ( from ) / static_cast < double > ( to );
	double stretch = scale > 1.0 ? scale : 1.0;
	double center = ( static_cast < double > ( at ) + 0.5 ) * scale;
	double sum = 0.0;
	double total = 0.0;

	for ( int32_t k = -64; k < from + 64; k++ ) {

		double offset = ( static_cast < double > ( k ) + 0.5 - center ) / stretch;
		double away = offset < 0.0 ? -offset : offset;
		double weight = 0.0;

		if ( how == image::filter::BILINEAR )
			weight = away < 1.0 ? 1.0 - away : 0.0;
		else if ( how == image::filter::BICUBIC )
			weight = away < 1.0 ? 1.5 * away * away * away - 2.5 * away * away + 1.0 : away < 2.0 ? -0.5 * away * away * away + 2.5 * away * away - 4.0 * away + 2.0 : 0.0;
		else if ( away < 3.0 )
			weight = away == 0.0 ? 1.0 : image::curve_sine_pi ( away ) * image::curve_sine_pi ( away / 3.0 ) / ( stock::pi * away * stock::pi * away / 3.0 );

		sum += weight * static_cast < double > ( values [ k < 0 ? 0 : k >= from ? from - 1 : k ] );
		total += weight;

	}

	return sum / total;

}

int32_t tests::picture_round ( double value ) {

	return static_cast < int32_t > ( stock::floor ( value + 0.5 ) );

}

void tests::curve_functions_match_known_values ( check& report ) {

	report.close ( image::curve_power ( 2.0, 10.0 ), 1024.0, 1.0e-10, "two to the tenth" );
	report.close ( image::curve_power ( 2.0, 0.5 ), 1.4142135623730951, 1.0e-14, "the root of two as a power" );
	report.close ( image::curve_power ( 10.0, -3.0 ), 0.001, 1.0e-16, "a negative exponent" );
	report.close ( image::curve_power ( 0.0, 2.4 ), 0.0, 0.0, "zero to a power" );
	report.close ( image::curve_power ( 7.0, 0.0 ), 1.0, 0.0, "anything to the zeroth" );
	report.close ( image::curve_exp ( 1.0 ), 2.718281828459045, 1.0e-14, "e" );
	report.close ( image::curve_exp ( 0.0 ), 1.0, 0.0, "exp of zero" );
	report.close ( image::curve_exp ( -20.0 ) * 1.0e9, 2.061153622438558, 1.0e-12, "a small exp" );
	report.close ( image::curve_log ( 10.0 ), 2.302585092994046, 1.0e-14, "log of ten" );
	report.close ( image::curve_log ( 1.0 ), 0.0, 0.0, "log of one" );
	report.close ( image::curve_log ( 0.001 ), -6.907755278982137, 1.0e-13, "log of a small number" );
	report.close ( image::curve_sine_pi ( 1.0 / 6.0 ), 0.5, 1.0e-15, "sine of thirty degrees" );
	report.close ( image::curve_sine_pi ( 0.25 ), 0.7071067811865476, 1.0e-15, "sine of forty-five degrees" );
	report.close ( image::curve_sine_pi ( 1.0 ), 0.0, 0.0, "sine of a half turn is exactly zero" );
	report.close ( image::curve_sine_pi ( 1.5 ), -1.0, 1.0e-15, "sine of three quarters of a turn" );
	report.close ( image::curve_sine_pi ( -0.5 ), -1.0, 1.0e-15, "sine of a negative angle" );
	report.close ( image::curve_cosine_pi ( 1.0 / 3.0 ), 0.5, 1.0e-15, "cosine of sixty degrees" );

	double worst = 0.0;

	for ( int32_t i = 1; i < 2000; i++ ) {

		double value = static_cast < double > ( i ) * 0.37 + 0.001;
		double back = image::curve_exp ( image::curve_log ( value ) );

		worst = stock::max ( worst, stock::abs ( back - value ) / value );

	}

	report.expect ( worst < 1.0e-13, "exp undoes log to thirteen digits" );

}

void tests::srgb_transfer_is_the_exact_curve ( check& report ) {

	report.close ( image::srgb_to_linear ( 0.5 ), 0.21404114048223255, 1.0e-13, "half gray decodes" );
	report.close ( image::linear_to_srgb ( 0.5 ), 0.7353569830524495, 1.0e-13, "half light encodes" );
	report.close ( image::srgb_to_linear ( 0.02 ), 0.02 / 12.92, 1.0e-17, "the straight part below the knee" );
	report.close ( image::linear_to_srgb ( 0.002 ), 0.002 * 12.92, 1.0e-17, "the straight part of the encoder" );
	report.close ( image::srgb_to_linear ( 0.0 ), 0.0, 0.0, "black stays black" );
	report.close ( image::srgb_to_linear ( 1.0 ), 1.0, 1.0e-15, "white stays white" );
	report.close ( image::linear_to_srgb ( 1.0 ), 1.0, 1.0e-15, "white encodes to white" );

	double worst = 0.0;

	for ( int32_t i = 0; i <= 1000; i++ ) {

		double value = static_cast < double > ( i ) / 1000.0;

		worst = stock::max ( worst, stock::abs ( image::linear_to_srgb ( image::srgb_to_linear ( value ) ) - value ) );

	}

	report.expect ( worst < 1.0e-13, "encoding undoes decoding" );

	bool table = true;
	bool rising = true;
	bool back = true;

	for ( int32_t i = 0; i < 256; i++ ) {

		table = table && image::transfer_now.linear [ i ] == static_cast < float > ( image::srgb_to_linear ( static_cast < double > ( i ) / 255.0 ) );
		rising = rising && ( i == 0 || image::transfer_now.linear [ i ] > image::transfer_now.linear [ i - 1 ] );
		back = back && image::srgb8_from_linear ( image::transfer_now.linear [ i ] ) == i;

	}

	report.expect ( table, "the table holds the curve for every byte" );
	report.expect ( rising, "the table rises" );
	report.expect ( back, "every byte survives decode and encode" );
	report.same ( image::srgb8_from_linear ( 0.5f ), 188, "half light is byte 188" );
	report.same ( image::srgb8_from_linear ( 0.18f ), 118, "middle gray is byte 118" );
	report.same ( image::srgb8_from_linear ( -1.0f ), 0, "below black clamps" );
	report.same ( image::srgb8_from_linear ( 2.0f ), 255, "above white clamps" );

	image::transfer_wide wide;
	bool wide_back = wide.make ( );

	for ( int32_t i = 0; wide_back && i < 65536; i += 97 )
		wide_back = image::srgb16_from_linear ( wide.linear [ i ], wide ) == i;

	report.expect ( wide_back, "sixteen-bit values survive decode and encode" );
	report.same ( image::srgb16_from_linear ( 1.0f, wide ), 65535, "white is the top sixteen-bit value" );

}

void tests::picture_layouts_describe_their_pixels ( check& report ) {

	const int32_t channels [ 12 ] = { 1, 2, 3, 4, 1, 2, 3, 4, 1, 2, 3, 4 };
	const int32_t sizes [ 12 ] = { 1, 1, 1, 1, 2, 2, 2, 2, 4, 4, 4, 4 };

	for ( int32_t i = 0; i < 12; i++ ) {

		image::layout form = static_cast < image::layout > ( i );
		image::picture made;

		report.same ( image::layout_channels ( form ), channels [ i ], "channel count" );
		report.same ( image::layout_sample_bytes ( form ), sizes [ i ], "bytes per sample" );
		report.same ( image::layout_pixel_bytes ( form ), channels [ i ] * sizes [ i ], "bytes per pixel" );
		report.expect ( image::layout_has_alpha ( form ) == ( channels [ i ] % 2 == 0 ), "two and four channels carry alpha" );
		report.expect ( image::layout_make ( channels [ i ], image::layout_sample ( form ) ) == form, "a layout is rebuilt from its parts" );
		report.expect ( made.create ( 5, 3, form ), "a small picture is made" );
		report.same ( made.bytes ( ), 15 * channels [ i ] * sizes [ i ], "bytes of the whole picture" );
		report.same ( made.row_bytes ( ), 5 * channels [ i ] * sizes [ i ], "bytes of one row" );

		int32_t sum = 0;

		for ( int64_t k = 0; k < made.bytes ( ); k++ )
			sum += made.pixels [ k ];

		report.same ( sum, 0, "a new picture is cleared" );

		float in [ 4 ] = { 0.25f, 0.5f, 0.75f, 1.0f };
		float out [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

		made.write ( 4, 2, in );
		made.read ( 4, 2, out );
		report.close ( out [ 0 ], 0.25, 0.002, "the first channel reads back" );
		report.close ( out [ 1 ], channels [ i ] >= 3 ? 0.5 : 0.25, 0.002, "gray fills green" );
		report.close ( out [ 3 ], 1.0, 0.0, "alpha reads back or is opaque" );

	}

	image::picture bad;

	report.expect ( !bad.create ( 0, 4, image::layout::RGBA8 ), "zero width is refused" );
	report.expect ( !bad.create ( 4, -1, image::layout::RGBA8 ), "negative height is refused" );
	report.expect ( !bad.create ( PICTURE_MOST_SIDE + 1, 1, image::layout::GRAY8 ), "a side past the limit is refused" );
	report.expect ( !bad.create ( PICTURE_MOST_SIDE, PICTURE_MOST_SIDE, image::layout::GRAY8 ), "too many pixels are refused" );
	report.expect ( bad.empty ( ), "a refused picture is empty" );
	report.expect ( image::size_allowed ( PICTURE_MOST_SIDE, 1 ) && !image::size_allowed ( 1, 0 ), "the size check" );

}

void tests::picture_copies_moves_and_compares ( check& report ) {

	image::picture first;

	first.create ( 4, 4, image::layout::RGB16 );
	first.srgb = false;

	for ( int64_t i = 0; i < first.bytes ( ); i++ )
		first.pixels [ i ] = static_cast < uint8_t > ( i * 5 + 1 );

	image::picture copy = first;

	report.expect ( copy.same ( first ), "a copy is the same picture" );
	report.expect ( copy.pixels != first.pixels, "a copy owns its pixels" );
	report.expect ( !copy.srgb, "a copy keeps the flags" );
	copy.pixels [ 7 ]++;
	report.expect ( !copy.same ( first ), "one changed byte is a different picture" );
	copy.pixels [ 7 ]--;
	copy.premultiplied = true;
	report.expect ( !copy.same ( first ), "a changed flag is a different picture" );

	const uint8_t* held = first.pixels;
	image::picture moved = stock::move ( first );

	report.expect ( moved.pixels == held && first.empty ( ) && first.width == 0, "moving takes the pixels" );
	copy = stock::move ( moved );
	report.expect ( copy.pixels == held && moved.empty ( ), "move assignment takes the pixels" );
	copy.reset ( );
	report.expect ( copy.empty ( ) && copy.height == 0, "reset empties" );

}

void tests::picture_converts_between_layouts ( check& report ) {

	image::picture start;

	start.create ( 3, 2, image::layout::RGBA8 );

	for ( int64_t i = 0; i < start.bytes ( ); i++ )
		start.pixels [ i ] = static_cast < uint8_t > ( i * 11 + 3 );

	image::picture wide;
	image::picture real;
	image::picture back;

	report.expect ( image::convert ( start, image::layout::RGBA16, wide ), "eight to sixteen bits" );

	bool scaled = true;

	for ( int64_t i = 0; i < start.bytes ( ); i++ )
		scaled = scaled && image::load16 ( wide.pixels + i * 2 ) == start.pixels [ i ] * 257;

	report.expect ( scaled, "sixteen-bit values are the byte times 257" );
	report.expect ( image::convert ( start, image::layout::RGBA32F, real ), "eight bits to float" );

	bool divided = true;

	for ( int64_t i = 0; i < start.bytes ( ); i++ )
		divided = divided && image::load_float ( real.pixels + i * 4 ) == static_cast < float > ( start.pixels [ i ] ) / 255.0f;

	report.expect ( divided, "float values are the byte over 255" );
	report.expect ( image::convert ( wide, image::layout::RGBA8, back ) && back.same ( start ), "sixteen bits come back to the same bytes" );
	report.expect ( image::convert ( real, image::layout::RGBA8, back ) && back.same ( start ), "floats come back to the same bytes" );
	report.expect ( image::convert ( real, image::layout::RGBA16, back ) && back.same ( wide ), "floats go to the same sixteen-bit values" );

	image::picture odd;

	odd.create ( 4, 1, image::layout::GRAY16 );

	const uint16_t values [ 4 ] = { 0, 32767, 32768, 65535 };

	for ( int32_t i = 0; i < 4; i++ )
		image::store16 ( odd.pixels + i * 2, values [ i ] );

	report.expect ( image::convert ( odd, image::layout::GRAY8, back ), "sixteen to eight bits" );

	for ( int32_t i = 0; i < 4; i++ )
		report.same ( back.pixels [ i ], ( values [ i ] + 128 ) / 257, "sixteen bits round to the nearest byte" );

	image::picture loose;

	loose.create ( 4, 1, image::layout::GRAY32F );

	const float reals [ 4 ] = { -1.0f, 0.5f, 0.999f, 2.0f };
	const int32_t bytes [ 4 ] = { 0, 128, 255, 255 };

	for ( int32_t i = 0; i < 4; i++ )
		image::store_float ( loose.pixels + i * 4, reals [ i ] );

	report.expect ( image::convert ( loose, image::layout::GRAY8, back ), "float to eight bits" );

	for ( int32_t i = 0; i < 4; i++ )
		report.same ( back.pixels [ i ], bytes [ i ], "floats clamp and round" );

	image::picture gray;

	gray.create ( 2, 1, image::layout::GRAY_ALPHA8 );
	gray.pixels [ 0 ] = 40;
	gray.pixels [ 1 ] = 200;
	gray.pixels [ 2 ] = 90;
	gray.pixels [ 3 ] = 7;
	report.expect ( image::convert ( gray, image::layout::RGBA8, back ), "gray with alpha to color" );

	const uint8_t spread [ 8 ] = { 40, 40, 40, 200, 90, 90, 90, 7 };

	report.expect ( stock::bytes_equal ( back.pixels, spread, 8 ), "gray fills red, green and blue and alpha is kept" );
	report.expect ( image::convert ( gray, image::layout::RGB8, back ) && back.pixels [ 3 ] == 90 && back.pixels [ 5 ] == 90, "alpha is dropped" );
	report.expect ( image::convert ( gray, image::layout::GRAY8, back ) && back.pixels [ 0 ] == 40 && back.pixels [ 1 ] == 90, "gray alone" );

	image::picture solid;

	solid.create ( 1, 1, image::layout::RGB8 );
	solid.pixels [ 0 ] = 1;
	solid.pixels [ 1 ] = 2;
	solid.pixels [ 2 ] = 3;
	report.expect ( image::convert ( solid, image::layout::RGBA8, back ) && back.pixels [ 3 ] == 255 && back.pixels [ 2 ] == 3, "a picture without alpha becomes opaque" );
	report.expect ( image::convert ( solid, image::layout::RGBA16, back ) && image::load16 ( back.pixels + 6 ) == 65535, "opaque in sixteen bits" );
	report.expect ( image::convert_in_place ( solid, image::layout::RGBA32F ) && image::load_float ( solid.pixels + 12 ) == 1.0f, "converting in place" );
	report.expect ( !image::convert ( image::picture ( ), image::layout::RGB8, back ), "an empty picture does not convert" );

}

void tests::picture_gray_comes_from_linear_light ( check& report ) {

	const uint8_t colors [ 5 ] [ 3 ] = { { 255, 0, 0 }, { 0, 255, 0 }, { 0, 0, 255 }, { 200, 120, 40 }, { 255, 255, 255 } };
	image::picture color;
	image::picture gray;

	color.create ( 5, 1, image::layout::RGB8 );

	for ( int32_t i = 0; i < 5; i++ )
		stock::bytes_copy ( color.pixels + i * 3, colors [ i ], 3 );

	report.expect ( image::convert ( color, image::layout::GRAY8, gray ), "color to gray" );

	for ( int32_t i = 0; i < 5; i++ ) {

		double light = 0.2126 * image::srgb_to_linear ( colors [ i ] [ 0 ] / 255.0 ) + 0.7152 * image::srgb_to_linear ( colors [ i ] [ 1 ] / 255.0 ) + 0.0722 * image::srgb_to_linear ( colors [ i ] [ 2 ] / 255.0 );

		report.same ( gray.pixels [ i ], picture_round ( image::linear_to_srgb ( light ) * 255.0 ), "gray is the encoded luminance" );

	}

	color.srgb = false;
	report.expect ( image::convert ( color, image::layout::GRAY8, gray ), "linear color to gray" );

	for ( int32_t i = 0; i < 5; i++ )
		report.same ( gray.pixels [ i ], picture_round ( 0.2126 * colors [ i ] [ 0 ] + 0.7152 * colors [ i ] [ 1 ] + 0.0722 * colors [ i ] [ 2 ] ), "linear gray is the plain weighted sum" );

	image::picture wide;
	image::picture wide_gray;

	color.srgb = true;
	image::convert ( color, image::layout::RGB16, wide );
	report.expect ( image::convert ( wide, image::layout::GRAY_ALPHA16, wide_gray ), "sixteen-bit color to gray" );

	double light = 0.2126 * image::srgb_to_linear ( 200.0 / 255.0 ) + 0.7152 * image::srgb_to_linear ( 120.0 / 255.0 ) + 0.0722 * image::srgb_to_linear ( 40.0 / 255.0 );

	report.close ( image::load16 ( wide_gray.pixels + 12 ), image::linear_to_srgb ( light ) * 65535.0, 1.0, "sixteen-bit gray is the encoded luminance" );
	report.same ( image::load16 ( wide_gray.pixels + 14 ), 65535, "gray made from color is opaque" );

}

void tests::picture_changes_between_srgb_and_linear ( check& report ) {

	image::picture made;

	made.create ( 3, 1, image::layout::RGBA8 );

	const uint8_t bytes [ 12 ] = { 0, 128, 255, 128, 10, 60, 200, 0, 30, 90, 150, 255 };

	stock::bytes_copy ( made.pixels, bytes, 12 );
	report.expect ( image::to_linear ( made ) && !made.srgb, "a picture becomes linear" );

	bool decoded = true;

	for ( int32_t i = 0; i < 12; i++ ) {

		int32_t wanted = i % 4 == 3 ? bytes [ i ] : picture_round ( image::srgb_to_linear ( bytes [ i ] / 255.0 ) * 255.0 );

		decoded = decoded && made.pixels [ i ] == wanted;

	}

	report.expect ( decoded, "colors are decoded and alpha is left alone" );

	image::picture real;

	real.create ( 2, 1, image::layout::RGB32F );
	real.srgb = false;

	const float lights [ 6 ] = { 0.0f, 0.18f, 1.0f, 0.5f, 0.001f, 4.0f };

	for ( int32_t i = 0; i < 6; i++ )
		image::store_float ( real.pixels + i * 4, lights [ i ] );

	report.expect ( image::to_srgb ( real ) && real.srgb, "a float picture becomes encoded" );

	for ( int32_t i = 0; i < 6; i++ )
		report.close ( image::load_float ( real.pixels + i * 4 ), image::linear_to_srgb ( lights [ i ] ), 1.0e-6, "float values follow the curve, past white too" );

	report.expect ( image::to_linear ( real ), "and back" );

	for ( int32_t i = 0; i < 6; i++ )
		report.close ( image::load_float ( real.pixels + i * 4 ), lights [ i ], 1.0e-5, "the float round trip keeps the light" );

	report.expect ( image::to_srgb ( real ) && image::to_srgb ( real ), "encoding an encoded picture changes nothing" );

}

void tests::alpha_premultiplies_in_linear_light ( check& report ) {

	const uint8_t bytes [ 16 ] = { 200, 100, 50, 128, 255, 255, 255, 255, 90, 80, 70, 0, 13, 250, 77, 1 };
	image::picture plain;

	plain.create ( 4, 1, image::layout::RGBA8 );
	plain.srgb = false;
	stock::bytes_copy ( plain.pixels, bytes, 16 );
	report.expect ( image::premultiply ( plain ) && plain.premultiplied, "a linear picture is premultiplied" );

	for ( int32_t i = 0; i < 16; i++ ) {

		int32_t alpha = bytes [ i | 3 ];
		int32_t wanted = i % 4 == 3 ? alpha : ( bytes [ i ] * alpha * 2 + 255 ) / 510;

		report.same ( plain.pixels [ i ], wanted, "linear colors are scaled by alpha" );

	}

	image::picture curved;

	curved.create ( 4, 1, image::layout::RGBA8 );
	stock::bytes_copy ( curved.pixels, bytes, 16 );
	report.expect ( image::premultiply ( curved ), "an encoded picture is premultiplied" );

	for ( int32_t i = 0; i < 16; i++ ) {

		int32_t alpha = bytes [ i | 3 ];
		int32_t wanted = i % 4 == 3 ? alpha : picture_round ( image::linear_to_srgb ( image::srgb_to_linear ( bytes [ i ] / 255.0 ) * alpha / 255.0 ) * 255.0 );

		report.same ( curved.pixels [ i ], wanted, "encoded colors are scaled in linear light" );

	}

	report.expect ( image::premultiply ( curved ), "premultiplying twice is fine" );
	report.same ( curved.pixels [ 4 ], 255, "and changes nothing" );
	report.expect ( image::unpremultiply ( curved ) && !curved.premultiplied, "the picture is made straight again" );
	report.expect ( curved.pixels [ 4 ] == 255 && curved.pixels [ 5 ] == 255 && curved.pixels [ 7 ] == 255, "opaque pixels come back exactly" );
	report.expect ( curved.pixels [ 8 ] == 0 && curved.pixels [ 9 ] == 0 && curved.pixels [ 11 ] == 0, "clear pixels have no color left" );
	report.expect ( curved.pixels [ 0 ] >= 198 && curved.pixels [ 0 ] <= 202 && curved.pixels [ 1 ] >= 98 && curved.pixels [ 1 ] <= 102, "half-clear pixels come back within the rounding" );

	image::picture real;

	real.create ( 1, 1, image::layout::RGBA32F );
	real.srgb = false;

	const float pixel [ 4 ] = { 0.8f, 0.4f, 0.2f, 0.25f };

	real.write ( 0, 0, pixel );
	image::premultiply ( real );
	report.close ( image::load_float ( real.pixels ), 0.8 * 0.25, 1.0e-7, "floats are scaled by alpha" );
	report.close ( image::load_float ( real.pixels + 12 ), 0.25, 0.0, "alpha itself is kept" );
	image::unpremultiply ( real );
	report.close ( image::load_float ( real.pixels + 4 ), 0.4, 1.0e-7, "floats come back" );

	image::picture wide;

	wide.create ( 1, 1, image::layout::GRAY_ALPHA16 );
	wide.srgb = false;
	image::store16 ( wide.pixels, 40000 );
	image::store16 ( wide.pixels + 2, 30000 );
	image::premultiply ( wide );
	report.same ( image::load16 ( wide.pixels ), ( 40000ll * 30000 * 2 + 65535 ) / 131070, "sixteen-bit gray is scaled by alpha" );

	image::picture solid;

	solid.create ( 1, 1, image::layout::RGB8 );
	solid.pixels [ 0 ] = 9;
	report.expect ( image::premultiply ( solid ) && !solid.premultiplied && solid.pixels [ 0 ] == 9, "a picture without alpha is left alone" );

}

void tests::pictures_flip_and_rotate ( check& report ) {

	const uint8_t start [ 6 ] = { 1, 2, 3, 4, 5, 6 };
	const uint8_t rows_flipped [ 6 ] = { 4, 5, 6, 1, 2, 3 };
	const uint8_t columns_flipped [ 6 ] = { 3, 2, 1, 6, 5, 4 };
	const uint8_t once [ 6 ] = { 3, 6, 2, 5, 1, 4 };
	const uint8_t twice [ 6 ] = { 6, 5, 4, 3, 2, 1 };
	const uint8_t thrice [ 6 ] = { 4, 1, 5, 2, 6, 3 };
	image::picture made;
	image::picture turned;

	made.create ( 3, 2, image::layout::GRAY8 );
	stock::bytes_copy ( made.pixels, start, 6 );
	image::flip_rows ( made );
	report.expect ( stock::bytes_equal ( made.pixels, rows_flipped, 6 ), "rows flip top to bottom" );
	image::flip_rows ( made );
	image::flip_columns ( made );
	report.expect ( stock::bytes_equal ( made.pixels, columns_flipped, 6 ), "columns flip left to right" );
	image::flip_columns ( made );
	report.expect ( image::rotate ( made, 1, turned ) && turned.width == 2 && turned.height == 3, "a quarter turn swaps the sides" );
	report.expect ( stock::bytes_equal ( turned.pixels, once, 6 ), "one quarter turn goes counter-clockwise" );
	report.expect ( image::rotate ( made, 2, turned ) && turned.width == 3 && stock::bytes_equal ( turned.pixels, twice, 6 ), "a half turn" );
	report.expect ( image::rotate ( made, 3, turned ) && stock::bytes_equal ( turned.pixels, thrice, 6 ), "three quarter turns" );
	report.expect ( image::rotate ( made, -1, turned ) && stock::bytes_equal ( turned.pixels, thrice, 6 ), "one quarter turn the other way" );
	report.expect ( image::rotate ( made, 4, turned ) && turned.same ( made ), "a full turn" );

	image::picture wide;
	image::picture step;

	wide.create ( 5, 3, image::layout::RGBA16 );
	wide.premultiplied = true;

	for ( int64_t i = 0; i < wide.bytes ( ); i++ )
		wide.pixels [ i ] = static_cast < uint8_t > ( i * 7 + 1 );

	image::picture walked = wide;

	for ( int32_t i = 0; i < 4; i++ ) {

		image::rotate ( walked, 1, step );
		walked = step;

	}

	report.expect ( walked.same ( wide ), "four quarter turns of wide pixels give the picture back" );
	image::rotate ( wide, 1, step );
	image::rotate ( step, 3, walked );
	report.expect ( walked.same ( wide ) && step.premultiplied, "a turn and its opposite cancel and flags are kept" );
	walked = wide;
	image::flip_columns ( walked );
	image::flip_rows ( walked );
	image::rotate ( wide, 2, step );
	report.expect ( walked.same ( step ), "both flips equal a half turn" );

}

void tests::pictures_crop_paste_and_pad ( check& report ) {

	const uint8_t start [ 6 ] = { 1, 2, 3, 4, 5, 6 };
	image::picture made;
	image::picture cut;

	made.create ( 3, 2, image::layout::GRAY8 );
	made.srgb = false;
	stock::bytes_copy ( made.pixels, start, 6 );
	report.expect ( image::crop ( made, 1, 0, 2, 2, cut ) && cut.width == 2 && cut.height == 2 && !cut.srgb, "a crop inside the picture" );
	report.expect ( cut.pixels [ 0 ] == 2 && cut.pixels [ 1 ] == 3 && cut.pixels [ 2 ] == 5 && cut.pixels [ 3 ] == 6, "the crop holds the right pixels" );
	report.expect ( !image::crop ( made, 2, 0, 2, 1, cut ), "a crop past the right side is refused" );
	report.expect ( !image::crop ( made, 0, 1, 1, 2, cut ), "a crop past the bottom is refused" );
	report.expect ( !image::crop ( made, -1, 0, 1, 1, cut ) && !image::crop ( made, 0, 0, 0, 1, cut ), "a crop that starts outside or is empty is refused" );
	report.expect ( !image::crop ( made, 1, 0, LATHE_INT32_MOST, 1, cut ), "a huge crop does not overflow" );

	image::picture patch;

	patch.create ( 2, 2, image::layout::GRAY8 );
	patch.pixels [ 0 ] = 9;
	patch.pixels [ 1 ] = 8;
	patch.pixels [ 2 ] = 7;
	patch.pixels [ 3 ] = 6;

	image::picture onto = made;

	report.expect ( image::paste ( onto, patch, -1, 1 ), "a paste that hangs off the corner" );

	const uint8_t clipped [ 6 ] = { 1, 2, 3, 8, 5, 6 };

	report.expect ( stock::bytes_equal ( onto.pixels, clipped, 6 ), "only the part inside lands" );
	onto = made;
	report.expect ( image::paste ( onto, patch, 1, 0 ), "a paste inside" );

	const uint8_t inside [ 6 ] = { 1, 9, 8, 4, 7, 6 };

	report.expect ( stock::bytes_equal ( onto.pixels, inside, 6 ), "the whole patch lands" );
	onto = made;
	report.expect ( image::paste ( onto, patch, 50, 50 ) && image::paste ( onto, patch, -50, 0 ) && onto.same ( made ), "a paste fully outside changes nothing" );

	image::picture other;

	other.create ( 1, 1, image::layout::RGB8 );
	report.expect ( !image::paste ( onto, other, 0, 0 ), "a paste of another layout is refused" );

	image::picture padded;

	report.expect ( image::pad ( made, 1, 1, 2, 1, image::edge::CLEAR, padded ) && padded.width == 6 && padded.height == 4, "padding grows the picture" );

	const uint8_t cleared [ 24 ] = { 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 0, 0, 0, 4, 5, 6, 0, 0, 0, 0, 0, 0, 0, 0 };
	const uint8_t clamped [ 24 ] = { 1, 1, 2, 3, 3, 3, 1, 1, 2, 3, 3, 3, 4, 4, 5, 6, 6, 6, 4, 4, 5, 6, 6, 6 };
	const uint8_t wrapped [ 24 ] = { 6, 4, 5, 6, 4, 5, 3, 1, 2, 3, 1, 2, 6, 4, 5, 6, 4, 5, 3, 1, 2, 3, 1, 2 };
	const uint8_t mirrored [ 24 ] = { 1, 1, 2, 3, 3, 2, 1, 1, 2, 3, 3, 2, 4, 4, 5, 6, 6, 5, 4, 4, 5, 6, 6, 5 };

	report.expect ( stock::bytes_equal ( padded.pixels, cleared, 24 ), "clear padding is zero" );
	report.expect ( image::pad ( made, 1, 1, 2, 1, image::edge::CLAMP, padded ) && stock::bytes_equal ( padded.pixels, clamped, 24 ), "clamp padding repeats the border" );
	report.expect ( image::pad ( made, 1, 1, 2, 1, image::edge::WRAP, padded ) && stock::bytes_equal ( padded.pixels, wrapped, 24 ), "wrap padding tiles the picture" );
	report.expect ( image::pad ( made, 1, 1, 2, 1, image::edge::MIRROR, padded ) && stock::bytes_equal ( padded.pixels, mirrored, 24 ), "mirror padding reflects the picture" );
	report.expect ( !image::pad ( made, -1, 0, 0, 0, image::edge::CLEAR, padded ), "negative padding is refused" );
	report.expect ( image::pad ( made, 0, 0, 0, 0, image::edge::CLEAR, padded ) && padded.same ( made ), "no padding is a copy" );

}

void tests::resize_box_averages_in_linear_light ( check& report ) {

	const float values [ 8 ] = { 0.1f, 0.3f, 0.5f, 0.9f, 0.2f, 0.4f, 0.7f, 0.3f };
	image::picture made;
	image::picture small;

	picture_fill_gray ( made, 4, 2, image::layout::GRAY32F, values );
	made.srgb = false;
	report.expect ( image::resize ( made, 2, 1, image::filter::BOX, small ) && small.width == 2 && small.height == 1, "halving with the box filter" );
	report.close ( picture_gray_at ( small, 0, 0 ), ( 0.1 + 0.3 + 0.2 + 0.4 ) / 4.0, 1.0e-6, "the left block is averaged" );
	report.close ( picture_gray_at ( small, 1, 0 ), ( 0.5 + 0.9 + 0.7 + 0.3 ) / 4.0, 1.0e-6, "the right block is averaged" );

	const float three [ 3 ] = { 0.2f, 0.8f, 0.5f };

	picture_fill_gray ( made, 3, 1, image::layout::GRAY32F, three );
	made.srgb = false;
	report.expect ( image::resize ( made, 2, 1, image::filter::BOX, small ), "three pixels into two" );
	report.close ( picture_gray_at ( small, 0, 0 ), ( 0.2 + 0.5 * 0.8 ) / 1.5, 1.0e-6, "a split pixel counts by the part covered" );
	report.close ( picture_gray_at ( small, 1, 0 ), ( 0.5 * 0.8 + 0.5 ) / 1.5, 1.0e-6, "the other part goes to the neighbor" );
	report.expect ( image::resize ( made, 6, 1, image::filter::BOX, small ), "doubling with the box filter" );
	report.expect ( picture_gray_at ( small, 0, 0 ) == 0.2f && picture_gray_at ( small, 1, 0 ) == 0.2f && picture_gray_at ( small, 2, 0 ) == 0.8f && picture_gray_at ( small, 5, 0 ) == 0.5f, "growing with the box filter repeats pixels" );

	image::picture checker;

	checker.create ( 2, 2, image::layout::RGB8 );
	stock::bytes_fill ( checker.pixels, 255, 3 );
	stock::bytes_fill ( checker.pixels + 9, 255, 3 );
	report.expect ( image::resize ( checker, 1, 1, image::filter::BOX, small ), "a checker into one pixel" );
	report.same ( small.pixels [ 0 ], picture_round ( image::linear_to_srgb ( 0.5 ) * 255.0 ), "black and white average to half the light, byte 188" );
	report.same ( small.pixels [ 2 ], 188, "in every channel" );
	checker.srgb = false;
	report.expect ( image::resize ( checker, 1, 1, image::filter::BOX, small ) && small.pixels [ 1 ] == 128 && !small.srgb, "a linear checker averages to half the value" );

	image::picture clear;

	clear.create ( 2, 1, image::layout::RGBA8 );

	const uint8_t pair [ 8 ] = { 255, 0, 0, 255, 0, 255, 0, 0 };

	stock::bytes_copy ( clear.pixels, pair, 8 );
	report.expect ( image::resize ( clear, 1, 1, image::filter::BOX, small ), "an opaque and a clear pixel into one" );
	report.expect ( small.pixels [ 0 ] == 255 && small.pixels [ 1 ] == 0 && small.pixels [ 2 ] == 0, "the clear pixel's color does not bleed in" );
	report.same ( small.pixels [ 3 ], 128, "alpha is the average cover" );
	report.expect ( !small.premultiplied, "a straight picture stays straight" );
	clear.premultiplied = true;
	clear.pixels [ 5 ] = 0;
	report.expect ( image::resize ( clear, 1, 1, image::filter::BOX, small ) && small.premultiplied, "a premultiplied picture stays premultiplied" );
	report.same ( small.pixels [ 0 ], 188, "premultiplied red is averaged as light" );
	report.expect ( !image::resize ( clear, 0, 1, image::filter::BOX, small ) && !image::resize ( clear, 1, PICTURE_MOST_SIDE + 1, image::filter::BOX, small ), "sizes outside the limits are refused" );

}

void tests::resize_filters_weigh_like_their_kernels ( check& report ) {

	const float two [ 2 ] = { 0.0f, 1.0f };
	const float wanted_two [ 4 ] = { 0.0f, 0.25f, 0.75f, 1.0f };
	image::picture made;
	image::picture sized;

	picture_fill_gray ( made, 2, 1, image::layout::GRAY32F, two );
	made.srgb = false;
	report.expect ( image::resize ( made, 4, 1, image::filter::BILINEAR, sized ), "doubling with the bilinear filter" );

	for ( int32_t i = 0; i < 4; i++ )
		report.close ( picture_gray_at ( sized, i, 0 ), wanted_two [ i ], 1.0e-6, "bilinear growth blends neighbors by distance" );

	const float four [ 4 ] = { 0.9f, 0.1f, 0.4f, 0.6f };

	picture_fill_gray ( made, 4, 1, image::layout::GRAY32F, four );
	made.srgb = false;
	report.expect ( image::resize ( made, 2, 1, image::filter::BILINEAR, sized ), "halving with the bilinear filter" );
	report.close ( picture_gray_at ( sized, 0, 0 ), ( 0.9 * ( 0.25 + 0.75 ) + 0.1 * 0.75 + 0.4 * 0.25 ) / 2.0, 1.0e-6, "the tent widens when shrinking and clamps at the border" );
	report.close ( picture_gray_at ( sized, 1, 0 ), ( 0.1 * 0.25 + 0.4 * 0.75 + 0.6 * ( 0.75 + 0.25 ) ) / 2.0, 1.0e-6, "on the other side too" );

	const float eight [ 8 ] = { 0.0f, 0.0f, 0.2f, 1.0f, 1.0f, 0.3f, 0.6f, 0.1f };
	const image::filter filters [ 3 ] = { image::filter::BILINEAR, image::filter::BICUBIC, image::filter::LANCZOS };
	const int32_t sizes [ 4 ] = { 16, 5, 3, 11 };

	picture_fill_gray ( made, 8, 1, image::layout::GRAY32F, eight );
	made.srgb = false;

	for ( int32_t f = 0; f < 3; f++ ) {

		for ( int32_t s = 0; s < 4; s++ ) {

			double worst = 0.0;

			image::resize ( made, sizes [ s ], 1, filters [ f ], sized );

			for ( int32_t i = 0; i < sizes [ s ] && !sized.empty ( ); i++ )
				worst = stock::max ( worst, stock::abs ( picture_gray_at ( sized, i, 0 ) - picture_resample ( eight, 8, sizes [ s ], i, filters [ f ] ) ) );

			report.expect ( !sized.empty ( ) && worst < 2.0e-6, "every output pixel is the kernel-weighted sum of its inputs" );

		}

	}

	image::picture tall;

	image::rotate ( made, 3, tall );
	report.expect ( image::resize ( tall, 1, 5, image::filter::LANCZOS, sized ), "the same along the other axis" );

	double worst = 0.0;

	for ( int32_t i = 0; i < 5; i++ )
		worst = stock::max ( worst, stock::abs ( picture_gray_at ( sized, 0, i ) - picture_resample ( eight, 8, 5, i, image::filter::LANCZOS ) ) );

	report.expect ( worst < 2.0e-6, "rows and columns are filtered alike" );
	report.close ( image::filter_weight ( image::filter::BICUBIC, 0.5 ), 0.5625, 1.0e-15, "the cubic at a half" );
	report.close ( image::filter_weight ( image::filter::BICUBIC, 1.5 ), -0.0625, 1.0e-15, "the cubic goes negative past one" );
	report.close ( image::filter_weight ( image::filter::LANCZOS, 1.0 ), 0.0, 0.0, "the windowed sinc is zero on whole steps" );
	report.close ( image::filter_weight ( image::filter::LANCZOS, 0.5 ), 6.0 / ( stock::pi * stock::pi ), 1.0e-15, "the windowed sinc at a half" );
	report.close ( image::filter_weight ( image::filter::LANCZOS, 3.0 ), 0.0, 0.0, "and ends at three" );

}

void tests::resize_keeps_flat_and_same_size_pictures ( check& report ) {

	const image::filter filters [ 4 ] = { image::filter::BOX, image::filter::BILINEAR, image::filter::BICUBIC, image::filter::LANCZOS };
	const image::layout layouts [ 4 ] = { image::layout::RGBA8, image::layout::GRAY16, image::layout::RGB8, image::layout::GRAY_ALPHA16 };
	uint32_t seed = 99;

	for ( int32_t l = 0; l < 4; l++ ) {

		image::picture noise;
		image::picture flat;
		image::picture sized;

		noise.create ( 7, 5, layouts [ l ] );
		flat.create ( 7, 5, layouts [ l ] );

		for ( int64_t i = 0; i < noise.bytes ( ); i++ ) {

			seed = seed * 1664525u + 1013904223u;
			noise.pixels [ i ] = static_cast < uint8_t > ( seed >> 24 );

		}

		int32_t step = noise.pixel_bytes ( );
		int32_t size = image::layout_sample_bytes ( layouts [ l ] );

		for ( int32_t i = 0; i < 35; i++ ) {

			if ( image::layout_has_alpha ( layouts [ l ] ) )
				stock::bytes_fill ( noise.pixels + i * step + step - size, 255, size );

			for ( int32_t k = 0; k < step; k++ )
				flat.pixels [ i * step + k ] = static_cast < uint8_t > ( 40 + k * 23 );

		}

		for ( int32_t f = 0; f < 4; f++ ) {

			report.expect ( image::resize ( noise, 7, 5, filters [ f ], sized ) && sized.same ( noise ), "a resize to the same size changes nothing" );
			report.expect ( image::resize ( flat, 13, 3, filters [ f ], sized ), "a flat picture is resized" );

			bool even = sized.width == 13 && sized.height == 3;

			for ( int32_t i = 0; even && i < 39; i++ )
				even = stock::bytes_equal ( sized.pixels + i * step, flat.pixels, step );

			report.expect ( even, "a flat picture stays flat at any size" );

		}

	}

}

void tests::mip_spread_gives_clear_pixels_the_color_beside_them ( check& report ) {

	const uint8_t leaf [ 4 ] = { 40, 200, 20, 255 };
	image::picture made;
	stock::list < image::picture > levels;
	bool colored = true;

	made.create ( 8, 8, image::layout::RGBA8 );
	made.srgb = true;
	stock::bytes_copy ( made.row ( 3 ) + 4 * 4, leaf, 4 );
	report.expect ( image::mip_chain ( made, image::filter::BOX, levels ) && levels.count ( ) == 4, "a clear picture with one leaf pixel has four levels" );
	image::mip_spread ( levels );

	for ( const image::picture& level : levels )
		for ( int32_t y = 0; y < level.height; y++ )
			for ( int32_t x = 0; x < level.width; x++ )
				for ( int32_t c = 0; c < 3; c++ )
					colored = colored && stock::abs ( level.row ( y ) [ x * 4 + c ] - leaf [ c ] ) <= 1;

	report.expect ( colored && levels [ 0 ].row ( 0 ) [ 3 ] == 0 && levels [ 0 ].row ( 3 ) [ 4 * 4 + 3 ] == 255, "every clear pixel takes the leaf's color and stays clear" );

}

void tests::mip_cover_keeps_the_share_that_is_cut_out ( check& report ) {

	image::picture made;
	stock::list < image::picture > plain;
	int64_t counts [ 256 ] = { };
	stock::random_state dice = stock::random_seeded ( 7, 1 );
	int64_t needles = 0;

	made.create ( 128, 128, image::layout::RGBA8 );
	made.srgb = true;

	for ( int32_t y = 0; y < 128; y++ )
		for ( int32_t x = 0; x < 128; x++ )
			made.row ( y ) [ x * 4 + 3 ] = static_cast < uint8_t > ( stock::random_below ( dice, 100 ) );

	for ( int32_t i = 0; i < 260; i++ ) {

		int32_t from = stock::random_below ( dice, 128 );
		int32_t down = stock::random_below ( dice, 128 );
		int32_t lean = stock::random_below ( dice, 3 ) - 1;

		for ( int32_t k = 0; k < 18; k++ )
			made.row ( ( down + k ) & 127 ) [ ( ( from + k * lean / 2 ) & 127 ) * 4 + 3 ] = static_cast < uint8_t > ( 150 + stock::random_below ( dice, 106 ) );

	}

	image::mip_alphas ( made, counts );

	for ( int32_t i = 128; i < 256; i++ )
		needles += counts [ i ];

	if ( !report.expect ( image::mip_chain ( made, image::filter::BOX, plain ), "a picture of thin needles has smaller sizes" ) )
		return;

	stock::list < image::picture > kept = plain;

	image::mip_cover ( kept, 0.5f );

	for ( int32_t l = 0; l < 4; l++ ) {

		int64_t before = 0;
		int64_t after = 0;
		int64_t whole = static_cast < int64_t > ( kept [ l ].width ) * kept [ l ].height;

		image::mip_alphas ( plain [ l ], counts );

		for ( int32_t i = 128; i < 256; i++ )
			before += counts [ i ];

		image::mip_alphas ( kept [ l ], counts );

		for ( int32_t i = 128; i < 256; i++ )
			after += counts [ i ];

		report.expect ( stock::abs ( static_cast < float > ( after ) / static_cast < float > ( whole ) - static_cast < float > ( needles ) / 16384.0f ) < 0.06f, stock::writer ( ).add ( "at " ).number ( kept [ l ].width ).add ( " wide " ).number ( after * 100 / whole ).add ( "% stays of the " ).number ( needles * 100 / 16384 ).add ( "% that is needles, and without care " ).number ( before * 100 / whole ).add ( "%" ).take ( ).get ( ) );

	}

	image::picture full;
	stock::list < image::picture > solid;

	full.create ( 16, 16, image::layout::RGBA8 );

	for ( int32_t i = 0; i < 16 * 16; i++ )
		full.pixels [ i * 4 + 3 ] = 200;

	image::mip_chain ( full, image::filter::BOX, solid );
	image::mip_cover ( solid, 0.5f );
	report.expect ( solid [ 2 ].row ( 0 ) [ 3 ] == 200, "a picture with nothing cut out is left alone" );

}

void tests::mip_chain_halves_down_to_one_pixel ( check& report ) {

	report.same ( image::mip_count ( 8, 4 ), 4, "levels of an 8 by 4 picture" );
	report.same ( image::mip_count ( 5, 3 ), 3, "levels of a 5 by 3 picture" );
	report.same ( image::mip_count ( 1, 1 ), 1, "one pixel has one level" );
	report.same ( image::mip_count ( 1, 1024 ), 11, "levels follow the longer side" );

	float values [ 16 ];
	double total = 0.0;

	for ( int32_t i = 0; i < 16; i++ ) {

		values [ i ] = static_cast < float > ( ( i * 7 ) % 16 ) / 16.0f;
		total += values [ i ];

	}

	image::picture made;
	stock::list < image::picture > levels;

	picture_fill_gray ( made, 4, 4, image::layout::GRAY32F, values );
	made.srgb = false;
	report.expect ( image::mip_chain ( made, image::filter::BOX, levels ) && levels.count ( ) == 3, "a 4 by 4 picture has three levels" );

	if ( levels.count ( ) == 3 ) {

		report.expect ( levels [ 0 ].same ( made ), "the first level is the picture" );
		report.expect ( levels [ 1 ].width == 2 && levels [ 1 ].height == 2 && levels [ 2 ].width == 1 && levels [ 2 ].height == 1, "each level halves" );
		report.close ( picture_gray_at ( levels [ 1 ], 1, 0 ), ( values [ 2 ] + values [ 3 ] + values [ 6 ] + values [ 7 ] ) / 4.0, 1.0e-6, "a level averages the one above" );
		report.close ( picture_gray_at ( levels [ 2 ], 0, 0 ), total / 16.0, 1.0e-6, "the last level is the average of everything" );
		report.expect ( !levels [ 2 ].srgb && levels [ 2 ].form == image::layout::GRAY32F, "levels keep the layout and flags" );

	}

	image::picture odd;

	odd.create ( 5, 3, image::layout::RGBA8 );
	stock::bytes_fill ( odd.pixels, 200, odd.bytes ( ) );
	report.expect ( image::mip_chain ( odd, image::filter::BICUBIC, levels ) && levels.count ( ) == 3, "a 5 by 3 picture has three levels" );

	if ( levels.count ( ) == 3 ) {

		report.expect ( levels [ 1 ].width == 2 && levels [ 1 ].height == 1 && levels [ 2 ].width == 1 && levels [ 2 ].height == 1, "odd sides round down and stop at one" );
		report.expect ( levels [ 2 ].pixels [ 0 ] == 200 && levels [ 2 ].pixels [ 3 ] == 200, "a flat picture stays flat down the chain" );

	}

	image::picture strip;

	strip.create ( 8, 1, image::layout::GRAY8 );
	report.expect ( image::mip_chain ( strip, image::filter::BOX, levels ) && levels.count ( ) == 4 && levels [ 3 ].width == 1, "a strip shrinks along its long side" );
	report.expect ( !image::mip_chain ( image::picture ( ), image::filter::BOX, levels ) && levels.empty ( ), "an empty picture has no chain" );

}

void tests::picture_tests ( suite& into ) {

	into.add ( "curve_functions_match_known_values", curve_functions_match_known_values );
	into.add ( "srgb_transfer_is_the_exact_curve", srgb_transfer_is_the_exact_curve );
	into.add ( "picture_layouts_describe_their_pixels", picture_layouts_describe_their_pixels );
	into.add ( "picture_copies_moves_and_compares", picture_copies_moves_and_compares );
	into.add ( "picture_converts_between_layouts", picture_converts_between_layouts );
	into.add ( "picture_gray_comes_from_linear_light", picture_gray_comes_from_linear_light );
	into.add ( "picture_changes_between_srgb_and_linear", picture_changes_between_srgb_and_linear );
	into.add ( "alpha_premultiplies_in_linear_light", alpha_premultiplies_in_linear_light );
	into.add ( "pictures_flip_and_rotate", pictures_flip_and_rotate );
	into.add ( "pictures_crop_paste_and_pad", pictures_crop_paste_and_pad );
	into.add ( "resize_box_averages_in_linear_light", resize_box_averages_in_linear_light );
	into.add ( "resize_filters_weigh_like_their_kernels", resize_filters_weigh_like_their_kernels );
	into.add ( "resize_keeps_flat_and_same_size_pictures", resize_keeps_flat_and_same_size_pictures );
	into.add ( "mip_chain_halves_down_to_one_pixel", mip_chain_halves_down_to_one_pixel );
	into.add ( "mip_spread_gives_clear_pixels_the_color_beside_them", mip_spread_gives_clear_pixels_the_color_beside_them );
	into.add ( "mip_cover_keeps_the_share_that_is_cut_out", mip_cover_keeps_the_share_that_is_cut_out );

}