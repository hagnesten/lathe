#include "play/moving_lines/moving_lines.h"
#include "play/moving/moving.h"
#include "play/bodies/bodies.h"
#include "play/enclosing/enclosing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

bool play::moving_lines ( world::world& in, world::entity one, stock::list < stock::vector3d >& out ) {

	out.clear ( );

	if ( world::world_has ( in, one, in.types.walker ) )
		moving_lines_walker ( in, one, out );

	if ( world::world_has ( in, one, in.types.thrown ) )
		moving_lines_thrown ( in, one, out );

	enclosing_lines ( in, enclosing_of ( in, one ), 0, out );

	return !out.empty ( );

}

void play::moving_lines_walker ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out ) {

	lathe::walker who;
	moving_place at = moving_read ( in, one );
	physics::pose middle;

	stock::bytes_copy ( &who, world::world_read ( in, one, in.types.walker ), sizeof ( who ) );

	float tall = who.crouched ? who.crouch_height : who.height;
	float half = stock::max ( tall * 0.5f - who.radius, 0.0f );

	middle.position.y = half + who.radius;
	bodies_capsule ( middle, who.radius, half, at.flat, at.position, out );

	if ( !who.grounded )
		return;

	physics::pose feet;
	stock::vector3 ground = { who.ground.x, who.ground.y, who.ground.z };

	bodies_segment ( feet, { }, ground * who.radius, at.position, out );

}

void play::moving_lines_thrown ( world::world& in, world::entity one, stock::list < stock::vector3d >& out ) {

	lathe::thrown what;
	moving_place at = moving_read ( in, one );
	physics::fly_settings how;
	physics::fly_state state;
	physics::pose level;
	stock::list < physics::fly_event > met;

	stock::bytes_copy ( &what, world::world_read ( in, one, in.types.thrown ), sizeof ( what ) );

	shared_reading shared ( in, at.flat );

	moving_flight ( in, shared.of, one, what, at, how, state );
	bodies_ring ( level, { }, what.radius, at.flat ? 2 : 1, state.place, out );

	for ( int32_t step = 0; step < MOVING_LINES_MOST && !state.resting; step++ ) {

		stock::vector3d before = state.place;

		met.clear ( );
		physics::flying_step ( shared.of.space, how, 0.0, MOVING_LINES_STEP, state, met );
		out.push ( before );

		for ( const physics::fly_event& touch : met ) {

			stock::vector3d turned = physics::frames_whole ( touch.point + touch.normal * what.radius, touch.block );

			out.push ( turned );
			out.push ( turned );

		}

		out.push ( state.place );

	}

	if ( state.resting )
		bodies_ring ( level, { }, what.radius, at.flat ? 2 : 1, state.place, out );

}