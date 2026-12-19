#include "image/blending/blending.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

const char* image::blending_name ( blend_mode mode ) {

	const char* names [ BLENDING_MODES ] = { "normal", "multiply", "screen", "overlay", "darken", "lighten", "color dodge", "color burn", "hard light", "soft light", "difference", "exclusion", "hue", "saturation", "color", "luminosity", "addition", "subtract", "divide", "linear burn", "darker color", "lighter color", "vivid light", "linear light", "pin light", "hard mix", "dissolve", "pass through" };
	int32_t at = static_cast < int32_t > ( mode );

	return at >= 0 && at < BLENDING_MODES ? names [ at ] : "normal";

}

float image::blending_dodge ( float back, float front ) {

	if ( back <= 0.0f )
		return 0.0f;

	if ( front >= 1.0f )
		return 1.0f;

	return stock::min ( 1.0f, back / ( 1.0f - front ) );

}

float image::blending_burn ( float back, float front ) {

	if ( back >= 1.0f )
		return 1.0f;

	if ( front <= 0.0f )
		return 0.0f;

	return 1.0f - stock::min ( 1.0f, ( 1.0f - back ) / front );

}

float image::blending_channel ( blend_mode mode, float back, float front ) {

	switch ( mode ) {

		case blend_mode::MULTIPLY:
			return back * front;

		case blend_mode::SCREEN:
			return back + front - back * front;

		case blend_mode::OVERLAY:
			return back <= 0.5f ? front * 2.0f * back : front + ( 2.0f * back - 1.0f ) - front * ( 2.0f * back - 1.0f );

		case blend_mode::DARKEN:
			return stock::min ( back, front );

		case blend_mode::LIGHTEN:
			return stock::max ( back, front );

		case blend_mode::COLOR_DODGE:
			return blending_dodge ( back, front );

		case blend_mode::COLOR_BURN:
			return blending_burn ( back, front );

		case blend_mode::HARD_LIGHT:
			return front <= 0.5f ? back * 2.0f * front : back + ( 2.0f * front - 1.0f ) - back * ( 2.0f * front - 1.0f );

		case blend_mode::SOFT_LIGHT: {

			if ( front <= 0.5f )
				return back - ( 1.0f - 2.0f * front ) * back * ( 1.0f - back );

			float deep = back <= 0.25f ? ( ( 16.0f * back - 12.0f ) * back + 4.0f ) * back : stock::sqrt ( back );

			return back + ( 2.0f * front - 1.0f ) * ( deep - back );

		}

		case blend_mode::DIFFERENCE:
			return stock::abs ( back - front );

		case blend_mode::EXCLUSION:
			return back + front - 2.0f * back * front;

		case blend_mode::ADDITION:
			return stock::min ( 1.0f, back + front );

		case blend_mode::SUBTRACT:
			return stock::max ( 0.0f, back - front );

		case blend_mode::DIVIDE:
			return front <= 0.0f ? ( back > 0.0f ? 1.0f : 0.0f ) : stock::min ( 1.0f, back / front );

		case blend_mode::LINEAR_BURN:
			return stock::max ( 0.0f, back + front - 1.0f );

		case blend_mode::VIVID_LIGHT:
			return front <= 0.5f ? blending_burn ( back, 2.0f * front ) : blending_dodge ( back, 2.0f * front - 1.0f );

		case blend_mode::LINEAR_LIGHT:
			return stock::clamp ( back + 2.0f * front - 1.0f, 0.0f, 1.0f );

		case blend_mode::PIN_LIGHT:
			return front <= 0.5f ? stock::min ( back, 2.0f * front ) : stock::max ( back, 2.0f * front - 1.0f );

		case blend_mode::HARD_MIX:
			return back + front >= 1.0f ? 1.0f : 0.0f;

		default:
			return front;

	}

}

float image::blending_lum ( const float* color ) {

	return BLENDING_LUM_RED * color [ 0 ] + BLENDING_LUM_GREEN * color [ 1 ] + BLENDING_LUM_BLUE * color [ 2 ];

}

float image::blending_sat ( const float* color ) {

	return stock::max ( color [ 0 ], stock::max ( color [ 1 ], color [ 2 ] ) ) - stock::min ( color [ 0 ], stock::min ( color [ 1 ], color [ 2 ] ) );

}

void image::blending_clip ( float* color ) {

	float lum = blending_lum ( color );
	float least = stock::min ( color [ 0 ], stock::min ( color [ 1 ], color [ 2 ] ) );
	float most = stock::max ( color [ 0 ], stock::max ( color [ 1 ], color [ 2 ] ) );

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( least < 0.0f && lum - least > 0.0f )
			color [ i ] = lum + ( color [ i ] - lum ) * lum / ( lum - least );

		if ( most > 1.0f && most - lum > 0.0f )
			color [ i ] = lum + ( color [ i ] - lum ) * ( 1.0f - lum ) / ( most - lum );

		color [ i ] = stock::clamp ( color [ i ], 0.0f, 1.0f );

	}

}

void image::blending_set_lum ( const float* color, float lum, float* out ) {

	float change = lum - blending_lum ( color );

	for ( int32_t i = 0; i < 3; i++ )
		out [ i ] = color [ i ] + change;

	blending_clip ( out );

}

