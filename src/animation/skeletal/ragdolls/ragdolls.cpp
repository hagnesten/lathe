#include "animation/skeletal/ragdolls/ragdolls.h"
#include "animation/skeletal/limbs/limbs.h"
#include "physics/dynamics/joints/joints.h"
#include "stock/formats/json/json.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool animation::ragdolls_plan_make ( const shelf_model& model, float mass, ragdoll_plan& out ) {

	stock::list < bone_capsule > bones;
	float volume = 0.0f;

	out = ragdoll_plan ( );
	out.mass = mass > 0.0f ? mass : 70.0f;
	hitboxes_bones ( model, bones );

	float sole = ragdolls_sole ( model );

	for ( const bone_capsule& bone : bones ) {

		float length = stock::length ( bone.b - bone.a );

		if ( length < HITBOXES_LEAST_LENGTH || out.parts.count ( ) >= RAGDOLLS_PARTS_MOST )
			continue;

		ragdoll_part made;

		made.joint = bone.joint;
		made.a = bone.a;
		made.b = bone.b;
		made.radius = bone.radius;
		ragdolls_stand ( model, sole, made );
		made.mass = stock::pi_float * made.radius * made.radius * ( stock::length ( made.b - made.a ) + made.radius * 4.0f / 3.0f );
		volume += made.mass;
		out.parts.push ( made );

	}

	if ( out.parts.empty ( ) || !( volume > 0.0f ) )
		return false;

	for ( ragdoll_part& part : out.parts )
		part.mass = out.mass * part.mass / volume;

	ragdolls_plan_finish ( model, out );

	return true;

}

float animation::ragdolls_sole ( const shelf_model& model ) {

	float sole = 0.0f;
	bool any = false;

	for ( const shelf_bone& sized : model.sizes ) {

		float low = 0.0f;
		float high = 0.0f;

		if ( !ragdolls_upright ( model, sized.joint, low, high ) )
			continue;

		sole = any ? stock::min ( sole, low ) : low;
		any = true;

	}

	return sole;

}

bool animation::ragdolls_upright ( const shelf_model& model, int32_t joint, float& low, float& high ) {

	pose rest;
	stock::list < stock::transform > places;
	bool any = false;

	skeletons_rest ( model.bones, rest );
	skeletons_places ( model.bones, rest, places );

	for ( const shelf_bone& sized : model.sizes ) {

		if ( sized.joint != joint || sized.points <= 0 || joint < 0 || joint >= places.count ( ) )
			continue;

		for ( int32_t corner = 0; corner < 8; corner++ ) {

			stock::vector3 spot = { corner & 1 ? sized.high.x : sized.low.x, corner & 2 ? sized.high.y : sized.low.y, corner & 4 ? sized.high.z : sized.low.z };
			float at = stock::transform_point ( places [ joint ], spot ).y;

			low = any ? stock::min ( low, at ) : at;
			high = any ? stock::max ( high, at ) : at;
			any = true;

		}

	}

	return any;

}

void animation::ragdolls_stand ( const shelf_model& model, float sole, ragdoll_part& part ) {

	pose rest;
	stock::list < stock::transform > places;
	float low = 0.0f;
	float high = 0.0f;

	skeletons_rest ( model.bones, rest );
	skeletons_places ( model.bones, rest, places );

	stock::vector3 a = stock::transform_point ( places [ part.joint ], part.a );
	stock::vector3 b = stock::transform_point ( places [ part.joint ], part.b );

	if ( stock::min ( a.y, b.y ) - part.radius >= sole || !ragdolls_upright ( model, part.joint, low, high ) )
		return;

	stock::transform back = stock::transform_inverse ( places [ part.joint ] );

	part.radius = stock::clamp ( ( high - low ) * 0.5f, HITBOXES_LEAST_RADIUS, part.radius );
	a.y = stock::max ( a.y, sole + part.radius );
	b.y = stock::max ( b.y, sole + part.radius );
	part.a = stock::transform_point ( back, a );
	part.b = stock::transform_point ( back, b );

}

