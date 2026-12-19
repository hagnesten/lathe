#include "workshop/picking/picking.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/exponential/exponential.h"
#include "stock/strings/writer/writer.h"

void workshop::picking_to_rgb ( float hue, float saturation, float value, float* rgb ) {

	float h = ( hue - stock::floor ( hue ) ) * 6.0f;
	int32_t sector = stock::clamp ( static_cast < int32_t > ( h ), 0, 5 );
	float f = h - static_cast < float > ( sector );
	float p = value * ( 1.0f - saturation );
	float q = value * ( 1.0f - saturation * f );
	float t = value * ( 1.0f - saturation * ( 1.0f - f ) );
	float table [ 6 ] [ 3 ] = { { value, t, p }, { q, value, p }, { p, value, t }, { p, q, value }, { t, p, value }, { value, p, q } };

	for ( int32_t i = 0; i < 3; i++ )
		rgb [ i ] = table [ sector ] [ i ];

}

void workshop::picking_from_rgb ( const float* rgb, color_picking& into ) {

	float r = stock::clamp ( rgb [ 0 ], 0.0f, 1.0f );
	float g = stock::clamp ( rgb [ 1 ], 0.0f, 1.0f );
	float b = stock::clamp ( rgb [ 2 ], 0.0f, 1.0f );
	float most = stock::max ( r, stock::max ( g, b ) );
	float least = stock::min ( r, stock::min ( g, b ) );
	float spread = most - least;

	into.value = most;
	into.saturation = most > 0.0f ? spread / most : 0.0f;

	if ( spread <= 0.0f )
		return;

	float hue = 0.0f;

	if ( most == r )
		hue = ( g - b ) / spread;
	else if ( most == g )
		hue = 2.0f + ( b - r ) / spread;
	else
		hue = 4.0f + ( r - g ) / spread;

	hue /= 6.0f;
	into.hue = hue < 0.0f ? hue + 1.0f : hue;

}

void workshop::picking_from_rgba ( const double* rgba, color_picking& into ) {

	float most = static_cast < float > ( stock::max ( rgba [ 0 ], stock::max ( rgba [ 1 ], rgba [ 2 ] ) ) );
	float stops = most > 1.0f ? stock::min ( stock::log2 ( most ), PICKING_STOPS_MOST ) : 0.0f;
	float scale = stock::exp2 ( stops );
	float rgb [ 3 ] = { };

	for ( int32_t i = 0; i < 3; i++ )
		rgb [ i ] = static_cast < float > ( rgba [ i ] ) / scale;

	picking_from_rgb ( rgb, into );
	into.intensity = stops;
	into.alpha = stock::clamp ( static_cast < float > ( rgba [ 3 ] ), 0.0f, 1.0f );

}

void workshop::picking_to_rgba ( const color_picking& from, double* rgba ) {

	float rgb [ 3 ] = { };
	double scale = stock::exp2 ( static_cast < double > ( stock::clamp ( from.intensity, 0.0f, PICKING_STOPS_MOST ) ) );

	picking_to_rgb ( from.hue, from.saturation, from.value, rgb );

	for ( int32_t i = 0; i < 3; i++ )
		rgba [ i ] = stock::round ( static_cast < double > ( rgb [ i ] ) * scale * 10000.0 ) / 10000.0;

	rgba [ 3 ] = stock::round ( static_cast < double > ( from.alpha ) * 10000.0 ) / 10000.0;

}

void workshop::picking_keep ( color_picking& state, const double* rgba ) {

	for ( int32_t i = 0; i < 4; i++ )
		state.kept [ i ] = rgba [ i ];

}

bool workshop::picking_kept ( const color_picking& state, const double* rgba ) {

	for ( int32_t i = 0; i < 4; i++ )
		if ( stock::abs ( state.kept [ i ] - rgba [ i ] ) > 0.00005 )
			return false;

	return true;

}

stock::text workshop::picking_hex ( const double* rgba ) {

	stock::writer out;

	out.letter ( '#' );

	for ( int32_t i = 0; i < 4; i++ )
		out.hex ( static_cast < uint64_t > ( stock::clamp ( static_cast < int32_t > ( stock::round ( rgba [ i ] * 255.0 ) ), 0, 255 ) ), 2 );

	return stock::text ( out.get ( ), out.size ( ) );

}

bool workshop::picking_read_hex ( const stock::text& typed, double* rgba ) {

	int32_t from = typed.starts ( "#" ) ? 1 : 0;
	int32_t digits = typed.size ( ) - from;
	int32_t values [ 4 ] = { 0, 0, 0, 255 };

	if ( digits != 6 && digits != 8 )
		return false;

	for ( int32_t i = 0; i < digits; i++ ) {

		char letter = typed [ from + i ];
		int32_t value = letter >= '0' && letter <= '9' ? letter - '0' : letter >= 'a' && letter <= 'f' ? letter - 'a' + 10 : letter >= 'A' && letter <= 'F' ? letter - 'A' + 10 : -1;

		if ( value < 0 )
			return false;

		if ( i % 2 == 0 )
			values [ i / 2 ] = value * 16;
		else
			values [ i / 2 ] += value;

	}

	for ( int32_t i = 0; i < 4; i++ )
		rgba [ i ] = static_cast < double > ( values [ i ] ) / 255.0;

	return true;

}