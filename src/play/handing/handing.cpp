#include "play/handing/handing.h"
#include "play/camerawork/shots/shots.h"
#include "play/characters/characters.h"
#include "play/drawing/drawing.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/positions/positions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/smoothing/smoothing.h"
#include "world/links/transforms/transforms.h"
#include "world/queries/queries.h"

void play::handing_add ( world::schedule& plan ) {

	if ( world::schedule_find ( plan, HANDING_SYSTEM ) >= 0 )
		return;

	world::system_record made;

	made.name = stock::text ( HANDING_SYSTEM );
	made.when = world::phase::AFTER_TICK;
	made.run = handing_tick;
	made.module = -1;
	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::handing_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	float step = shots_step_of ( in );
	stock::list < world::entity > all;

	if ( !( step > 0.0f ) || in.types.hands_3d < 0 )
		return;

	characters_gather ( in, in.types.hands_3d, all );

	for ( world::entity one : all ) {

		world::entity seer = handing_camera ( in, one );
		lathe::hands_3d hands;

		if ( !seer.valid ( ) || !world::cells_read ( in, one, in.types.hands_3d, hands ) )
			continue;

		handing_step ( world::transforms_world ( in, seer ), step, hands );
		world::cells_write ( in, one, in.types.hands_3d, hands );

	}

}

void play::handing_step ( const world::placed_transform& eye, float step, lathe::hands_3d& of ) {

	stock::quaternion was = { of.was.x, of.was.y, of.was.z, of.was.w };
	stock::vector3 moved = stock::rough ( eye.position - stock::vector3d { of.place.x, of.place.y, of.place.z } );
	stock::quaternion turned = stock::conjugate ( was ) * eye.rotation;
	float flat = stock::sqrt ( moved.x * moved.x + moved.z * moved.z );
	float sign = turned.w < 0.0f ? -2.0f : 2.0f;
	float stay = stock::exp ( -step / HANDING_SETTLE );
	float stride = stock::max ( of.stride, 0.1f );

	of.drag_before = of.drag;
	of.walked_before = of.walked;
	of.going_before = of.going;

	if ( of.held && flat < HANDING_LEAP * step ) {

		float going = stock::abs ( moved.y ) < HANDING_FALL * step ? stock::min ( flat / ( step * HANDING_WALK ), 1.0f ) : 0.0f;

		of.drag.x = stock::clamp ( ( of.drag.x + turned.y * sign ) * stay, -HANDING_DRAG, HANDING_DRAG );
		of.drag.y = stock::clamp ( ( of.drag.y + turned.x * sign ) * stay, -HANDING_DRAG, HANDING_DRAG );
		of.going += ( going - of.going ) * ( 1.0f - stay );
		of.walked += flat;

		if ( of.walked > stride * 2.0f ) {

			of.walked -= stride * 2.0f;
			of.walked_before -= stride * 2.0f;

		}

	}

	of.was = { eye.rotation.x, eye.rotation.y, eye.rotation.z, eye.rotation.w };
	of.place = { eye.position.x, eye.position.y, eye.position.z };
	of.held = true;

}

world::entity play::handing_camera ( const world::world& in, world::entity one ) {

	for ( world::entity above = one; above.valid ( ); above = world::hierarchy_parent ( in, above ) )
		if ( world::world_has ( in, above, in.types.camera_3d ) )
			return above;

	return world::entity ( );

}

play::handing_pose play::handing_posed ( const world::world& in, const lathe::hands_3d& of ) {

	lathe::view facts;
	handing_pose out;

	world::cells_resource ( in, in.types.view, facts );

	float blend = stock::clamp ( facts.blend, 0.0f, 1.0f );
	float across = stock::lerp ( of.drag_before.x, of.drag.x, blend ) * of.sway;
	float up = stock::lerp ( of.drag_before.y, of.drag.y, blend ) * of.sway;
	float phase = stock::lerp ( of.walked_before, of.walked, blend ) / stock::max ( of.stride, 0.1f ) * stock::pi_float;
	float swing = stock::lerp ( of.going_before, of.going, blend ) * of.bob;

	out.turn = stock::axis_angle ( stock::vector3 { 0.0f, 1.0f, 0.0f }, -across ) * stock::axis_angle ( stock::vector3 { 1.0f, 0.0f, 0.0f }, -up );
	out.shift = { stock::sin ( phase ) * swing, stock::cos ( phase * 2.0f ) * swing * 0.5f - swing * 0.5f, 0.0f };

	return out;

}

bool play::handing_apart ( const world::world& in, const world::table& rows ) {

	return in.types.hands_3d >= 0 && world::table_column_of ( rows, in.types.hands_3d ) != TABLE_NO_COLUMN;

}