void animation::ragdolls_plan_finish ( const shelf_model& model, ragdoll_plan& plan ) {

	pose rest;
	stock::list < stock::transform > places;

	skeletons_rest ( model.bones, rest );
	skeletons_places ( model.bones, rest, places );

	for ( ragdoll_part& part : plan.parts ) {

		part.parent = -1;

		for ( int32_t joint = model.bones.joints [ part.joint ].parent; joint >= 0 && part.parent < 0; joint = model.bones.joints [ joint ].parent )
			for ( int32_t p = 0; p < plan.parts.count ( ) && part.parent < 0; p++ )
				if ( plan.parts [ p ].joint == joint )
					part.parent = p;

		if ( part.parent < 0 ) {

			part.rest = stock::quaternion ( );

			continue;

		}

		const ragdoll_part& above = plan.parts [ part.parent ];
		stock::transform parent_body = stock::transform_combine ( places [ above.joint ], ragdolls_frame ( above ) );
		stock::quaternion child = stock::transform_combine ( places [ part.joint ], ragdolls_frame ( part ) ).rotation;

		part.rest = stock::normalize ( stock::conjugate ( parent_body.rotation ) * child );
		part.anchor = stock::transform_point ( stock::transform_inverse ( parent_body ), places [ part.joint ].position );

	}

}

bool animation::ragdolls_read ( const char* letters, int32_t size, const shelf_model& model, ragdoll_plan& out, stock::text& why ) {

	stock::json_document json;

	out = ragdoll_plan ( );

	if ( size > RAGDOLLS_FILE_MOST || !stock::json_read ( letters, size, json ) || stock::json_kind_of ( json, 0 ) != stock::json_kind::OBJECT ) {

		why = stock::text ( "the ragdoll cannot be read" );

		return false;

	}

	int32_t parts = stock::json_member ( json, 0, "parts" );

	out.mass = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, 0, "mass" ), 70.0 ) );

	for ( int32_t p = 0; stock::json_item ( json, parts, p ) >= 0; p++ ) {

		int32_t node = stock::json_item ( json, parts, p );
		const char* joint = stock::json_text_of ( json, stock::json_member ( json, node, "joint" ) );
		const char* kind = stock::json_text_of ( json, stock::json_member ( json, node, "kind" ) );
		ragdoll_part made;
		stock::vector3* points [ 3 ] = { &made.a, &made.b, &made.axis };
		const char* named [ 3 ] = { "a", "b", "axis" };

		made.joint = joint ? skeletons_find ( model.bones, joint ) : -1;

		if ( made.joint < 0 || out.parts.count ( ) >= RAGDOLLS_PARTS_MOST ) {

			why = stock::text ( stock::writer ( ).add ( "ragdoll part " ).number ( p ).add ( made.joint < 0 ? " names a joint the model does not have" : " is past the 64 a ragdoll takes" ).get ( ) );

			return false;

		}

		for ( int32_t v = 0; v < 3; v++ ) {

			int32_t list = stock::json_member ( json, node, named [ v ] );

			if ( list < 0 )
				continue;

			*points [ v ] = { static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, list, 0 ), 0.0 ) ), static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, list, 1 ), 0.0 ) ), static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, list, 2 ), 0.0 ) ) };

		}

		made.radius = stock::max ( static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "radius" ), 0.05 ) ), HITBOXES_LEAST_RADIUS );
		made.mass = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "mass" ), 1.0 ) );
		made.kind = kind && stock::text ( kind ) == "hinge" ? RAGDOLLS_HINGE : RAGDOLLS_BALL;
		made.lower = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "lower" ), -1.0 ) );
		made.upper = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "upper" ), 1.0 ) );
		made.swing = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "swing" ), RAGDOLLS_SWING ) );
		made.muscle = stock::max ( static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "muscle" ), 1.0 ) ), 0.0f );

		if ( !( made.mass > 0.0f ) || !stock::is_finite ( made.mass ) || !stock::is_finite ( made.radius ) || made.lower > made.upper ) {

			why = stock::text ( stock::writer ( ).add ( "ragdoll part " ).number ( p ).add ( " needs a mass above zero and its lower limit under its upper" ).get ( ) );

			return false;

		}

		out.parts.push ( made );

	}

	if ( out.parts.empty ( ) ) {

		why = stock::text ( "the ragdoll has no parts" );

		return false;

	}

	ragdolls_plan_finish ( model, out );

	return true;

}

