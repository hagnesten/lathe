#include "physics/dynamics/bodies/bodies.h"
#include "stock/math/scalar/scalar.h"

void physics::bodies_mass ( body& one, const hull* solid, float given_mass ) {

	mass_facts facts;

	if ( one.has_shape )
		facts = shapes_mass ( one.collider, solid );

	bodies_weigh ( one, facts, given_mass );
	one.reach = one.has_shape ? shapes_reach ( one.collider, solid, one.local_center ) : 0.0f;

}

void physics::bodies_weigh ( body& one, mass_facts facts, float given_mass ) {

	stock::matrix3 inverse;

	one.mass = 0.0f;
	one.inverse_mass = 0.0f;
	one.local_center = { 0.0f, 0.0f, 0.0f };
	one.inverse_inertia = stock::diagonal ( { 0.0f, 0.0f, 0.0f } );

	if ( one.kind != body_kind::DYNAMIC )
		return;

	if ( !( facts.mass > 0.0f ) ) {

		facts.mass = 1.0f;
		facts.inertia = stock::diagonal ( { 0.4f, 0.4f, 0.4f } );

	}

	if ( given_mass > 0.0f ) {

		facts.inertia = facts.inertia * ( given_mass / facts.mass );
		facts.mass = given_mass;

	}

	one.mass = facts.mass;
	one.inverse_mass = 1.0f / facts.mass;
	one.local_center = facts.center;

	if ( stock::invert ( facts.inertia, inverse ) )
		one.inverse_inertia = inverse;

}

void physics::bodies_place ( body& one, const pose& place, stock::vector3 block ) {

	stock::vector3 moved = frames_block ( stock::precise ( place.position ) );

	bodies_stand ( one, pose_shifted ( place, -moved ), block + moved );

}

void physics::bodies_stand ( body& one, const pose& place, stock::vector3 block ) {

	one.block = block;
	one.place.position = place.position;
	one.place.rotation = stock::normalize ( place.rotation );
	one.center = pose_point ( one.place, one.local_center );

}

physics::pose physics::bodies_pose ( const body& one, stock::vector3 block ) {

	return pose_shifted ( one.place, one.block - block );

}

stock::vector3 physics::bodies_center ( const body& one, stock::vector3 block ) {

	return one.center + ( one.block - block );

}

physics::bounds physics::bodies_bounds ( const body& one, stock::vector3 block ) {

	return bounds_shifted ( one.box, -block );

}

bool physics::bodies_far ( const body& one ) {

	return stock::length_squared ( one.block ) > 0.0f;

}

physics::pose physics::bodies_shape_pose ( const body& one ) {

	return pose_multiply ( one.place, one.collider.offset );

}

stock::vector3 physics::bodies_linear_free ( uint32_t locks ) {

	return { ( locks & BODIES_LOCK_X ) ? 0.0f : 1.0f, ( locks & BODIES_LOCK_Y ) ? 0.0f : 1.0f, ( locks & BODIES_LOCK_Z ) ? 0.0f : 1.0f };

}

stock::vector3 physics::bodies_angular_free ( uint32_t locks ) {

	return { ( locks & BODIES_TURN_X ) ? 0.0f : 1.0f, ( locks & BODIES_TURN_Y ) ? 0.0f : 1.0f, ( locks & BODIES_TURN_Z ) ? 0.0f : 1.0f };

}

physics::motion physics::bodies_motion ( const body& one ) {

	motion made;
	stock::vector3 linear = bodies_linear_free ( one.locks );
	stock::vector3 angular = bodies_angular_free ( one.locks );

	made.velocity = one.kind == body_kind::DYNAMIC ? one.velocity * linear : one.velocity;
	made.angular_velocity = one.kind == body_kind::DYNAMIC ? one.angular_velocity * angular : one.angular_velocity;
	made.inverse_mass = linear * one.inverse_mass;
	made.inverse_inertia = stock::diagonal ( { 0.0f, 0.0f, 0.0f } );

	if ( one.kind == body_kind::DYNAMIC ) {

		stock::matrix3 world = frames_rotate_inertia ( one.inverse_inertia, one.place.rotation );
		stock::matrix3 keep = stock::diagonal ( angular );

		made.inverse_inertia = keep * world * keep;

	}

	if ( stock::length_squared ( one.plane ) > 0.0f ) {

		stock::matrix3 spin = bodies_outer ( one.plane );

		made.plane = one.plane;
		made.velocity = made.velocity - one.plane * stock::dot ( one.plane, made.velocity );
		made.angular_velocity = one.plane * stock::dot ( one.plane, made.angular_velocity );
		made.inverse_inertia = spin * made.inverse_inertia * spin;

	}

	made.moves = one.kind == body_kind::DYNAMIC;

	return made;

}

void physics::bodies_pull ( const body& one, stock::vector3 pull, float step, motion& out ) {

	out.linear_keep = 1.0f / ( 1.0f + step * one.linear_damping );
	out.angular_keep = 1.0f / ( 1.0f + step * one.angular_damping );
	out.pull = bodies_held ( out, out.inverse_mass * ( one.force + pull * one.mass ) * step );
	out.twist = out.inverse_inertia * one.torque * step;

}

stock::vector3 physics::bodies_stuck ( const body& a, const body& b ) {

	uint32_t locks = ( a.inverse_mass > 0.0f ? a.locks : BODIES_LOCK_ALL ) & ( b.inverse_mass > 0.0f ? b.locks : BODIES_LOCK_ALL );

	if ( stock::length_squared ( a.plane ) > 0.0f )
		return a.plane;

	if ( stock::length_squared ( b.plane ) > 0.0f )
		return b.plane;

	if ( locks & BODIES_LOCK_Z )
		return { 0.0f, 0.0f, 1.0f };

	if ( locks & BODIES_LOCK_Y )
		return { 0.0f, 1.0f, 0.0f };

	return { ( locks & BODIES_LOCK_X ) ? 1.0f : 0.0f, 0.0f, 0.0f };

}

stock::vector3 physics::bodies_held ( const motion& one, stock::vector3 change ) {

	if ( !( stock::length_squared ( one.plane ) > 0.0f ) )
		return change;

	return change - one.plane * stock::dot ( one.plane, change );

}

stock::matrix3 physics::bodies_outer ( stock::vector3 axis ) {

	stock::matrix3 made;

	made.columns [ 0 ] = axis * axis.x;
	made.columns [ 1 ] = axis * axis.y;
	made.columns [ 2 ] = axis * axis.z;

	return made;

}

stock::vector3 physics::bodies_point_velocity ( const motion& one, stock::vector3 offset ) {

	return one.velocity + stock::cross ( one.angular_velocity, offset );

}

void physics::bodies_apply ( motion& a, motion& b, stock::vector3 offset_a, stock::vector3 offset_b, stock::vector3 linear, stock::vector3 angular ) {

	a.velocity = a.velocity - bodies_held ( a, a.inverse_mass * linear );
	a.angular_velocity = a.angular_velocity - a.inverse_inertia * ( stock::cross ( offset_a, linear ) + angular );
	b.velocity = b.velocity + bodies_held ( b, b.inverse_mass * linear );
	b.angular_velocity = b.angular_velocity + b.inverse_inertia * ( stock::cross ( offset_b, linear ) + angular );

}