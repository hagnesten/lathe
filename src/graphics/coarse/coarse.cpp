#include "graphics/coarse/coarse.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

void graphics::coarse_camera ( const coarse_layer& layer, int32_t width, int32_t height, const float* camera, float* out ) {

	const float whole [ 2 ] = { static_cast < float > ( width ), static_cast < float > ( height ) };
	const float part [ 2 ] = { static_cast < float > ( layer.across ) * layer.step, static_cast < float > ( layer.down ) * layer.step };
	const float moved [ 2 ] = { ( whole [ 0 ] - 2.0f * layer.corner [ 0 ] ) / part [ 0 ] - 1.0f, 1.0f - ( whole [ 1 ] - 2.0f * layer.corner [ 1 ] ) / part [ 1 ] };

	for ( int32_t i = 0; i < 16; i++ )
		out [ i ] = camera [ i ];

	for ( int32_t axis = 0; axis < 2; axis++ ) {

		for ( int32_t i = axis; i < 16; i += 4 )
			out [ i ] *= whole [ axis ] / part [ axis ];

		out [ 12 + axis ] += moved [ axis ];

	}

}

void graphics::coarse_clip ( const coarse_layer& layer, const int32_t* clip, int32_t* out ) {

	const int32_t most [ 2 ] = { layer.across, layer.down };

	for ( int32_t axis = 0; axis < 2; axis++ ) {

		float low = ( static_cast < float > ( clip [ axis ] ) - layer.corner [ axis ] ) / layer.step;
		float high = low + static_cast < float > ( clip [ axis + 2 ] ) / layer.step;

		out [ axis ] = stock::clamp ( static_cast < int32_t > ( stock::floor ( low ) ), 0, most [ axis ] );
		out [ axis + 2 ] = stock::clamp ( static_cast < int32_t > ( stock::ceil ( high ) ), 0, most [ axis ] ) - out [ axis ];

	}

}