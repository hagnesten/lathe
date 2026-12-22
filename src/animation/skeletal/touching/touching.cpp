#include "animation/skeletal/touching/touching.h"
#include "animation/skeletal/limbs/limbs.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"

void animation::touching_regions ( const skeleton& bones, const anatomy& body, stock::list < int32_t >& out ) {

	stock::list < int32_t > starts;

	starts.fill ( bones.joints.count ( ), -1 );
	out.fill ( bones.joints.count ( ), -1 );

	auto start = [ & ] ( int32_t joint, int32_t box ) {

		if ( joint >= 0 )
			starts [ joint ] = box;

	};

	start ( body.parts [ ANATOMY_HIPS ], TOUCHING_HIPS );
	start ( body.parts [ ANATOMY_NECK ], TOUCHING_BOXES );
	start ( body.parts [ ANATOMY_HEAD ], TOUCHING_HEAD );

	for ( int32_t joint : body.spine )
		start ( joint, TOUCHING_TRUNK );

	for ( int32_t side = 0; side < 2; side++ ) {

		start ( body.parts [ anatomy_part ( side, ANATOMY_SHOULDER ) ], TOUCHING_BOXES );
		start ( body.parts [ anatomy_part ( side, ANATOMY_ARM ) ], TOUCHING_BOXES );
		start ( body.parts [ anatomy_part ( side, ANATOMY_THIGH ) ], TOUCHING_THIGHS + side );
		start ( body.parts [ anatomy_part ( side, ANATOMY_SHIN ) ], TOUCHING_BOXES );

	}

	for ( int32_t joint : bones.order ) {

		int32_t parent = bones.joints [ joint ].parent;

		out [ joint ] = starts [ joint ] >= 0 ? starts [ joint ] : parent >= 0 ? out [ parent ] : -1;

	}

}

int32_t animation::touching_lead ( const anatomy& body, int32_t box ) {

	if ( box == TOUCHING_TRUNK )
		return body.spine.empty ( ) ? -1 : body.spine [ body.spine.count ( ) - 1 ];

	return box == TOUCHING_HIPS ? body.parts [ ANATOMY_HIPS ] : box == TOUCHING_HEAD ? body.parts [ ANATOMY_HEAD ] : body.parts [ anatomy_part ( box - TOUCHING_THIGHS, ANATOMY_THIGH ) ];

}

void animation::touching_shape ( const models::model& from, const skeleton& bones, const anatomy& body, stock::quaternion facing, touch_shape& out ) {

	pose rest;
	stock::list < stock::transform > places;
	stock::list < int32_t > regions;

	out = touch_shape ( );
	skeletons_rest ( bones, rest );
	skeletons_places ( bones, rest, places );
	touching_regions ( bones, body, regions );

	for ( int32_t b = 0; b < TOUCHING_BOXES; b++ )
		out.boxes [ b ].lead = touching_lead ( body, b );

	for ( int32_t side = 0; side < 2; side++ ) {

		int32_t hand = body.parts [ anatomy_part ( side, ANATOMY_HAND ) ];
		int32_t knuckle = body.parts [ anatomy_part ( side, ANATOMY_FINGERS + 2 * ANATOMY_FINGER_JOINTS ) ];

		if ( hand >= 0 && knuckle >= 0 )
			out.palms [ side ] = stock::transform_point ( stock::transform_inverse ( places [ hand ] ), stock::lerp ( places [ hand ].position, places [ knuckle ].position, 0.5f ) );

	}

	for ( const models::model_bind& bind : from.binds ) {

		if ( bind.skin < 0 || bind.skin >= from.skins.count ( ) )
			continue;

		const models::model_skin& skin = from.skins [ bind.skin ];

		for ( int32_t k = 0; k < MODEL_INFLUENCES; k++ ) {

			if ( bind.weights [ k ] < TOUCHING_LEAN || bind.joints [ k ] < 0 || bind.joints [ k ] >= skin.joints.count ( ) )
				continue;

			int32_t joint = skin.joints [ bind.joints [ k ] ];
			int32_t region = joint >= 0 && joint < regions.count ( ) ? regions [ joint ] : -1;

			if ( region < 0 || region >= TOUCHING_BOXES || out.boxes [ region ].lead < 0 )
				continue;

			touch_box& box = out.boxes [ region ];
			stock::matrix4 inverse = bind.joints [ k ] < skin.inverse_binds.count ( ) ? skin.inverse_binds [ bind.joints [ k ] ] : stock::matrix4 ( );
			stock::vector3 held = stock::transform_point ( inverse, { bind.position [ 0 ], bind.position [ 1 ], bind.position [ 2 ] } );
			stock::vector3 at = stock::rotate ( facing, stock::transform_point ( places [ joint ], held ) - places [ box.lead ].position );

			box.low = box.points == 0 ? at : stock::min ( box.low, at );
			box.high = box.points == 0 ? at : stock::max ( box.high, at );
			box.points++;

		}

	}

}