bool play::handing_seen ( const world::world& in, world::entity one, world::entity seer ) {

	world::entity camera = seer.valid ( ) ? handing_camera ( in, one ) : seer;

	return !camera.valid ( ) || camera == seer;

}

float play::handing_near ( world::world& in, world::entity seer ) {

	world::query_walk walk;
	world::query_chunk chunk;
	float least = 1.0f;

	while ( in.types.hands_3d >= 0 && world::query_each ( in, in.types.hands_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::hands_3d hands;

			if ( world::cells_read ( in, chunk.ids [ r ], in.types.hands_3d, hands ) && handing_seen ( in, chunk.ids [ r ], seer ) )
				least = stock::min ( least, stock::clamp ( hands.close, 0.01f, 1.0f ) );

		}

	}

	return least;

}

void play::handing_warp ( const lathe::hands_3d& of, const handing_pose& pose, float field_y, const stock::quaternion& turn, stock::vector3 at, float* model ) {

	const float close = stock::clamp ( of.close, 0.01f, 1.0f );
	const float wide = stock::tan ( field_y * stock::pi_float / 360.0f ) / stock::tan ( stock::clamp ( of.field_y, 1.0f, 170.0f ) * stock::pi_float / 360.0f );
	const stock::quaternion back = stock::conjugate ( turn );

	for ( int32_t column = 0; column < 4; column++ ) {

		float* cell = model + column * 4;
		stock::vector3 one = { cell [ 0 ], cell [ 1 ], cell [ 2 ] };
		stock::vector3 seen = stock::rotate ( back, column == 3 ? one - at : one );

		seen = stock::rotate ( pose.turn, seen );

		if ( column == 3 )
			seen = seen + pose.shift;

		seen = stock::rotate ( turn, { seen.x * close * wide, seen.y * close * wide, seen.z * close } );
		one = column == 3 ? seen + at : seen;
		cell [ 0 ] = one.x;
		cell [ 1 ] = one.y;
		cell [ 2 ] = one.z;

	}

}

void play::handing_gather ( world::world& in, const drawing_eye& eye, stock::list < graphics::mesh_item >& out ) {

	world::query_walk walk;
	world::query_chunk chunk;

	while ( in.types.hands_3d >= 0 && world::query_each ( in, in.types.hands_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			int32_t first = out.count ( );
			lathe::hands_3d hands;

			if ( !world::cells_read ( in, one, in.types.hands_3d, hands ) || !handing_seen ( in, one, eye.seer ) )
				continue;

			if ( world::world_has ( in, one, in.types.model_3d ) ) {

				drawing_file_read ( in, one, eye.place, eye.sees, out );

			} else {

				graphics::mesh_item item;

				if ( drawing_solid_read ( in, one, eye.place, eye.sees, item ) )
					out.push ( stock::move ( item ) );

			}

			for ( int32_t i = first; i < out.count ( ) && eye.seer.valid ( ); i++ ) {

				out [ i ].casts = out [ i ].casts && hands.casts;

				if ( eye.flat <= 0.0f )
					handing_warp ( hands, handing_posed ( in, hands ), eye.field_y, eye.turn, stock::vector3 ( ), out [ i ].model );

			}

		}

	}

}

void play::handing_mover ( const world::world& in, world::entity one, const drawing_eye& eye, double back, graphics::streak_mover& mover ) {

	lathe::hands_3d hands;
	int32_t at = static_cast < int32_t > ( eye.seer.index );

	if ( !eye.seer.valid ( ) || eye.flat > 0.0f || !world::cells_read ( in, one, in.types.hands_3d, hands ) )
		return;

	stock::quaternion turn = eye.turn;
	stock::vector3 moved;

	if ( in.last && at < in.last->before.count ( ) && in.last->before [ at ].generation == eye.seer.generation && !world::smoothing_is_exact ( in, *in.last, eye.seer ) ) {

		const world::placed_transform& then = in.last->before [ at ].placed;
		world::placed_transform now = world::transforms_world ( in, eye.seer );

		moved = stock::rough ( ( then.position - now.position ) * back );
		turn = stock::slerp ( eye.turn, stock::normalize ( then.rotation * stock::conjugate ( now.rotation ) * eye.turn ), static_cast < float > ( back ) );

	}

	handing_pose pose = handing_posed ( in, hands );

	handing_warp ( hands, pose, eye.field_y, eye.turn, stock::vector3 ( ), mover.model );
	handing_warp ( hands, pose, eye.field_y, turn, moved, mover.before );

}