#include "animation/skeletal/retargeting/retargeting.h"
#include "animation/skeletal/limbs/limbs.h"
#include "animation/skeletal/poses/poses.h"
#include "animation/skeletal/sampling/sampling.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/strings/writer/writer.h"

void animation::retargeting_end ( const skeleton& bones, const anatomy& body, retarget_end& out ) {

	pose rest;

	out.bones = &bones;
	out.body = &body;
	skeletons_rest ( bones, rest );
	skeletons_places ( bones, rest, out.rest );

	auto apart = [ & ] ( int32_t a, int32_t b ) {

		return stock::length ( out.rest [ body.parts [ anatomy_part ( 0, a ) ] ].position - out.rest [ body.parts [ anatomy_part ( 0, b ) ] ].position );

	};

	out.leg = apart ( ANATOMY_THIGH, ANATOMY_SHIN ) + apart ( ANATOMY_SHIN, ANATOMY_FOOT );

}

float animation::retargeting_heading ( const retarget_end& end ) {

	stock::vector3 left = end.rest [ end.body->parts [ anatomy_part ( 0, ANATOMY_THIGH ) ] ].position - end.rest [ end.body->parts [ anatomy_part ( 1, ANATOMY_THIGH ) ] ].position;

	return stock::atan2 ( -left.z, left.x );

}

bool animation::retargeting_plan ( const skeleton& from, const anatomy& from_body, const skeleton& to, const anatomy& to_body, retarget_plan& out, stock::text& why ) {

	stock::text missing;
	bool whole = anatomy_whole ( from_body, missing );

	if ( !whole || !anatomy_whole ( to_body, missing ) ) {

		why = stock::writer ( ).add ( whole ? "this model" : "the model the clips come from" ).add ( " has no joint marked as the " ).add ( missing ).take ( );

		return false;

	}

	out = retarget_plan ( );
	retargeting_end ( from, from_body, out.from );
	retargeting_end ( to, to_body, out.to );

	if ( !( out.from.leg > LIMBS_SHORTEST ) || !( out.to.leg > LIMBS_SHORTEST ) ) {

		why = stock::text ( "a leg has no length, so clips cannot be sized from one body to the other" );

		return false;

	}

	out.size = out.to.leg / out.from.leg;
	out.facing = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, retargeting_heading ( out.to ) - retargeting_heading ( out.from ) );
	out.links.resize ( to.joints.count ( ) );
	retargeting_trunk ( out );

	for ( int32_t side = 0; side < 2; side++ ) {

		int32_t hand = anatomy_part ( side, ANATOMY_HAND );
		int32_t middle = anatomy_part ( side, ANATOMY_FINGERS + 2 * ANATOMY_FINGER_JOINTS );

		retargeting_limb ( anatomy_part ( side, ANATOMY_SHOULDER ), -1, out );
		retargeting_limb ( anatomy_part ( side, ANATOMY_ARM ), anatomy_part ( side, ANATOMY_FOREARM ), out );
		retargeting_limb ( anatomy_part ( side, ANATOMY_FOREARM ), hand, out );
		retargeting_limb ( hand, middle, out );
		retargeting_limb ( anatomy_part ( side, ANATOMY_THIGH ), anatomy_part ( side, ANATOMY_SHIN ), out );
		retargeting_limb ( anatomy_part ( side, ANATOMY_SHIN ), anatomy_part ( side, ANATOMY_FOOT ), out );
		retargeting_limb ( anatomy_part ( side, ANATOMY_FOOT ), -1, out );
		retargeting_limb ( anatomy_part ( side, ANATOMY_TOE ), -1, out );

		for ( int32_t f = 0; f < 5 * ANATOMY_FINGER_JOINTS; f++ )
			retargeting_limb ( anatomy_part ( side, ANATOMY_FINGERS + f ), f % ANATOMY_FINGER_JOINTS + 1 < ANATOMY_FINGER_JOINTS ? anatomy_part ( side, ANATOMY_FINGERS + f + 1 ) : -1, out );

	}

	return true;

}

void animation::retargeting_trunk ( retarget_plan& into ) {

	const anatomy& from = *into.from.body;
	const anatomy& to = *into.to.body;
	stock::list < int32_t > source;
	stock::list < int32_t > target;
	int32_t top = from.parts [ ANATOMY_NECK ] >= 0 && to.parts [ ANATOMY_NECK ] >= 0 ? ANATOMY_NECK : ANATOMY_HEAD;

	source.push ( from.parts [ ANATOMY_HIPS ] );
	source.add ( from.spine.data ( ), from.spine.count ( ) );
	source.push ( from.parts [ top ] );
	target.push ( to.parts [ ANATOMY_HIPS ] );
	target.add ( to.spine.data ( ), to.spine.count ( ) );
	target.push ( to.parts [ top ] );

	for ( int32_t t = 0; t < target.count ( ); t++ ) {

		float at = static_cast < float > ( t * ( source.count ( ) - 1 ) ) / static_cast < float > ( target.count ( ) - 1 );
		int32_t low = stock::min ( static_cast < int32_t > ( at ), source.count ( ) - 2 );
		retarget_link& link = into.links [ target [ t ] ];

		link.low = source [ low ];
		link.high = source [ low + 1 ];
		link.share = at - static_cast < float > ( low );

	}

	retargeting_limb ( ANATOMY_HEAD, -1, into );

}