stock::vector3 animation::touching_palm ( const touch_side& of, const stock::list < stock::transform >& places, int32_t side ) {

	return stock::transform_point ( places [ of.body->parts [ anatomy_part ( side, ANATOMY_HAND ) ] ], of.shape->palms [ side ] );

}

float animation::touching_beside ( const touch_box& box, stock::vector3 at ) {

	return stock::length ( at - stock::max ( stock::min ( at, box.high ), box.low ) );

}

stock::vector3 animation::touching_across ( const touch_box& from, const touch_box& to, stock::vector3 at, float size ) {

	auto axis = [ & ] ( float value, float from_low, float from_high, float to_low, float to_high ) {

		float half = stock::max ( ( from_high - from_low ) * 0.5f, TOUCHING_THINNEST );
		float wide = stock::max ( ( to_high - to_low ) * 0.5f, TOUCHING_THINNEST );
		float away = value - ( from_low + from_high ) * 0.5f;
		float past = stock::abs ( away ) - half;
		float laid = past > 0.0f ? wide + past * size : stock::abs ( away ) * wide / half;

		return ( to_low + to_high ) * 0.5f + ( away < 0.0f ? -laid : laid );

	};

	return { axis ( at.x, from.low.x, from.high.x, to.low.x, to.high.x ), axis ( at.y, from.low.y, from.high.y, to.low.y, to.high.y ), axis ( at.z, from.low.z, from.high.z, to.low.z, to.high.z ) };

}

float animation::touching_faded ( float away, float near, float far ) {

	float part = stock::clamp ( ( far - away ) / ( far - near ), 0.0f, 1.0f );

	return part * part * ( 3.0f - 2.0f * part );

}

void animation::touching_lay ( const touch_side& from, const stock::list < stock::transform >& given, const touch_side& to, stock::quaternion facing, float size, float reach, float weight, pose& posed ) {

	stock::list < stock::transform > placed;
	stock::vector3 moved [ 2 ];
	stock::vector3 source [ 2 ];

	skeletons_places ( *to.bones, posed, placed );

	for ( int32_t side = 0; side < 2; side++ ) {

		stock::vector3 palm = touching_palm ( to, placed, side );
		stock::vector3 goals;
		float shares = 0.0f;
		float nearest = 0.0f;

		source [ side ] = touching_palm ( from, given, side );

		for ( int32_t b = 0; b < TOUCHING_BOXES; b++ ) {

			const touch_box& own = from.shape->boxes [ b ];
			const touch_box& other = to.shape->boxes [ b ];

			if ( own.points == 0 || other.points == 0 )
				continue;

			stock::quaternion turn = given [ own.lead ].rotation * stock::conjugate ( ( *from.rest ) [ own.lead ].rotation );
			stock::quaternion other_turn = placed [ other.lead ].rotation * stock::conjugate ( ( *to.rest ) [ other.lead ].rotation );
			stock::vector3 at = stock::rotate ( facing, stock::rotate ( stock::conjugate ( turn ), source [ side ] - given [ own.lead ].position ) );
			float share = touching_faded ( touching_beside ( own, at ), 0.0f, reach * TOUCHING_NEAR );

			goals = goals + ( placed [ other.lead ].position + stock::rotate ( other_turn, touching_across ( own, other, at, size ) ) ) * share;
			shares += share;
			nearest = stock::max ( nearest, share );

		}

		if ( shares > 0.0f )
			moved [ side ] = ( goals / shares - palm ) * nearest;

		source [ side ] = stock::rotate ( facing, source [ side ] );

	}

	stock::vector3 held = source [ 1 ] - source [ 0 ];
	float together = touching_faded ( stock::length ( held ), reach * TOUCHING_HANDS_NEAR, reach * TOUCHING_HANDS_FAR );

	if ( together > 0.0f ) {

		stock::vector3 left = touching_palm ( to, placed, 0 ) + moved [ 0 ];
		stock::vector3 right = touching_palm ( to, placed, 1 ) + moved [ 1 ];
		stock::vector3 closing = ( held * size - ( right - left ) ) * ( 0.5f * together );

		moved [ 0 ] = moved [ 0 ] - closing;
		moved [ 1 ] = moved [ 1 ] + closing;

	}

	for ( int32_t side = 0; side < 2; side++ )
		touching_reach ( to, side, moved [ side ] * weight, posed );

}

void animation::touching_reach ( const touch_side& to, int32_t side, stock::vector3 moved, pose& posed ) {

	limb_links links = { .top = to.body->parts [ anatomy_part ( side, ANATOMY_ARM ) ], .middle = to.body->parts [ anatomy_part ( side, ANATOMY_FOREARM ) ], .end = to.body->parts [ anatomy_part ( side, ANATOMY_HAND ) ] };
	stock::list < stock::transform > placed;

	if ( stock::length ( moved ) < LIMBS_SHORTEST )
		return;

	skeletons_places ( *to.bones, posed, placed );
	limbs_bend ( *to.bones, posed, links, placed [ links.end ].position + moved, { 0.0f, 0.0f, 0.0f }, placed [ links.end ].rotation );

}