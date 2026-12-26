#include "workshop/grounding/grounding.h"
#include "play/ground_looks/ground_looks.h"
#include "play/sculpting/sculpting.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "world/lines/lines.h"
#include "world/scenes/scenes.h"

void workshop::grounding_plots ( const world::world& in, uint32_t scene, stock::list < ground_plot >& out ) {

	out.clear ( );

	if ( in.types.heights_3d < 0 )
		return;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		ground_plot plot;

		if ( !one.valid ( ) || !world::world_has ( in, one, in.types.heights_3d ) || !world::scene_within ( in, one, scene ) )
			continue;

		if ( !play::ground_looks_place ( in, one, plot.placed, plot.size, plot.relief ) || !plot.relief.get ( ) || plot.size.x <= 0.0f || plot.size.z <= 0.0f )
			continue;

		plot.one = one;
		out.push ( stock::move ( plot ) );

	}

}

bool workshop::grounding_height ( const stock::list < ground_plot >& plots, double x, double z, double& height, stock::vector3& normal ) {

	bool found = false;

	for ( const ground_plot& plot : plots ) {

		stock::quaternion back = stock::conjugate ( plot.placed.rotation );
		stock::vector3 spot = stock::rotate ( back, stock::relative ( { x, plot.placed.position.y, z }, plot.placed.position ) );

		if ( stock::abs ( spot.x ) > plot.size.x * 0.5f || stock::abs ( spot.z ) > plot.size.z * 0.5f )
			continue;

		const play::forming_relief& relief = *plot.relief.get ( );
		float step = stock::max ( plot.size.x / static_cast < float > ( stock::max ( relief.columns, 1 ) ), 0.05f );
		float here = play::sculpting_height ( relief, plot.size, spot.x, spot.z );
		float left = play::sculpting_height ( relief, plot.size, spot.x - step, spot.z );
		float right = play::sculpting_height ( relief, plot.size, spot.x + step, spot.z );
		float far = play::sculpting_height ( relief, plot.size, spot.x, spot.z - step );
		float near = play::sculpting_height ( relief, plot.size, spot.x, spot.z + step );
		double top = plot.placed.position.y + static_cast < double > ( stock::rotate ( plot.placed.rotation, { spot.x, here, spot.z } ).y );

		if ( found && top <= height )
			continue;

		height = top;
		normal = stock::normalize ( stock::rotate ( plot.placed.rotation, stock::normalize ( stock::vector3 { left - right, step * 2.0f, far - near } ) ) );
		found = true;

	}

	return found;

}

bool workshop::grounding_ray ( const stock::list < ground_plot >& plots, const double* from, stock::vector3 toward, float& distance ) {

	bool found = false;

	for ( const ground_plot& plot : plots ) {

		stock::quaternion back = stock::conjugate ( plot.placed.rotation );
		float hit = 0.0f;

		if ( !play::sculpting_ray ( *plot.relief.get ( ), plot.size, stock::rotate ( back, stock::relative ( { from [ 0 ], from [ 1 ], from [ 2 ] }, plot.placed.position ) ), stock::rotate ( back, toward ), hit ) || ( found && hit >= distance ) )
			continue;

		distance = hit;
		found = true;

	}

	return found;

}

stock::vector3d workshop::grounding_out ( const world::placed_transform& placed, stock::vector3 point ) {

	stock::vector3 turned = stock::rotate ( placed.rotation, point * placed.scale );

	return { placed.position.x + static_cast < double > ( turned.x ), placed.position.y + static_cast < double > ( turned.y ), placed.position.z + static_cast < double > ( turned.z ) };

}

stock::vector3 workshop::grounding_into ( const world::placed_transform& placed, const stock::vector3d& point ) {

	stock::vector3 spot = stock::rotate ( stock::conjugate ( placed.rotation ), stock::relative ( point, placed.position ) );

	return { placed.scale.x != 0.0f ? spot.x / placed.scale.x : 0.0f, placed.scale.y != 0.0f ? spot.y / placed.scale.y : 0.0f, placed.scale.z != 0.0f ? spot.z / placed.scale.z : 0.0f };

}