void animation::retargeting_limb ( int32_t part, int32_t next, retarget_plan& into ) {

	const anatomy& from = *into.from.body;
	const anatomy& to = *into.to.body;
	int32_t joint = to.parts [ part ];

	if ( joint < 0 || from.parts [ part ] < 0 )
		return;

	retarget_link& link = into.links [ joint ];

	link.low = from.parts [ part ];
	link.high = from.parts [ part ];

	if ( next >= 0 && from.parts [ next ] >= 0 && to.parts [ next ] >= 0 ) {

		stock::vector3 points = into.from.rest [ from.parts [ next ] ].position - into.from.rest [ from.parts [ part ] ].position;

		link.align = limbs_between ( into.to.rest [ to.parts [ next ] ].position - into.to.rest [ joint ].position, stock::rotate ( into.facing, points ) );

		return;

	}

	int32_t held = ( part - ANATOMY_SIDES ) % ANATOMY_SIDE_PARTS;
	int32_t parent = into.to.bones->joints [ joint ].parent;

	if ( part >= ANATOMY_SIDES && ( held >= ANATOMY_FINGERS || held == ANATOMY_HAND ) && parent >= 0 )
		link.align = into.links [ parent ].align;

}

void animation::retargeting_fit ( const body_fit& fit, retarget_plan& into ) {

	const skeleton& bones = *into.to.bones;
	const anatomy& body = *into.to.body;

	into.fit = fit;

	for ( int32_t joint : bones.order ) {

		int32_t parent = bones.joints [ joint ].parent;
		retarget_link& link = into.links [ joint ];

		link.turned = parent >= 0 ? into.links [ parent ].turned : stock::quaternion ( );

		for ( const body_fit_part& one : fit.parts ) {

			if ( body.parts [ one.part ] != joint )
				continue;

			stock::quaternion x = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, stock::radians ( one.turn.x ) );
			stock::quaternion y = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::radians ( one.turn.y ) );
			stock::quaternion z = stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, stock::radians ( one.turn.z ) );

			link.turned = stock::normalize ( link.turned * z * y * x );
			link.weight = one.weight;

		}

	}

}

void animation::retargeting_pose ( const retarget_plan& plan, const pose& from, pose& out ) {

	const skeleton& bones = *plan.to.bones;
	const anatomy& body = *plan.to.body;
	const anatomy& source = *plan.from.body;
	stock::list < stock::transform > given;
	stock::list < stock::transform > placed;

	skeletons_rest ( bones, out );
	skeletons_places ( *plan.from.bones, from, given );
	placed.resize ( bones.joints.count ( ) );

	auto turned = [ & ] ( int32_t joint ) {

		stock::quaternion turn = given [ joint ].rotation * stock::conjugate ( plan.from.rest [ joint ].rotation );

		return stock::normalize ( plan.facing * turn * stock::conjugate ( plan.facing ) );

	};

	auto carried = [ & ] ( int32_t part ) {

		stock::vector3 moved = given [ source.parts [ part ] ].position - plan.from.rest [ source.parts [ part ] ].position;

		moved = stock::rotate ( plan.facing, moved ) * plan.size;

		return plan.to.rest [ body.parts [ part ] ].position + stock::vector3 { moved.x * plan.fit.travel, moved.y, moved.z * plan.fit.travel };

	};

	for ( int32_t joint : bones.order ) {

		int32_t parent = bones.joints [ joint ].parent;
		const retarget_link& link = plan.links [ joint ];
		stock::transform above = parent >= 0 ? placed [ parent ] : stock::transform ( );

		if ( joint == body.parts [ ANATOMY_HIPS ] )
			out.locals [ joint ].position = stock::transform_point ( stock::transform_inverse ( above ), carried ( ANATOMY_HIPS ) + stock::vector3 { 0.0f, plan.fit.rise, 0.0f } );

		if ( link.low >= 0 ) {

			stock::quaternion given_turn = stock::normalize ( stock::conjugate ( above.rotation ) * poses_turn ( turned ( link.low ), turned ( link.high ), link.share ) * link.turned * link.align * plan.to.rest [ joint ].rotation );

			out.locals [ joint ].rotation = link.weight < 1.0f ? poses_turn ( out.locals [ joint ].rotation, given_turn, link.weight ) : given_turn;

		}

		placed [ joint ] = stock::transform_combine ( above, out.locals [ joint ] );

	}

	stock::vector3 out_left = plan.to.rest [ body.parts [ anatomy_part ( 0, ANATOMY_THIGH ) ] ].position - plan.to.rest [ body.parts [ anatomy_part ( 1, ANATOMY_THIGH ) ] ].position;

	out_left = stock::rotate ( turned ( source.parts [ ANATOMY_HIPS ] ), { out_left.x, 0.0f, out_left.z } );
	out_left.y = 0.0f;

	if ( stock::length ( out_left ) > LIMBS_SHORTEST )
		out_left = out_left * ( plan.fit.apart * 0.5f / stock::length ( out_left ) );

	for ( int32_t side = 0; side < 2; side++ ) {

		int32_t foot = anatomy_part ( side, ANATOMY_FOOT );
		stock::vector3 wanted = carried ( foot ) + ( side == 0 ? out_left : -out_left );

		if ( stock::length ( wanted - placed [ body.parts [ foot ] ].position ) > RETARGETING_FOOT_NEAR )
			limbs_two_bone ( bones, out, body.parts [ foot ], wanted, { 0.0f, 0.0f, 0.0f }, 1.0f );

	}

	if ( plan.fit.touch > 0.0f && plan.from_shape.boxes [ TOUCHING_HIPS ].lead >= 0 && plan.to_shape.boxes [ TOUCHING_HIPS ].lead >= 0 ) {

		const touch_side own = { .bones = plan.from.bones, .body = &source, .shape = &plan.from_shape, .rest = &plan.from.rest };
		const touch_side other = { .bones = &bones, .body = &body, .shape = &plan.to_shape, .rest = &plan.to.rest };

		touching_lay ( own, given, other, plan.facing, plan.size, plan.from.leg, plan.fit.touch, out );

	}

}

