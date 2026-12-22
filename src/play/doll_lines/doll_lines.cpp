#include "play/doll_lines/doll_lines.h"
#include "play/bodies/bodies.h"
#include "play/characters/characters.h"
#include "play/drawing/drawing.h"
#include "play/joint_lines/joint_lines.h"
#include "play/ragdolling/ragdolling.h"
#include "stock/math/scalar/scalar.h"

bool play::doll_lines_stand ( const world::world& in, world::entity one, const animation::shelf_model& model, const animation::ragdoll_plan& plan, doll_sketch& out ) {

	world::placed_transform placed = drawing_place ( in, one );
	animation::pose posed;
	stock::transform body;
	stock::list < stock::transform > places;

	out = doll_sketch ( );
	out.origin = placed.position;
	body.rotation = stock::normalize ( placed.rotation );
	body.scale = placed.scale;

	if ( !characters_pose_read ( in, one, model.bones, posed ) )
		animation::skeletons_rest ( model.bones, posed );

	animation::skeletons_places ( model.bones, posed, places );

	for ( const animation::ragdoll_part& part : plan.parts ) {

		if ( part.joint < 0 || part.joint >= places.count ( ) )
			return false;

		out.joints.push ( stock::transform_combine ( body, places [ part.joint ] ) );
		out.bodies.push ( stock::transform_combine ( out.joints.back ( ), animation::ragdolls_frame ( part ) ) );
		out.bodies.back ( ).rotation = stock::normalize ( out.bodies.back ( ).rotation );

	}

	return true;

}

void play::doll_lines_shape ( const animation::ragdoll_plan& plan, const doll_sketch& at, int32_t part, stock::list < stock::vector3d >& out ) {

	const animation::ragdoll_part& one = plan.parts [ part ];
	physics::space scratch;
	physics::shape form;

	form.kind = physics::shape_kind::CAPSULE;
	form.radius = one.radius;
	form.half_height = stock::length ( one.b - one.a ) * 0.5f;
	bodies_form_lines ( scratch, form, { at.bodies [ part ].position, at.bodies [ part ].rotation }, at.origin, out );

}

void play::doll_lines_limits ( const animation::ragdoll_plan& plan, const doll_sketch& at, int32_t part, stock::list < stock::vector3d >& out ) {

	const animation::ragdoll_part& one = plan.parts [ part ];

	if ( one.parent < 0 )
		return;

	const stock::transform& above = at.bodies [ one.parent ];
	const stock::transform& body = at.bodies [ part ];
	const stock::vector3 along = { 0.0f, 1.0f, 0.0f };
	bool hinge = one.kind == RAGDOLLS_HINGE;
	stock::vector3 axis = stock::rotate ( stock::conjugate ( animation::ragdolls_frame ( one ).rotation ), one.axis );
	stock::quaternion facing = hinge ? physics::joints_facing ( axis, along ) : stock::rotation_between ( { 0.0f, 0.0f, 1.0f }, along );
	physics::joint_traits limits;
	joint_sketch sketch;

	limits.kind = hinge ? physics::joint_kind::HINGE : physics::joint_kind::CONE;
	limits.limit = true;
	limits.lower = one.lower;
	limits.upper = one.upper;
	limits.axes.swing [ 0 ] = one.swing;
	limits.axes.swing [ 1 ] = one.swing;
	sketch.first.position = above.position + stock::rotate ( above.rotation, one.anchor );
	sketch.first.rotation = stock::normalize ( above.rotation * one.rest * facing );
	sketch.second.position = at.joints [ part ].position;
	sketch.second.rotation = stock::normalize ( body.rotation * facing );
	sketch.origin = at.origin;
	sketch.size = stock::max ( stock::length ( one.b - one.a ) * DOLL_LINES_REACH, DOLL_LINES_LEAST ) * ( hinge ? 1.0f : 0.5f );

	if ( hinge )
		joint_lines_turn ( limits, sketch, out );
	else if ( one.swing > 0.0f )
		joint_lines_cone ( limits, sketch, out );

}

bool play::doll_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out ) {

	const uint8_t* cell = world::world_read ( in, one, in.types.ragdoll_3d );
	const animation::shelf_model* model = cell ? characters_model ( in, one ) : nullptr;
	animation::ragdoll_plan plan;
	doll_sketch at;

	out.clear ( );

	if ( !model || model->failed || !ragdolling_plan ( in, cell, *model, plan ) || !doll_lines_stand ( in, one, *model, plan, at ) )
		return false;

	for ( int32_t p = 0; p < plan.parts.count ( ); p++ )
		doll_lines_shape ( plan, at, p, out );

	return true;

}