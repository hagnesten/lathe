#include "play/spatial/walls/walls.h"
#include "play/moving/moving.h"
#include "physics/dynamics/pieces/pieces.h"
#include "physics/dynamics/queries/queries.h"
#include "sdk/lathe/lathe.h"
#include "world/cells/cells.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"

void play::walls_follow ( walls& state, double seconds ) {

	state.age += seconds;
	state.ready = state.ready && state.age < WALLS_EVERY;

}

void play::walls_need ( walls& state, world::world& in ) {

	if ( !state.ready )
		walls_build ( state, in );

}

void play::walls_build ( walls& state, world::world& in ) {

	stock::list < world::entity > told;

	if ( state.own.edition != in.edition )
		state.own.built = false;

	sharing_refresh ( in, state.own );
	probing_rooms ( in, state.own, state.rooms );
	moving_gather ( in, in.types.surface_3d, told );
	state.matters.clear ( );
	state.matters.resize ( in.entities.slots.count ( ) );

	for ( world::entity one : told ) {

		lathe::surface_3d surface;

		world::cells_read ( in, one, in.types.surface_3d, surface );
		state.matters [ static_cast < int32_t > ( one.index ) ] = { surface.kind, surface.density > 0.0f ? surface.density : walls_density ( surface.kind ), SPACE_NONE, true };

	}

	for ( int32_t i = 0; i < state.own.owners.count ( ); i++ ) {

		const physics::body* one = physics::space_body ( state.own.space, i );

		for ( int32_t p = 0; one && p < physics::pieces_count ( state.own.space, *one ); p++ )
			state.matters [ static_cast < int32_t > ( probing_owner ( state.own.owners, i, physics::pieces_at ( state.own.space, *one, p ).source ).index ) ].body = i;

	}

	state.age = 0.0;
	state.ready = true;

}

play::wall_matter play::walls_matter ( const walls& state, int32_t body, uint64_t source ) {

	const world::entity places [ 2 ] = { probing_owner ( state.own.owners, body, source ), state.own.owners [ body ] };

	for ( world::entity one : places )
		if ( one.valid ( ) && state.matters [ static_cast < int32_t > ( one.index ) ].told )
			return state.matters [ static_cast < int32_t > ( one.index ) ];

	return { lathe::SURFACE_STONE, walls_density ( lathe::SURFACE_STONE ) };

}

int32_t play::walls_body ( const walls& state, world::entity one ) {

	int32_t body = sharing_find ( state.own, one );

	if ( body != SPACE_NONE || !one.valid ( ) || static_cast < int32_t > ( one.index ) >= state.matters.count ( ) )
		return body;

	return state.matters [ static_cast < int32_t > ( one.index ) ].body;

}

stock::vector3 play::walls_into ( const probing_room& room, stock::vector3 point ) {

	if ( !room.one.valid ( ) )
		return point;

	return stock::rotate ( stock::conjugate ( room.turn ), stock::relative ( stock::precise ( point ), room.place ) );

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

	stock::list < physics::query_passage > found;
	physics::query_filter filter;

	filter.skip = walls_body ( state, skip );
	out.clear ( );

	for ( const probing_room& room : state.rooms ) {

		if ( room.apart )
			continue;

		filter.frame = room.frame;
		physics::queries_through ( state.own.space, walls_into ( room, from ), walls_into ( room, to ), filter, found );

		for ( const physics::query_passage& one : found )
			if ( one.enters && one.leaves )
				out.push ( { walls_matter ( state, one.body, one.source ).density, one.enter, one.leave } );

	}

}

bool play::walls_ray ( const walls& state, stock::vector3 from, stock::vector3 to, world::entity skip, world::entity also, wall_met& out ) {

	physics::query_filter filter;
	bool met = false;

	filter.skip = walls_body ( state, skip );
	filter.skip_too = walls_body ( state, also );

	for ( const probing_room& room : state.rooms ) {

		physics::query_hit found;

		filter.frame = room.frame;

		if ( room.apart || !physics::queries_ray ( state.own.space, walls_into ( room, from ), walls_into ( room, to ), filter, found ) || ( met && found.fraction >= out.fraction ) )
			continue;

		out.kind = walls_matter ( state, found.body, found.source ).kind;
		out.fraction = found.fraction;
		out.point = room.one.valid ( ) ? stock::rough ( stock::offset ( room.place, stock::rotate ( room.turn, found.point ) ) ) : found.point;
		out.normal = room.one.valid ( ) ? stock::rotate ( room.turn, found.normal ) : found.normal;
		met = true;

	}

	return met;

}

bool play::walls_clear ( const walls& state, stock::vector3 from, stock::vector3 to, world::entity skip, world::entity also ) {

	wall_met met;

	return !walls_ray ( state, from, to, skip, also, met );

}

world::entity play::walls_holding ( const walls& state, stock::vector3 point, world::entity skip ) {

	stock::list < int32_t > found;
	physics::query_filter filter;
	physics::shape spot;

	spot.kind = physics::shape_kind::SPHERE;
	spot.radius = WALLS_POINT;
	filter.skip = walls_body ( state, skip );

	for ( const probing_room& room : state.rooms ) {

		physics::pose at;

		at.position = walls_into ( room, point );
		filter.frame = room.frame;

		if ( !room.apart && physics::queries_overlap ( state.own.space, spot, nullptr, at, filter, found ) > 0 )
			return state.own.owners [ found [ 0 ] ];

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
				lost += walls_loss ( one.density, ( one.leave - one.enter ) * distance, static_cast < float > ( sound::bands_middle ( b ) ) );

			power [ b ] += stock::pow ( 10.0f, stock::min ( lost * amount, WALLS_LOSS_MOST ) * -0.1f );

		}

	}

	for ( int32_t b = 0; b < BANDS_COUNT; b++ )
		levels.of [ b ] *= stock::sqrt ( power [ b ] / static_cast < float > ( rays ) );

}