void animation::ragdolls_write ( const ragdoll_plan& plan, const shelf_model& model, stock::text& out ) {

	stock::json_writer to;

	to.pretty = true;
	stock::json_begin_object ( to );
	stock::json_key ( to, "mass" );
	stock::json_write_number ( to, plan.mass );
	stock::json_key ( to, "parts" );
	stock::json_begin_list ( to );

	for ( const ragdoll_part& part : plan.parts ) {

		const stock::vector3* points [ 3 ] = { &part.a, &part.b, &part.axis };
		const char* named [ 3 ] = { "a", "b", "axis" };

		stock::json_begin_object ( to );
		stock::json_key ( to, "joint" );
		stock::json_write_text ( to, model.bones.joints [ part.joint ].name.get ( ) );

		for ( int32_t v = 0; v < 3; v++ ) {

			stock::json_key ( to, named [ v ] );
			stock::json_begin_list ( to );
			stock::json_write_number ( to, points [ v ]->x );
			stock::json_write_number ( to, points [ v ]->y );
			stock::json_write_number ( to, points [ v ]->z );
			stock::json_end ( to );

		}

		stock::json_key ( to, "radius" );
		stock::json_write_number ( to, part.radius );
		stock::json_key ( to, "mass" );
		stock::json_write_number ( to, part.mass );
		stock::json_key ( to, "kind" );
		stock::json_write_text ( to, part.kind == RAGDOLLS_HINGE ? "hinge" : "ball" );
		stock::json_key ( to, "lower" );
		stock::json_write_number ( to, part.lower );
		stock::json_key ( to, "upper" );
		stock::json_write_number ( to, part.upper );
		stock::json_key ( to, "swing" );
		stock::json_write_number ( to, part.swing );

		if ( part.muscle != 1.0f ) {

			stock::json_key ( to, "muscle" );
			stock::json_write_number ( to, part.muscle );

		}

		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_end ( to );
	out = stock::text ( to.out.get ( ), to.out.size ( ) );

}

stock::transform animation::ragdolls_frame ( const ragdoll_part& part ) {

	stock::transform made;
	stock::vector3 along = part.b - part.a;

	made.position = ( part.a + part.b ) * 0.5f;

	if ( stock::length_squared ( along ) > HITBOXES_SHORTEST )
		made.rotation = stock::rotation_between ( { 0.0f, 1.0f, 0.0f }, stock::normalize ( along ) );

	return made;

}

stock::transform animation::ragdolls_joint_world ( const ragdoll_part& part, const ragdoll_body& body ) {

	stock::transform placed;

	placed.position = body.position;
	placed.rotation = body.rotation;

	return stock::transform_combine ( placed, stock::transform_inverse ( ragdolls_frame ( part ) ) );

}

void animation::ragdolls_start ( const shelf_model& model, const ragdoll_plan& plan, const pose& posed, const stock::transform& body, stock::vector3 block, ragdoll_state& out ) {

	stock::list < stock::transform > places;

	out.block = block;
	out.bodies.clear ( );
	out.impulses.clear ( );
	skeletons_places ( model.bones, posed, places );

	for ( const ragdoll_part& part : plan.parts ) {

		stock::transform placed = stock::transform_combine ( stock::transform_combine ( body, places [ part.joint ] ), ragdolls_frame ( part ) );
		ragdoll_body made;

		made.position = placed.position;
		made.rotation = stock::normalize ( placed.rotation );
		out.bodies.push ( made );

	}

	out.impulses.fill ( plan.parts.count ( ) * RAGDOLLS_JOINT_FLOATS, 0.0f );

}

void animation::ragdolls_build ( physics::space& space, const ragdoll_plan& plan, const ragdoll_state& state, int32_t frame, uint32_t layer, uint64_t key, stock::list < int32_t >& bodies, stock::list < int32_t >& joints ) {

	bodies.clear ( );
	joints.clear ( );

	for ( int32_t p = 0; p < plan.parts.count ( ) && p < state.bodies.count ( ); p++ ) {

		const ragdoll_part& part = plan.parts [ p ];
		const ragdoll_body& now = state.bodies [ p ];
		physics::body_definition made;

		made.kind = physics::body_kind::DYNAMIC;
		made.frame = frame;
		made.block = state.block;
		made.position = now.position;
		made.rotation = now.rotation;
		made.velocity = now.velocity;
		made.angular_velocity = now.spin;
		made.mass = part.mass;
		made.linear_damping = 0.05f;
		made.angular_damping = 0.8f;
		made.key = key + static_cast < uint64_t > ( p );
		made.collider.kind = physics::shape_kind::CAPSULE;
		made.collider.radius = part.radius;
		made.collider.half_height = stock::length ( part.b - part.a ) * 0.5f;
		made.collider.layer = layer;
		made.collider.friction = 0.8f;
		bodies.push ( physics::space_add_body ( space, made ) );

	}

	for ( int32_t p = 0; p < plan.parts.count ( ) && p < bodies.count ( ); p++ ) {

		const ragdoll_part& part = plan.parts [ p ];

		if ( part.parent < 0 || part.parent >= bodies.count ( ) ) {

			joints.push ( SPACE_NONE );

			continue;

		}

		physics::joint_definition made;
		stock::transform joint = ragdolls_joint_world ( part, state.bodies [ p ] );

		bool hinge = part.kind == RAGDOLLS_HINGE;

		made.kind = hinge ? physics::joint_kind::PER_AXIS : physics::joint_kind::CONE;
		made.a = bodies [ part.parent ];
		made.b = bodies [ p ];
		made.block = state.block;
		made.anchor = joint.position;
		made.axis = stock::rotate ( joint.rotation, hinge ? part.axis : part.b - part.a );
		made.limit = hinge || part.swing > 0.0f;
		made.lower = hinge ? part.lower : -part.swing;
		made.upper = hinge ? part.upper : part.swing;

		if ( hinge ) {

			made.axes.turn [ 0 ] = physics::axis_hold::HELD;
			made.axes.turn [ 1 ] = physics::axis_hold::HELD;
			made.axes.turn [ 2 ] = physics::axis_hold::RANGED;

		} else {

			made.axes.swing [ 0 ] = part.swing;
			made.axes.swing [ 1 ] = part.swing;

		}

		made.collide = false;
		made.key = key + static_cast < uint64_t > ( RAGDOLLS_PARTS_MOST + p );

		int32_t index = physics::space_add_joint ( space, made );
		physics::joint* one = physics::space_joint ( space, index );

		if ( one ) {

			stock::transform frame = ragdolls_frame ( part );

			one->local_anchor_a = part.anchor;
			one->local_anchor_b = stock::transform_point ( stock::transform_inverse ( frame ), { 0.0f, 0.0f, 0.0f } );
			one->frame_b = physics::joints_facing ( stock::rotate ( stock::conjugate ( frame.rotation ), hinge ? part.axis : part.b - part.a ), { 0.0f, 0.0f, 0.0f } );
			one->frame_a = stock::normalize ( part.rest * one->frame_b );

		}

		if ( one && ( p + 1 ) * RAGDOLLS_JOINT_FLOATS <= state.impulses.count ( ) ) {

			stock::list < float* > kept = ragdolls_impulses ( *one );

			for ( int32_t i = 0; i < RAGDOLLS_JOINT_FLOATS; i++ )
				*kept [ i ] = state.impulses [ p * RAGDOLLS_JOINT_FLOATS + i ];

		}

		joints.push ( index );

	}

}

void animation::ragdolls_take ( physics::space& space, const stock::list < int32_t >& bodies, const stock::list < int32_t >& joints, ragdoll_state& state ) {

	const physics::body* first = bodies.empty ( ) ? nullptr : physics::space_body ( space, bodies [ 0 ] );

	if ( first )
		state.block = first->block;

	for ( int32_t p = 0; p < bodies.count ( ) && p < state.bodies.count ( ); p++ ) {

		const physics::body* one = physics::space_body ( space, bodies [ p ] );

		if ( !one )
			continue;

		state.bodies [ p ].position = physics::bodies_pose ( *one, state.block ).position;
		state.bodies [ p ].rotation = stock::normalize ( one->place.rotation );
		state.bodies [ p ].velocity = one->velocity;
		state.bodies [ p ].spin = one->angular_velocity;

	}

	state.impulses.fill ( state.bodies.count ( ) * RAGDOLLS_JOINT_FLOATS, 0.0f );

	for ( int32_t p = 0; p < joints.count ( ); p++ ) {

		physics::joint* one = joints [ p ] >= 0 ? physics::space_joint ( space, joints [ p ] ) : nullptr;

		if ( !one )
			continue;

		stock::list < float* > kept = ragdolls_impulses ( *one );

		for ( int32_t i = 0; i < RAGDOLLS_JOINT_FLOATS; i++ )
			state.impulses [ p * RAGDOLLS_JOINT_FLOATS + i ] = *kept [ i ];

	}

}

stock::list < float* > animation::ragdolls_impulses ( physics::joint& one ) {

	float* const all [ RAGDOLLS_JOINT_FLOATS ] = { &one.linear_impulse.x, &one.linear_impulse.y, &one.linear_impulse.z, &one.side_impulse [ 0 ], &one.side_impulse [ 1 ], &one.swing_high_impulse [ 0 ], &one.lower_impulse, &one.upper_impulse };
	stock::list < float* > out;

	for ( float* each : all )
		out.push ( each );

	return out;

}

void animation::ragdolls_pose ( const shelf_model& model, const ragdoll_plan& plan, const ragdoll_state& state, const stock::transform& body, pose& posed ) {

	stock::list < stock::transform > places;
	stock::list < int32_t > owned;
	stock::transform back = stock::transform_inverse ( body );

	if ( !skeletons_fits ( model.bones, posed ) )
		return;

	places.resize ( model.bones.joints.count ( ) );
	owned.fill ( model.bones.joints.count ( ), -1 );

	for ( int32_t p = 0; p < plan.parts.count ( ) && p < state.bodies.count ( ); p++ )
		owned [ plan.parts [ p ].joint ] = p;

	for ( int32_t joint : model.bones.order ) {

		int32_t parent = model.bones.joints [ joint ].parent;
		stock::transform above = parent >= 0 ? places [ parent ] : stock::transform ( );

		if ( owned [ joint ] >= 0 ) {

			stock::transform placed = stock::transform_combine ( back, ragdolls_joint_world ( plan.parts [ owned [ joint ] ], state.bodies [ owned [ joint ] ] ) );
			stock::transform local = stock::transform_combine ( stock::transform_inverse ( above ), placed );

			posed.locals [ joint ].position = local.position;
			posed.locals [ joint ].rotation = stock::normalize ( local.rotation );

		}

		places [ joint ] = stock::transform_combine ( above, posed.locals [ joint ] );

	}

}

void animation::ragdolls_state_write ( const ragdoll_state& state, stock::list < uint8_t >& out ) {

	uint32_t count = static_cast < uint32_t > ( state.bodies.count ( ) );

	out.clear ( );
	out.add ( reinterpret_cast < const uint8_t* > ( &count ), 4 );

	for ( const ragdoll_body& one : state.bodies ) {

		out.add ( reinterpret_cast < const uint8_t* > ( &one.position ), 12 );
		out.add ( reinterpret_cast < const uint8_t* > ( &one.rotation ), 16 );
		out.add ( reinterpret_cast < const uint8_t* > ( &one.velocity ), 12 );
		out.add ( reinterpret_cast < const uint8_t* > ( &one.spin ), 12 );

	}

	out.add ( reinterpret_cast < const uint8_t* > ( state.impulses.data ( ) ), static_cast < int32_t > ( state.impulses.count ( ) * 4 ) );

	if ( stock::length_squared ( state.block ) > 0.0f )
		out.add ( reinterpret_cast < const uint8_t* > ( &state.block ), 12 );

}

bool animation::ragdolls_state_read ( const uint8_t* bytes, int32_t size, int32_t parts, ragdoll_state& out ) {

	uint32_t count = 0;
	int32_t whole = 4 + parts * ( RAGDOLLS_BODY_FLOATS + RAGDOLLS_JOINT_FLOATS ) * 4;

	out.block = { };
	out.bodies.clear ( );
	out.impulses.clear ( );

	if ( !bytes || size < 4 )
		return false;

	stock::bytes_copy ( &count, bytes, 4 );

	if ( static_cast < int32_t > ( count ) != parts || ( size != whole && size != whole + 12 ) )
		return false;

	if ( size > whole )
		stock::bytes_copy ( &out.block, bytes + whole, 12 );

	out.bodies.resize ( parts );

	for ( int32_t p = 0; p < parts; p++ ) {

		const uint8_t* at = bytes + 4 + p * RAGDOLLS_BODY_FLOATS * 4;
		ragdoll_body& one = out.bodies [ p ];

		stock::bytes_copy ( &one.position, at, 12 );
		stock::bytes_copy ( &one.rotation, at + 12, 16 );
		stock::bytes_copy ( &one.velocity, at + 28, 12 );
		stock::bytes_copy ( &one.spin, at + 40, 12 );

	}

	out.impulses.resize ( parts * RAGDOLLS_JOINT_FLOATS );
	stock::bytes_copy ( out.impulses.data ( ), bytes + 4 + parts * RAGDOLLS_BODY_FLOATS * 4, static_cast < int64_t > ( parts ) * RAGDOLLS_JOINT_FLOATS * 4 );

	return true;

}

int32_t animation::ragdolls_part_near ( const ragdoll_plan& plan, const ragdoll_state& state, stock::vector3 point ) {

	int32_t nearest = -1;
	float best = 0.0f;

	for ( int32_t p = 0; p < plan.parts.count ( ) && p < state.bodies.count ( ); p++ ) {

		stock::transform joint = ragdolls_joint_world ( plan.parts [ p ], state.bodies [ p ] );
		stock::vector3 a = stock::transform_point ( joint, plan.parts [ p ].a );
		stock::vector3 b = stock::transform_point ( joint, plan.parts [ p ].b );
		float gap = stock::length ( point - hitboxes_closest ( a, b, point ) ) - plan.parts [ p ].radius;

		if ( nearest < 0 || gap < best ) {

			best = gap;
			nearest = p;

		}

	}

	return nearest;

}

void animation::ragdolls_react_hit ( const skeleton& bones, const stock::list < stock::transform >& places, int32_t joint, stock::vector3 point, stock::vector3 push, float strength, stock::list < reaction_joint >& state ) {

	float share = strength;

	for ( int32_t step = 0; joint >= 0 && step < RAGDOLLS_REACH; step++ ) {

		stock::vector3 lever = point - places [ joint ].position;
		stock::vector3 spin = stock::cross ( lever, push ) * share;
		bool found = false;

		for ( reaction_joint& one : state ) {

			if ( one.joint == joint ) {

				one.spin = one.spin + spin;
				found = true;

			}

		}

		if ( !found && state.count ( ) < RAGDOLLS_REACTIONS_MOST ) {

			reaction_joint made;

			made.joint = joint;
			made.spin = spin;
			state.push ( made );

		}

		joint = bones.joints [ joint ].parent;
		share *= 0.5f;

	}

}

void animation::ragdolls_react_step ( stock::list < reaction_joint >& state, float stiffness, float damping, float step ) {

	int32_t kept = 0;

	for ( int32_t i = 0; i < state.count ( ); i++ ) {

		reaction_joint one = state [ i ];

		one.spin = one.spin + ( one.turn * -stiffness - one.spin * damping ) * step;
		one.turn = one.turn + one.spin * step;

		if ( stock::length ( one.turn ) < RAGDOLLS_STILL && stock::length ( one.spin ) < RAGDOLLS_STILL * 10.0f )
			continue;

		state [ kept++ ] = one;

	}

	state.cut ( kept );

}

void animation::ragdolls_react_apply ( const skeleton& bones, const stock::list < reaction_joint >& state, pose& posed ) {

	stock::list < stock::transform > places;

	for ( int32_t joint : bones.order ) {

		for ( const reaction_joint& one : state ) {

			float angle = stock::length ( one.turn );

			if ( one.joint != joint || angle < RAGDOLLS_STILL )
				continue;

			skeletons_places ( bones, posed, places );
			limbs_turn ( bones, posed, places, joint, stock::axis_angle ( one.turn / angle, angle ) );

		}

	}

}

void animation::ragdolls_react_write ( const stock::list < reaction_joint >& state, stock::list < uint8_t >& out ) {

	out.clear ( );

	for ( const reaction_joint& one : state ) {

		out.add ( reinterpret_cast < const uint8_t* > ( &one.joint ), 4 );
		out.add ( reinterpret_cast < const uint8_t* > ( &one.turn ), 12 );
		out.add ( reinterpret_cast < const uint8_t* > ( &one.spin ), 12 );

	}

}

bool animation::ragdolls_react_read ( const uint8_t* bytes, int32_t size, stock::list < reaction_joint >& out ) {

	out.clear ( );

	if ( size <= 0 )
		return true;

	if ( !bytes || size % RAGDOLLS_REACTION_BYTES != 0 || size / RAGDOLLS_REACTION_BYTES > RAGDOLLS_REACTIONS_MOST )
		return false;

	for ( int32_t at = 0; at < size; at += RAGDOLLS_REACTION_BYTES ) {

		reaction_joint one;

		stock::bytes_copy ( &one.joint, bytes + at, 4 );
		stock::bytes_copy ( &one.turn, bytes + at + 4, 12 );
		stock::bytes_copy ( &one.spin, bytes + at + 16, 12 );
		out.push ( one );

	}

	return true;

}