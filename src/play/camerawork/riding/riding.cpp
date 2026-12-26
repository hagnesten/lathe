#include "play/camerawork/riding/riding.h"
#include "play/camerawork/shots/shots.h"
#include "play/characters/characters.h"
#include "play/navigating/navigating.h"
#include "play/probing/probing.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"

void play::riding_add ( world::schedule& plan ) {

	if ( world::schedule_find ( plan, RIDING_SYSTEM ) >= 0 )
		return;

	world::system_record made;

	made.name = stock::text ( RIDING_SYSTEM );
	made.when = world::phase::AFTER_TICK;
	made.run = riding_tick;
	made.module = -1;
	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::riding_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	float step = shots_step_of ( in );
	stock::list < world::entity > all;

	if ( !( step > 0.0f ) || in.types.camera_rig < 0 )
		return;

	characters_gather ( in, in.types.camera_rig, all );

	for ( world::entity one : all )
		riding_one ( in, one, step );

}

float play::riding_share ( float step, float seconds ) {

	return seconds > 0.0f ? 1.0f - stock::exp ( -RIDING_CATCH * step / seconds ) : 1.0f;

}

stock::quaternion play::riding_turn ( float swing, float tilt ) {

	const stock::quaternion around = { 0.0f, stock::sin ( swing * 0.5f ), 0.0f, stock::cos ( swing * 0.5f ) };
	const stock::quaternion up = { stock::sin ( tilt * 0.5f ), 0.0f, 0.0f, stock::cos ( tilt * 0.5f ) };

	return around * up;

}

stock::quaternion play::riding_toward ( stock::vector3 ahead ) {

	float flat = stock::sqrt ( ahead.x * ahead.x + ahead.z * ahead.z );
	float swing = flat > RIDING_CLOSE ? stock::atan2 ( -ahead.x, -ahead.z ) : 0.0f;

	return riding_turn ( swing, stock::atan2 ( ahead.y, flat ) );

}

float play::riding_distance ( const world::world& in, world::entity one, const lathe::camera_rig& of, float apart ) {

	lathe::camera_3d lens;

	world::cells_read ( in, one, in.types.camera_3d, lens );

	float field = lens.field_y > 1.0f && lens.field_y < 179.0f ? lens.field_y : RIDING_FIELD;
	float wanted = apart * 0.5f * stock::max ( of.edge, 1.0f ) / stock::tan ( field * stock::pi_float / 360.0f );

	return stock::max ( of.distance, wanted );

}

float play::riding_clear ( world::world& in, const lathe::camera_rig& of, stock::vector3 from, stock::vector3 to ) {

	stock::vector3 gap = to - from;
	float away = stock::length ( gap );
	lathe::probe what;
	lathe::hit hit;

	if ( !of.walls || of.layers == 0 || !( away > RIDING_CLOSE ) )
		return away;

	what.kind = lathe::PROBE_SWEEP;
	what.layers = of.layers;
	what.from = { from.x, from.y, from.z };
	what.direction = { gap.x / away, gap.y / away, gap.z / away };
	what.distance = away;
	what.shape.shape = lathe::COLLIDER_SPHERE;
	what.shape.radius = stock::max ( of.size, 0.01f );
	what.ignore = of.target;

	return probing_run ( in, what, &hit, nullptr, 1 ) > 0 ? stock::clamp ( hit.distance, 0.0f, away ) : away;

}

