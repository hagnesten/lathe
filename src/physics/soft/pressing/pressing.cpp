#include "physics/soft/pressing/pressing.h"
#include "physics/collision/tracing/tracing.h"
#include "physics/dynamics/pieces/pieces.h"
#include "stock/math/scalar/scalar.h"

void physics::pressing_near ( const space& in, const soft_rule& rule, const bounds& box, stock::list < int32_t >& out ) {

	stock::list < int32_t > found;

	out.clear ( );
	tree_query ( space_tree ( in, rule.frame ), box, found );

	for ( int32_t index : found ) {

		const body& one = in.bodies [ index ];

		if ( one.has_shape && !one.collider.sensor && ( in.settings.layers [ rule.layer ] >> one.collider.layer & 1u ) && bounds_overlap ( one.box, box ) )
			out.push ( index );

	}

}

void physics::pressing_gather ( const space& in, const soft_form& form, const soft_rule& rule, const soft_state& of, float step, soft_run& run ) {

	stock::list < int32_t > found;

	pressing_near ( in, rule, bounds_grow ( softness_box ( of, step ), rule.thickness + SOFTNESS_PRESS_ROOM ), found );

	for ( int32_t index : found ) {

		const body& one = in.bodies [ index ];

		run.bodies.push ( pressing_body ( in, index, of.from ) );

		for ( int32_t p = 0; p < pieces_count ( in, one ); p++ ) {

			press_piece& piece = run.pieces.emplace ( );
			const shape& shaped = pieces_at ( in, one, p );

			piece.body = run.bodies.count ( ) - 1;
			piece.form = &shaped;
			piece.solid = space_hull_of ( in, shaped );
			piece.ground = space_mesh_of ( in, shaped );
			piece.friction = stock::sqrt ( stock::max ( rule.friction * shaped.friction, 0.0f ) );
			pressing_pick ( form, rule, of, step, shapes_bounds ( shaped, piece.solid, run.bodies.back ( ).place ), run );

		}

	}

}

physics::soft_body physics::pressing_body ( const space& in, int32_t index, stock::vector3 block ) {

	const body& one = in.bodies [ index ];
	soft_body made;

	made.index = index;
	made.place = bodies_pose ( one, block );
	made.local_center = one.local_center;

	if ( one.kind == body_kind::STATIC || one.sleeping )
		return made;

	made.velocity = one.velocity;
	made.spin = one.angular_velocity;

	if ( one.kind == body_kind::DYNAMIC && one.locks == 0 ) {

		made.light = one.inverse_mass;
		made.inertia = one.inverse_inertia;
		made.gravity = one.gravity_scale;

	}

	return made;

}

void physics::pressing_pick ( const soft_form& form, const soft_rule& rule, const soft_state& of, float step, const bounds& box, soft_run& run ) {

	int32_t index = run.pieces.count ( ) - 1;
	const press_piece& piece = run.pieces [ index ];
	const soft_body& one = run.bodies [ piece.body ];
	pose at = pose_multiply ( one.place, piece.form->offset );
	int32_t count = form.touches.empty ( ) ? of.points.count ( ) : form.touches.count ( );

	for ( int32_t i = 0; i < count; i++ ) {

		soft_spot touch = pressing_touch ( form, i );
		stock::vector3 point = forms_spot ( touch, of.points );
		stock::vector3 passing = forms_spot ( touch, of.velocities ) - one.velocity - stock::cross ( one.spin, point - pose_point ( one.place, one.local_center ) );
		float reach = rule.thickness + SOFTNESS_PRESS_ROOM + stock::length ( passing ) * step;
		press_spot spot;

		spot.piece = index;
		spot.touch = i;

		if ( !bounds_overlap ( bounds_grow ( bounds_around ( point ), reach ), box ) )
			continue;

		if ( piece.ground ) {

			closest_found near;

			if ( !tracing_closest ( *piece.ground, at, point, reach, near ) )
				continue;

			spot.normal = pose_vector_back ( at, near.normal );
			spot.offset = stock::dot ( spot.normal, pose_point_back ( at, near.point ) );

		}

		run.spots.push ( spot );

	}

}

physics::soft_spot physics::pressing_touch ( const soft_form& form, int32_t index ) {

	if ( !form.touches.empty ( ) )
		return form.touches [ index ];

	soft_spot made;

	made.points [ 0 ] = index;

	return made;

}

