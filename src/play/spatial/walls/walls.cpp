#include "play/spatial/walls/walls.h"
#include "play/bodies/bodies.h"
#include "play/spatial/air/air.h"
#include "physics/collision/casting/casting.h"
#include "physics/dynamics/bodies/bodies.h"
#include "physics/dynamics/space/space.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"

play::walls::~walls ( ) {

	stock::destroy ( space );

}

void play::walls_follow ( walls& state, double seconds ) {

	state.age += seconds;
	state.ready = state.ready && state.age < WALLS_EVERY;

}

void play::walls_need ( walls& state, world::world& in ) {

	if ( !state.ready )
		walls_build ( state, in );

}

void play::walls_build ( walls& state, world::world& in ) {

	stock::list < uint8_t > resting;

	stock::destroy ( state.space );
	state.space = stock::create < physics::space > ( stock::memory_tag::SOUND );
	state.densities.clear ( );
	state.kinds.clear ( );
	bodies_build ( in, false, *state.space, state.owners, resting );

	for ( world::entity one : state.owners ) {

		const uint8_t* cell = in.types.surface_3d >= 0 ? world::world_read ( in, one, in.types.surface_3d ) : nullptr;
		lathe::surface_3d surface;

		if ( cell )
			stock::bytes_copy ( &surface, cell, sizeof ( surface ) );

		state.kinds.push ( surface.kind );
		state.densities.push ( surface.density > 0.0f ? surface.density : walls_density ( surface.kind ) );

	}

	state.age = 0.0;
	state.ready = true;

}

float play::walls_density ( uint32_t kind ) {

	switch ( kind ) {

		case lathe::SURFACE_BRICK:

			return 1800.0f;

		case lathe::SURFACE_WOOD:

			return 600.0f;

		case lathe::SURFACE_PLASTER:

			return 800.0f;

		case lathe::SURFACE_GLASS:

			return 2500.0f;

		case lathe::SURFACE_METAL:

			return 7800.0f;

		case lathe::SURFACE_EARTH:

			return 1600.0f;

		case lathe::SURFACE_WATER:

			return 1000.0f;

		case lathe::SURFACE_CLOTH:

			return 100.0f;

		default:

			return 2400.0f;

	}

}

float play::walls_loss ( float density, float thickness, float frequency ) {

	float weight = stock::max ( density * thickness, 0.001f );

	return stock::max ( 20.0f * stock::log10 ( weight * frequency ) - WALLS_MASS_CONSTANT, 0.0f );

}

void play::walls_crossed ( const walls& state, stock::vector3 from, stock::vector3 to, world::entity skip, stock::list < wall_crossing >& out ) {

	stock::list < int32_t > found;
	stock::vector3 way = to - from;

	out.clear ( );
	physics::tree_ray ( state.space->broad, from, way, 1.0f, found );

	for ( int32_t index : found ) {

		const physics::body& one = state.space->bodies [ index ];

		if ( !one.has_shape || one.collider.sensor || state.owners [ index ] == skip )
			continue;

		const physics::hull* solid = physics::space_hull_of ( *state.space, one.collider );
		physics::pose at = physics::bodies_shape_pose ( one );
		physics::ray_hit near;
		physics::ray_hit far;

		if ( !physics::casting_ray ( one.collider, solid, at, from, way, near ) || !physics::casting_ray ( one.collider, solid, at, to, -way, far ) )
			continue;

		wall_crossing crossed;

		crossed.body = index;
		crossed.enter = near.fraction;
		crossed.leave = 1.0f - far.fraction;
		out.push ( crossed );

	}

}

bool play::walls_clear ( const walls& state, stock::vector3 from, stock::vector3 to, world::entity skip, world::entity also ) {

	stock::list < int32_t > found;
	stock::vector3 way = to - from;

	physics::tree_ray ( state.space->broad, from, way, 1.0f, found );

	for ( int32_t index : found ) {

		const physics::body& one = state.space->bodies [ index ];
		physics::ray_hit hit;

		if ( one.has_shape && !one.collider.sensor && !( state.owners [ index ] == skip ) && !( state.owners [ index ] == also ) && physics::casting_ray ( one.collider, physics::space_hull_of ( *state.space, one.collider ), physics::bodies_shape_pose ( one ), from, way, hit ) )
			return false;

	}

	return true;

}

world::entity play::walls_holding ( const walls& state, stock::vector3 point, world::entity skip ) {

	stock::list < int32_t > found;
	physics::bounds here = { point, point };

	physics::tree_query ( state.space->broad, here, found );

	for ( int32_t index : found ) {

		const physics::body& one = state.space->bodies [ index ];

		if ( one.has_shape && !one.collider.sensor && !( state.owners [ index ] == skip ) && physics::casting_closest ( one.collider, physics::space_hull_of ( *state.space, one.collider ), physics::bodies_shape_pose ( one ), point ).inside )
			return state.owners [ index ];

	}

	return world::entity ( );

}

void play::walls_muffle ( const walls& state, const stock::vector3d& from, const stock::vector3d& to, world::entity skip, float amount, sound::band_levels& levels ) {

	stock::vector3 start = { static_cast < float > ( from.x ), static_cast < float > ( from.y ), static_cast < float > ( from.z ) };
	stock::vector3 end = { static_cast < float > ( to.x ), static_cast < float > ( to.y ), static_cast < float > ( to.z ) };
	stock::vector3 way = end - start;
	float distance = stock::length ( way );

	if ( distance < 0.001f )
		return;

	stock::vector3 along = way * ( 1.0f / distance );
	stock::vector3 across = stock::normalize ( stock::cross ( along, stock::abs ( along.y ) < 0.9f ? stock::vector3 { 0.0f, 1.0f, 0.0f } : stock::vector3 { 1.0f, 0.0f, 0.0f } ) );
	stock::vector3 upward = stock::cross ( across, along );
	const stock::vector3 shifts [ WALLS_RAYS ] = { { }, across * WALLS_SPREAD, across * -WALLS_SPREAD, upward * WALLS_SPREAD, upward * -WALLS_SPREAD };
	stock::list < wall_crossing > crossed;
	float power [ BANDS_COUNT ] = { };
	int32_t rays = 0;

	for ( const stock::vector3& shift : shifts ) {

		if ( rays > 0 && ( !walls_clear ( state, start, start + shift, skip ) || !walls_clear ( state, end, end + shift, skip ) ) )
			continue;

		walls_crossed ( state, start + shift, end + shift, skip, crossed );
		rays++;

		for ( int32_t b = 0; b < BANDS_COUNT; b++ ) {

			float lost = 0.0f;

			for ( const wall_crossing& one : crossed )
				lost += walls_loss ( state.densities [ one.body ], ( one.leave - one.enter ) * distance, static_cast < float > ( sound::bands_middle ( b ) ) );

			power [ b ] += stock::pow ( 10.0f, stock::min ( lost * amount, WALLS_LOSS_MOST ) * -0.1f );

		}

	}

	for ( int32_t b = 0; b < BANDS_COUNT; b++ )
		levels.of [ b ] *= stock::sqrt ( power [ b ] / static_cast < float > ( rays ) );

}