bool animation::retargeting_clip ( const retarget_plan& plan, const models::model_clip& from, models::model_clip& out, stock::text& why ) {

	int32_t samples = static_cast < int32_t > ( stock::ceil ( from.length * RETARGETING_RATE ) ) + 1;
	pose given;
	pose made;

	if ( samples > RETARGETING_SAMPLES_MOST ) {

		why = stock::writer ( ).add ( "the clip " ).add ( from.name ).add ( " is longer than the ten minutes a borrowed clip may last" ).take ( );

		return false;

	}

	out = models::model_clip ( );
	out.name = from.name;
	out.length = from.length;

	auto channel_add = [ & ] ( int32_t node, int32_t path, int32_t parts ) {

		models::model_channel one;

		one.node = node;
		one.path = path;
		one.parts = parts;
		one.times.reserve ( samples );
		one.values.reserve ( samples * parts );
		out.channels.push ( stock::move ( one ) );

	};

	bool whole = !plan.links.empty ( );

	if ( whole )
		channel_add ( plan.to.body->parts [ ANATOMY_HIPS ], MODEL_MOVE, 3 );

	for ( int32_t j = 0; j < plan.links.count ( ); j++ )
		if ( plan.links [ j ].low >= 0 )
			channel_add ( j, MODEL_TURN, 4 );

	for ( int32_t joint : plan.face.joints ) {

		if ( !whole || plan.links [ joint ].low < 0 )
			channel_add ( joint, MODEL_TURN, 4 );

		if ( !whole || joint != plan.to.body->parts [ ANATOMY_HIPS ] )
			channel_add ( joint, MODEL_MOVE, 3 );

	}

	for ( int32_t j = 0; !plan.face.map.rows.empty ( ) && j < plan.to.bones->joints.count ( ); j++ )
		if ( plan.to.bones->joints [ j ].weights > 0 )
			channel_add ( j, MODEL_WEIGHTS, plan.to.bones->joints [ j ].weights );

	for ( int32_t s = 0; s < samples; s++ ) {

		float time = stock::min ( static_cast < float > ( s ) / RETARGETING_RATE, from.length );

		skeletons_rest ( *plan.from.bones, given );
		sampling_clip ( *plan.from.bones, from, time, given );

		if ( whole )
			retargeting_pose ( plan, given, made );
		else
			skeletons_rest ( *plan.to.bones, made );

		if ( plan.face.to )
			faces_lay ( plan.face, given, made );

		for ( models::model_channel& one : out.channels ) {

			const stock::transform& local = made.locals [ one.node ];

			one.times.push ( time );

			if ( one.path == MODEL_WEIGHTS )
				one.values.add ( made.weights.data ( ) + plan.to.bones->joints [ one.node ].weight_first, one.parts );
			else if ( one.path == MODEL_MOVE )
				one.values.add ( &local.position.x, 3 );
			else
				one.values.add ( &local.rotation.x, 4 );

		}

	}

	return true;

}