#include "models/painting/painting.h"
#include "image/transfer/transfer.h"
#include "stock/essentials/basics/basics.h"

bool models::painting_same ( const painting_ink& a, const painting_ink& b ) {

	return a.parts [ 0 ] == b.parts [ 0 ] && a.parts [ 1 ] == b.parts [ 1 ] && a.parts [ 2 ] == b.parts [ 2 ] && a.parts [ 3 ] == b.parts [ 3 ];

}

stock::vector4 models::painting_light ( const float* shown, int32_t width ) {

	float light [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

	for ( int32_t k = 0; k < width && k < 4; k++ ) {

		float held = shown [ k ] >= 0.0f ? stock::min ( shown [ k ], 1.0f ) : 0.0f;

		light [ k ] = k == 3 ? held : static_cast < float > ( image::srgb_to_linear ( static_cast < double > ( held ) ) );

	}

	return { light [ 0 ], light [ 1 ], light [ 2 ], light [ 3 ] };

}

bool models::painting_apply ( model& made, const stock::list < painting_ink >& inks, const stock::list < int32_t >& point_of ) {

	bool one_ink = true;
	float light [ PAINTING_TONES ];

	if ( made.indices.empty ( ) || inks.empty ( ) || point_of.count ( ) != made.vertices.count ( ) )
		return false;

	for ( int32_t i = 0; i < PAINTING_TONES; i++ )
		light [ i ] = static_cast < float > ( image::srgb_to_linear ( static_cast < double > ( i ) / 255.0 ) );

	const painting_ink& first = inks [ point_of [ static_cast < int32_t > ( made.indices [ 0 ] ) ] ];

	for ( uint32_t index : made.indices )
		one_ink = one_ink && painting_same ( first, inks [ point_of [ static_cast < int32_t > ( index ) ] ] );

	for ( model_part& part : made.parts )
		for ( int32_t k = 0; k < 4; k++ )
			part.color [ k ] = !one_ink ? 1.0f : k == 3 ? static_cast < float > ( first.parts [ k ] ) / 255.0f : light [ first.parts [ k ] ];

	for ( int32_t v = 0; !one_ink && v < made.vertices.count ( ); v++ ) {

		const painting_ink& ink = inks [ point_of [ v ] ];

		for ( int32_t k = 0; k < 4; k++ )
			made.vertices [ v ].tint [ k ] = model_tint ( k == 3 ? static_cast < float > ( ink.parts [ k ] ) / 255.0f : light [ ink.parts [ k ] ] );

	}

	return true;

}