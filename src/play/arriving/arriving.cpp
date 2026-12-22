#include "play/arriving/arriving.h"
#include "play/posture/posture.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"

bool play::arriving_covers ( const animation::shelf_model& model, const animation::machine& made, const lathe::gesture_3d& before, const lathe::gesture_3d& after, float step, arriving_span& out ) {

	gesture_place at = gesturing_at ( model, made, before.now_gesture, before.now_section );

	if ( !at.section || at.clip < 0 || at.section->arrive_to <= at.section->arrive_from )
		return false;

	bool stays = after.now_gesture == before.now_gesture && after.now_section == before.now_section && after.time >= before.time;
	float closes = stock::min ( at.section->arrive_to, at.end );
	float from = stock::max ( before.time, at.section->arrive_from );
	float reached = stays ? after.time : after.now_gesture != 0 ? at.end : before.time + step * before.speed * at.section->speed;
	float to = stock::min ( reached, closes );
	int32_t root = animation::animators_root ( model, &made );

	if ( to <= from )
		return false;

	out.share = to >= closes ? 1.0f : ( to - from ) / ( closes - from );
	out.rest = { 0.0f, 0.0f, 0.0f };

	if ( to < closes && root >= 0 && at.gesture->root_motion )
		out.rest = animation::animators_root_moved ( model, at.clip, root, to, closes, false );

	out.rest.y = 0.0f;

	return true;

}

void play::arriving_move ( world::world& in, world::entity one, const arriving_span& span ) {

	lathe::arrive_3d to;
	stock::vector3d place;
	stock::quaternion turn;

	if ( !world::cells_read ( in, one, in.types.arrive_3d, to ) || !to.active || !world::cells_read ( in, one, in.types.position, place ) )
		return;

	world::entity parent = world::hierarchy_parent ( in, one );
	world::placed_transform over = parent.valid ( ) ? world::transforms_world ( in, parent ) : world::placed_transform ( );
	world::placed_transform goal = arriving_target ( in, to );
	world::placed_transform body = world::transforms_world ( in, one );
	lathe::walker walks;
	stock::vector3 carry;

	if ( to.move && world::cells_read ( in, one, in.types.walker, walks ) ) {

		carry = { walks.carry.x, walks.carry.y, walks.carry.z };
		walks.placed = true;
		world::cells_write ( in, one, in.types.walker, walks );
		body.position.x += static_cast < double > ( carry.x );
		body.position.y += static_cast < double > ( carry.y );
		body.position.z += static_cast < double > ( carry.z );

	}

	stock::quaternion yaw = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, arriving_turn ( to, body, goal ) * span.share );

	if ( to.turn != lathe::ARRIVE_3D_KEEP && world::cells_read ( in, one, in.types.rotation, turn ) ) {

		body.rotation = stock::normalize ( yaw * body.rotation );
		world::cells_write ( in, one, in.types.rotation, stock::normalize ( stock::conjugate ( stock::normalize ( over.rotation ) ) * body.rotation ) );

	}

	if ( !to.move )
		return;

	stock::vector3 rest = stock::rotate ( stock::normalize ( body.rotation ), span.rest * body.scale );
	stock::vector3 step = ( arriving_way ( to, body, goal ) - rest ) * span.share;

	if ( !parent.valid ( ) ) {

		place.x += static_cast < double > ( carry.x + step.x );
		place.y += static_cast < double > ( carry.y + step.y );
		place.z += static_cast < double > ( carry.z + step.z );

	} else {

		stock::vector3 local = posture_to_model ( over, { body.position.x + static_cast < double > ( step.x ), body.position.y + static_cast < double > ( step.y ), body.position.z + static_cast < double > ( step.z ) } );

		place = { static_cast < double > ( local.x ), static_cast < double > ( local.y ), static_cast < double > ( local.z ) };

	}

	world::cells_write ( in, one, in.types.position, place );

}

world::placed_transform play::arriving_target ( const world::world& in, const lathe::arrive_3d& to ) {

	world::entity target = world::cells_link ( in, to.target );
	stock::vector3 place = { to.place.x, to.place.y, to.place.z };
	world::placed_transform out;

	if ( target.valid ( ) && world::entities_alive ( in.entities, target ) )
		out = world::transforms_world ( in, target );

	out.position = posture_to_world ( out, place );

	return out;

}

float play::arriving_turn ( const lathe::arrive_3d& to, const world::placed_transform& body, const world::placed_transform& goal ) {

	stock::vector3 faces = arriving_level ( stock::rotate ( stock::normalize ( body.rotation ), { 0.0f, 0.0f, 1.0f } ) );
	stock::vector3 wanted = arriving_level ( to.turn == lathe::ARRIVE_3D_MATCH ? stock::rotate ( stock::normalize ( goal.rotation ), { 0.0f, 0.0f, 1.0f } ) : stock::vector3 { static_cast < float > ( goal.position.x - body.position.x ), 0.0f, static_cast < float > ( goal.position.z - body.position.z ) } );

	if ( stock::dot ( faces, faces ) <= 0.0f || stock::dot ( wanted, wanted ) <= 0.0f )
		return 0.0f;

	return stock::atan2 ( faces.z * wanted.x - faces.x * wanted.z, stock::dot ( faces, wanted ) );

}

stock::vector3 play::arriving_way ( const lathe::arrive_3d& to, const world::placed_transform& body, const world::placed_transform& goal ) {

	stock::vector3 way = { static_cast < float > ( goal.position.x - body.position.x ), static_cast < float > ( goal.position.y - body.position.y ), static_cast < float > ( goal.position.z - body.position.z ) };
	stock::vector3 level = { way.x, 0.0f, way.z };
	float apart = stock::length ( level );
	float kept = apart > ARRIVING_NEAREST ? stock::max ( apart - stock::max ( to.gap, 0.0f ), 0.0f ) / apart : 0.0f;

	return { way.x * kept, way.y, way.z * kept };

}

stock::vector3 play::arriving_level ( stock::vector3 way ) {

	float size = stock::sqrt ( way.x * way.x + way.z * way.z );

	return size > ARRIVING_NEAREST ? stock::vector3 { way.x / size, 0.0f, way.z / size } : stock::vector3 { 0.0f, 0.0f, 0.0f };

}