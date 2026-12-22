#include "play/spatial/falloff/falloff.h"
#include "world/curves/curves.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"

float play::falloff_level ( const lathe::sound_3d& one, float distance ) {

	float near = stock::max ( one.near, FALLOFF_NEAR_LEAST );
	float far = stock::max ( one.far, near * 1.01f );
	float share = near / stock::max ( distance, near );

	if ( distance >= far )
		return 0.0f;

	switch ( one.falloff ) {

		case lathe::SOUND_LINEAR:

			return distance <= near ? 1.0f : ( far - distance ) / ( far - near );

		case lathe::SOUND_SQUARE:

			return share * share * falloff_edge ( distance, far );

		case lathe::SOUND_CURVE: {

			world::curve drawn;

			world::curve_read ( reinterpret_cast < const uint8_t* > ( &one.levels ), drawn );

			return stock::clamp ( world::curve_sample ( drawn, distance / far ), 0.0f, 4.0f );

		}

		default:

			return share * falloff_edge ( distance, far );

	}

}

float play::falloff_edge ( float distance, float far ) {

	return stock::min ( ( far - distance ) / ( far * ( 1.0f - FALLOFF_FADE_FROM ) ), 1.0f );

}

float play::falloff_cone ( const lathe::sound_3d& one, stock::vector3 facing, stock::vector3 toward_listener ) {

	if ( one.cone_inner >= 360.0f )
		return 1.0f;

	double across = static_cast < double > ( stock::length ( stock::cross ( facing, toward_listener ) ) );
	double along = static_cast < double > ( stock::dot ( facing, toward_listener ) );
	float wide = static_cast < float > ( stock::atan2 ( across, along ) * 360.0 / stock::pi );
	float inner = stock::max ( one.cone_inner, 0.0f );
	float outer = stock::max ( one.cone_outer, inner );

	if ( wide <= inner )
		return 1.0f;

	if ( wide >= outer )
		return stock::saturate ( one.cone_level );

	return stock::lerp ( 1.0f, stock::saturate ( one.cone_level ), ( wide - inner ) / ( outer - inner ) );

}