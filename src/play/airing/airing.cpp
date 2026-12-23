#include "play/airing/airing.h"
#include "play/drawing/drawing.h"
#include "world/cells/cells.h"
#include "stock/math/scalar/scalar.h"

void play::airing_apply ( world::world& in, world::entity sky, graphics::mesh_light& out ) {

	lathe::atmosphere_3d air;
	lathe::sky_3d colors;

	out.air.on = out.sky && world::cells_read ( in, sky, in.types.atmosphere_3d, air ) && world::cells_read ( in, sky, in.types.sky_3d, colors );

	stock::vector3 toward = stock::normalize ( stock::vector3 { -out.sun [ 0 ], -out.sun [ 1 ], -out.sun [ 2 ] } );

	if ( !out.air.on ) {

		for ( int32_t i = 0; i < 3 && out.night.on; i++ )
			out.sun_color [ i ] *= graphics::air_sun_shown ( AIRING_LEAST, toward.y );

		return;

	}

	float bright = stock::clamp ( colors.intensity, 0.0f, 64.0f );

	out.air.of.blue = stock::clamp ( air.blue, 0.0f, 10.0f );
	out.air.of.haze = stock::clamp ( air.haze, 0.0f, 100.0f );
	out.air.of.ozone = stock::clamp ( air.ozone, 0.0f, 10.0f );
	out.air.height = stock::clamp ( ( air.height + static_cast < float > ( out.origin [ 1 ] ) ) * 0.001f, AIRING_LEAST, AIRING_MOST );
	drawing_sky_color ( colors.ground, 1.0f, out.air.of.ground );
	out.sky_intensity = 1.0f;
	out.sky_turn = 0.0f;

	float shown = air.tint || out.night.on ? graphics::air_sun_shown ( out.air.height, toward.y ) : 1.0f;
	stock::vector3 through = air.tint ? graphics::air_through ( out.air.of, out.air.height, toward.y ) : stock::vector3 { 1.0f, 1.0f, 1.0f };
	const float left [ 3 ] = { through.x, through.y, through.z };

	for ( int32_t i = 0; i < 3; i++ ) {

		out.air.sun [ i ] = out.sun_color [ i ] * bright;
		out.sun_color [ i ] *= left [ i ] * shown;

	}

}