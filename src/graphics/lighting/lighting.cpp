#include "graphics/lighting/lighting.h"
#include "stock/math/scalar/scalar.h"

bool graphics::lighting_falloff ( int32_t side, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba ) {

	width = LIGHTING_FALLOFF_SIDE;
	height = LIGHTING_FALLOFF_SIDE;
	rgba.fill ( width * height * 4, 0 );

	float half = static_cast < float > ( LIGHTING_FALLOFF_SIDE ) * 0.5f;

	for ( int32_t y = 0; y < height; y++ ) {

		for ( int32_t x = 0; x < width; x++ ) {

			float dx = ( static_cast < float > ( x ) + 0.5f - half ) / half;
			float dy = ( static_cast < float > ( y ) + 0.5f - half ) / half;
			float strength = lighting_strength ( stock::sqrt ( dx * dx + dy * dy ), 1.0f );
			uint8_t value = static_cast < uint8_t > ( stock::clamp ( strength * 255.0f + 0.5f, 0.0f, 255.0f ) );
			uint8_t* at = rgba.data ( ) + ( y * width + x ) * 4;

			at [ 0 ] = value;
			at [ 1 ] = value;
			at [ 2 ] = value;
			at [ 3 ] = value;

		}

	}

	return side >= 0;

}

float graphics::lighting_strength ( float distance, float radius ) {

	if ( !( radius > 0.0f ) || distance >= radius )
		return 0.0f;

	float share = 1.0f - distance / radius;

	return share * share * ( 3.0f - 2.0f * share );

}