void play::riding_one ( world::world& in, world::entity one, float step ) {

	lathe::camera_rig now;

	if ( !world::cells_read ( in, one, in.types.camera_rig, now ) )
		return;

	world::entity target = world::cells_link ( in, now.target );
	world::entity second = world::cells_link ( in, now.second );

	if ( !target.valid ( ) || target == one )
		return;

	world::placed_transform placed = world::transforms_world ( in, target );
	const stock::vector3d about = { static_cast < double > ( now.about.x ), static_cast < double > ( now.about.y ), static_cast < double > ( now.about.z ) };
	stock::vector3d goal = placed.position + about;
	stock::vector3d focus = { now.focus.x, now.focus.y, now.focus.z };
	float apart = 0.0f;

	if ( second.valid ( ) && !( second == one ) ) {

		stock::vector3d other = world::transforms_world ( in, second ).position + about;

		apart = stock::length ( stock::rough ( other - goal ) );
		goal = goal + ( other - goal ) * 0.5;

	}

	bool fresh = !now.held;

	focus = fresh ? goal : focus + ( goal - focus ) * static_cast < double > ( riding_share ( step, now.settle ) );
	now.focus = { focus.x, focus.y, focus.z };

	float distance = riding_distance ( in, one, now, apart );

	if ( now.way == lathe::CAMERA_RIG_ORBIT || now.way == lathe::CAMERA_RIG_TRAIL ) {

		if ( now.way == lathe::CAMERA_RIG_TRAIL ) {

			stock::vector3 ahead = stock::rotate ( placed.rotation, { 0.0f, 0.0f, -1.0f } );
			float gap = stock::atan2 ( -ahead.x, -ahead.z ) - now.swing;

			gap -= stock::floor ( gap / ( 2.0f * stock::pi_float ) + 0.5f ) * 2.0f * stock::pi_float;
			now.swing += gap * ( fresh ? 1.0f : riding_share ( step, now.trailing ) );
			now.swing -= stock::floor ( now.swing / ( 2.0f * stock::pi_float ) + 0.5f ) * 2.0f * stock::pi_float;

		}

		riding_circle ( in, one, now, distance, fresh ? 0.0f : step );

	} else {

		world::placed_transform mine = world::transforms_world ( in, one );
		stock::vector3d at = mine.position;

		if ( now.way == lathe::CAMERA_RIG_RAIL )
			riding_rail ( in, now, fresh ? 0.0f : step, at );

		stock::vector3 ahead = stock::rough ( focus - at );

		if ( stock::length ( ahead ) > RIDING_CLOSE ) {

			stock::quaternion turn = stock::slerp ( mine.rotation, riding_toward ( ahead ), fresh ? 1.0f : riding_share ( step, now.turning ) );

			navigating_place ( in, one, at, &turn );

		}

		now.room = stock::length ( ahead );

	}

	now.held = true;
	world::cells_write ( in, one, in.types.camera_rig, now );

}

void play::riding_circle ( world::world& in, world::entity one, lathe::camera_rig& of, float distance, float step ) {

	stock::quaternion turn = riding_turn ( of.swing, of.tilt );
	stock::vector3d focus = { of.focus.x, of.focus.y, of.focus.z };
	stock::vector3 start = stock::rough ( focus );
	stock::vector3 side = stock::rotate ( turn, { of.side.x, of.side.y, of.side.z } );
	float wide = stock::length ( side );

	if ( wide > RIDING_CLOSE )
		side = side * ( riding_clear ( in, of, start, start + side ) / wide );

	stock::vector3 back = stock::rotate ( turn, { 0.0f, 0.0f, 1.0f } );
	float clear = stock::max ( riding_clear ( in, of, start + side, start + side + back * distance ), stock::min ( of.nearest, distance ) );

	if ( clear < of.room || step <= 0.0f )
		of.room = clear;
	else
		of.room += ( clear - of.room ) * riding_share ( step, stock::max ( of.settle, 0.1f ) * 2.0f );

	navigating_place ( in, one, focus + stock::precise ( side + back * of.room ), &turn );

}

bool play::riding_rail ( const world::world& in, lathe::camera_rig& of, float step, stock::vector3d& out ) {

	world::entity rail = world::cells_link ( in, of.rail );
	const world::entity* points = nullptr;
	int32_t count = rail.valid ( ) ? world::hierarchy_children ( in, rail, points ) : 0;
	const stock::vector3d focus = { of.focus.x, of.focus.y, of.focus.z };
	stock::list < stock::vector3d > line;
	float before = 0.0f;
	float nearest = -1.0f;
	float wanted = 0.0f;

	for ( int32_t i = 0; i < count; i++ )
		line.push ( world::transforms_world ( in, points [ i ] ).position );

	if ( line.empty ( ) )
		return false;

	for ( int32_t i = 0; i + 1 < line.count ( ); i++ ) {

		stock::vector3 part = stock::rough ( line [ i + 1 ] - line [ i ] );
		stock::vector3 to = stock::rough ( focus - line [ i ] );
		float span = stock::length ( part );
		float share = span > RIDING_CLOSE ? stock::clamp ( stock::dot ( to, part ) / ( span * span ), 0.0f, 1.0f ) : 0.0f;
		float away = stock::length ( to - part * share );

		if ( nearest < 0.0f || away < nearest ) {

			nearest = away;
			wanted = before + span * share;

		}

		before += span;

	}

	of.along += ( wanted - of.along ) * ( step > 0.0f ? riding_share ( step, of.settle ) : 1.0f );
	of.along = stock::clamp ( of.along, 0.0f, before );
	out = line [ line.count ( ) - 1 ];
	before = 0.0f;

	for ( int32_t i = 0; i + 1 < line.count ( ); i++ ) {

		float span = stock::length ( stock::rough ( line [ i + 1 ] - line [ i ] ) );

		if ( of.along > before + span ) {

			before += span;

			continue;

		}

		out = line [ i ] + ( line [ i + 1 ] - line [ i ] ) * static_cast < double > ( span > RIDING_CLOSE ? ( of.along - before ) / span : 0.0f );

		break;

	}

	return true;

}