void image::blending_set_sat ( const float* color, float sat, float* out ) {

	int32_t most = 0;
	int32_t least = 0;

	for ( int32_t i = 1; i < 3; i++ ) {

		if ( color [ i ] > color [ most ] )
			most = i;

		if ( color [ i ] < color [ least ] )
			least = i;

	}

	if ( most == least ) {

		out [ 0 ] = 0.0f;
		out [ 1 ] = 0.0f;
		out [ 2 ] = 0.0f;

		return;

	}

	int32_t middle = 3 - most - least;
	float span = color [ most ] - color [ least ];

	out [ middle ] = ( color [ middle ] - color [ least ] ) * sat / span;
	out [ most ] = sat;
	out [ least ] = 0.0f;

}

void image::blending_mix ( blend_mode mode, const float* back, const float* front, float* out ) {

	float made [ 3 ] = { 0.0f, 0.0f, 0.0f };

	switch ( mode ) {

		case blend_mode::HUE:
			blending_set_sat ( front, blending_sat ( back ), made );
			blending_set_lum ( made, blending_lum ( back ), out );
			return;

		case blend_mode::SATURATION:
			blending_set_sat ( back, blending_sat ( front ), made );
			blending_set_lum ( made, blending_lum ( back ), out );
			return;

		case blend_mode::COLOR:
			blending_set_lum ( front, blending_lum ( back ), out );
			return;

		case blend_mode::LUMINOSITY:
			blending_set_lum ( back, blending_lum ( front ), out );
			return;

		case blend_mode::DARKER_COLOR:

			for ( int32_t i = 0; i < 3; i++ )
				out [ i ] = blending_lum ( front ) < blending_lum ( back ) ? front [ i ] : back [ i ];

			return;

		case blend_mode::LIGHTER_COLOR:

			for ( int32_t i = 0; i < 3; i++ )
				out [ i ] = blending_lum ( front ) > blending_lum ( back ) ? front [ i ] : back [ i ];

			return;

		default:

			for ( int32_t i = 0; i < 3; i++ )
				out [ i ] = blending_channel ( mode, back [ i ], front [ i ] );

			return;

	}

}

uint8_t image::blending_byte ( float value ) {

	float scaled = value * 255.0f + 0.5f;

	if ( !( scaled > 0.0f ) )
		return 0;

	return scaled >= 255.0f ? 255 : static_cast < uint8_t > ( scaled );

}

void image::blending_pixel ( blend_mode mode, uint8_t* back, const uint8_t* front, float opacity ) {

	float alpha_front = static_cast < float > ( front [ 3 ] ) / 255.0f * opacity;

	if ( !( alpha_front > 0.0f ) )
		return;

	float alpha_back = static_cast < float > ( back [ 3 ] ) / 255.0f;
	float under [ 3 ] = { static_cast < float > ( back [ 0 ] ) / 255.0f, static_cast < float > ( back [ 1 ] ) / 255.0f, static_cast < float > ( back [ 2 ] ) / 255.0f };
	float over [ 3 ] = { static_cast < float > ( front [ 0 ] ) / 255.0f, static_cast < float > ( front [ 1 ] ) / 255.0f, static_cast < float > ( front [ 2 ] ) / 255.0f };
	float mixed [ 3 ] = { over [ 0 ], over [ 1 ], over [ 2 ] };

	if ( mode != blend_mode::NORMAL && mode != blend_mode::DISSOLVE && mode != blend_mode::PASS_THROUGH && alpha_back > 0.0f ) {

		float blended [ 3 ] = { 0.0f, 0.0f, 0.0f };

		blending_mix ( mode, under, over, blended );

		for ( int32_t i = 0; i < 3; i++ )
			mixed [ i ] = ( 1.0f - alpha_back ) * over [ i ] + alpha_back * blended [ i ];

	}

	float alpha_out = alpha_front + alpha_back * ( 1.0f - alpha_front );

	for ( int32_t i = 0; i < 3; i++ )
		back [ i ] = blending_byte ( ( alpha_front * mixed [ i ] + alpha_back * ( 1.0f - alpha_front ) * under [ i ] ) / alpha_out );

	back [ 3 ] = blending_byte ( alpha_out );

}

void image::blending_draw ( picture& onto, const picture& from, int32_t x, int32_t y, blend_mode mode, float opacity ) {

	if ( onto.form != layout::RGBA8 || from.form != layout::RGBA8 || onto.empty ( ) || from.empty ( ) || !( opacity > 0.0f ) )
		return;

	int32_t left = stock::max ( 0, x );
	int32_t top = stock::max ( 0, y );
	int64_t right = stock::min < int64_t > ( onto.width, static_cast < int64_t > ( x ) + from.width );
	int64_t bottom = stock::min < int64_t > ( onto.height, static_cast < int64_t > ( y ) + from.height );
	bool plain = mode == blend_mode::NORMAL && opacity >= 1.0f;

	for ( int32_t row = top; row < bottom; row++ ) {

		uint8_t* to = onto.row ( row );
		const uint8_t* given = from.row ( row - y );

		for ( int32_t column = left; column < right; column++ ) {

			uint8_t* back = to + column * 4;
			const uint8_t* front = given + ( column - x ) * 4;

			if ( front [ 3 ] == 0 )
				continue;

			if ( plain && ( front [ 3 ] == 255 || back [ 3 ] == 0 ) ) {

				back [ 0 ] = front [ 0 ];
				back [ 1 ] = front [ 1 ];
				back [ 2 ] = front [ 2 ];
				back [ 3 ] = front [ 3 ];

				continue;

			}

			blending_pixel ( mode, back, front, stock::min ( opacity, 1.0f ) );

		}

	}

}