bool physics::pressing_feel ( const press_piece& piece, const press_spot& spot, stock::vector3 point, float thickness, stock::vector3& normal, float& apart ) {

	const shape& form = *piece.form;

	auto round = [ & ] ( stock::vector3 middle ) {

		stock::vector3 away = point - middle;
		float far = stock::length ( away );

		normal = far > FRAMES_TINY ? away / far : stock::vector3 { 0.0f, 1.0f, 0.0f };
		apart = far - form.radius;

	};

	if ( form.kind == shape_kind::SPHERE ) {

		round ( { } );

	} else if ( form.kind == shape_kind::CAPSULE ) {

		round ( { 0.0f, stock::clamp ( point.y, -form.half_height, form.half_height ), 0.0f } );

	} else if ( form.kind == shape_kind::BOX ) {

		stock::vector3 held = { stock::clamp ( point.x, -form.half.x, form.half.x ), stock::clamp ( point.y, -form.half.y, form.half.y ), stock::clamp ( point.z, -form.half.z, form.half.z ) };
		stock::vector3 away = point - held;
		float far = stock::length ( away );

		if ( far > FRAMES_TINY ) {

			normal = away / far;
			apart = far;

		} else {

			stock::vector3 deep = { stock::abs ( point.x ) - form.half.x, stock::abs ( point.y ) - form.half.y, stock::abs ( point.z ) - form.half.z };

			apart = stock::max ( deep.x, stock::max ( deep.y, deep.z ) );
			normal = apart == deep.x ? stock::vector3 { point.x < 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f } : apart == deep.y ? stock::vector3 { 0.0f, point.y < 0.0f ? -1.0f : 1.0f, 0.0f } : stock::vector3 { 0.0f, 0.0f, point.z < 0.0f ? -1.0f : 1.0f };

		}

	} else if ( piece.solid ) {

		apart = -FRAMES_HUGE;

		for ( const hull_face& face : piece.solid->faces ) {

			float above = stock::dot ( face.normal, point ) - face.offset;

			if ( above <= apart )
				continue;

			apart = above;
			normal = face.normal;

		}

	} else {

		normal = spot.normal;
		apart = stock::dot ( normal, point ) - spot.offset;

	}

	return apart < thickness;

}

void physics::pressing_part ( const space& in, const soft_form& form, const soft_rule& rule, soft_run& run ) {

	for ( const press_spot& spot : run.spots ) {

		const press_piece& piece = run.pieces [ spot.piece ];
		soft_body& one = run.bodies [ piece.body ];
		soft_spot touch = pressing_touch ( form, spot.touch );
		pose at = pose_multiply ( one.place, piece.form->offset );
		stock::vector3 point;
		stock::vector3 start;
		stock::vector3 normal;
		float light = 0.0f;
		float apart = 0.0f;

		for ( int32_t c = 0; c < 4; c++ ) {

			point = point + run.points [ touch.points [ c ] ].at * touch.shares [ c ];
			start = start + run.start [ touch.points [ c ] ].at * touch.shares [ c ];
			light += run.points [ touch.points [ c ] ].light * touch.shares [ c ] * touch.shares [ c ];

		}

		if ( !( light > 0.0f ) || !pressing_feel ( piece, spot, pose_point_back ( at, point ), rule.thickness, normal, apart ) )
			continue;

		normal = pose_vector ( at, normal );

		stock::vector3 arm = point - normal * apart - pose_point ( one.place, one.local_center );
		stock::vector3 moved = point - start - ( one.velocity + stock::cross ( one.spin, arm ) ) * run.slice;
		float closing = -stock::dot ( moved, normal );
		float deep = stock::min ( rule.thickness - apart, stock::max ( closing, 0.0f ) + in.settings.push_most * run.slice );
		float held = light + pressing_light ( one, arm, normal );
		stock::vector3 change = normal * ( deep / held );
		stock::vector3 slid = moved + normal * closing;
		float far = stock::length ( slid );

		if ( far > FRAMES_TINY ) {

			stock::vector3 way = slid / far;

			change = change - way * ( stock::min ( far / ( light + pressing_light ( one, arm, way ) ), piece.friction * deep / held ) );

		}

		pressing_push ( touch, change, arm, one, run );

	}

}

void physics::pressing_push ( const soft_spot& touch, stock::vector3 change, stock::vector3 arm, soft_body& one, soft_run& run ) {

	stock::vector3 back = change / -run.slice;
	stock::vector3 turned = stock::cross ( arm, back );

	for ( int32_t c = 0; c < 4; c++ ) {

		soft_point& point = run.points [ touch.points [ c ] ];

		point.at = point.at + change * ( touch.shares [ c ] * point.light );

	}

	one.touched = true;

	if ( !( one.light > 0.0f ) )
		return;

	stock::vector3 center = pose_point ( one.place, one.local_center );
	stock::vector3 spin = one.inertia * turned;

	one.push = one.push + back;
	one.twist = one.twist + turned;
	one.velocity = one.velocity + back * one.light;
	one.spin = one.spin + spin;
	one.place.rotation = frames_integrate ( one.place.rotation, spin, run.slice );
	one.place.position = center + back * ( one.light * run.slice ) - pose_vector ( one.place, one.local_center );

}

float physics::pressing_light ( const soft_body& one, stock::vector3 arm, stock::vector3 way ) {

	stock::vector3 across = stock::cross ( arm, way );

	return one.light + stock::dot ( across, one.inertia * across );

}