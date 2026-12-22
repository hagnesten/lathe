#include "animation/skeletal/poses/poses.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"

stock::quaternion animation::poses_turn ( stock::quaternion a, stock::quaternion b, float amount ) {

	if ( amount <= 0.0f )
		return a;

	if ( amount >= 1.0f )
		return b;

	return stock::nlerp ( a, b, amount );

}

void animation::poses_blend ( pose& into, const pose& toward, float amount, const stock::list < float >* mask ) {

	int32_t joints = stock::min ( into.locals.count ( ), toward.locals.count ( ) );

	if ( amount <= 0.0f )
		return;

	for ( int32_t j = 0; j < joints; j++ ) {

		float share = mask && j < mask->count ( ) ? amount * ( *mask ) [ j ] : amount;

		if ( share <= 0.0f )
			continue;

		stock::transform& one = into.locals [ j ];
		const stock::transform& other = toward.locals [ j ];

		if ( share >= 1.0f ) {

			one = other;

			continue;

		}

		one.position = one.position + ( other.position - one.position ) * share;
		one.rotation = poses_turn ( one.rotation, other.rotation, share );
		one.scale = one.scale + ( other.scale - one.scale ) * share;

	}

	if ( mask )
		return;

	int32_t weights = stock::min ( into.weights.count ( ), toward.weights.count ( ) );

	for ( int32_t w = 0; w < weights; w++ )
		into.weights [ w ] = amount >= 1.0f ? toward.weights [ w ] : into.weights [ w ] + ( toward.weights [ w ] - into.weights [ w ] ) * amount;

}

void animation::poses_add ( pose& into, const pose& additive, float amount, const stock::list < float >* mask ) {

	int32_t joints = stock::min ( into.locals.count ( ), additive.locals.count ( ) );

	if ( amount <= 0.0f )
		return;

	for ( int32_t j = 0; j < joints; j++ ) {

		float share = mask && j < mask->count ( ) ? amount * ( *mask ) [ j ] : amount;

		if ( share <= 0.0f )
			continue;

		stock::transform& one = into.locals [ j ];
		const stock::transform& extra = additive.locals [ j ];
		stock::quaternion turn = share >= 1.0f ? extra.rotation : stock::nlerp ( stock::quaternion ( ), extra.rotation, share );

		one.position = one.position + extra.position * share;
		one.rotation = stock::normalize ( turn * one.rotation );
		one.scale = one.scale * ( stock::vector3 { 1.0f, 1.0f, 1.0f } + ( extra.scale - stock::vector3 { 1.0f, 1.0f, 1.0f } ) * share );

	}

	if ( mask )
		return;

	int32_t weights = stock::min ( into.weights.count ( ), additive.weights.count ( ) );

	for ( int32_t w = 0; w < weights; w++ )
		into.weights [ w ] += additive.weights [ w ] * amount;

}

void animation::poses_difference ( const pose& value, const pose& reference, pose& out ) {

	int32_t joints = stock::min ( value.locals.count ( ), reference.locals.count ( ) );
	int32_t weights = stock::min ( value.weights.count ( ), reference.weights.count ( ) );

	out.locals.resize ( joints );
	out.weights.resize ( weights );

	for ( int32_t j = 0; j < joints; j++ ) {

		const stock::transform& now = value.locals [ j ];
		const stock::transform& base = reference.locals [ j ];
		stock::transform& made = out.locals [ j ];

		made.position = now.position - base.position;
		made.rotation = stock::normalize ( now.rotation * stock::conjugate ( base.rotation ) );
		made.scale = {

			base.scale.x != 0.0f ? now.scale.x / base.scale.x : 1.0f,
			base.scale.y != 0.0f ? now.scale.y / base.scale.y : 1.0f,
			base.scale.z != 0.0f ? now.scale.z / base.scale.z : 1.0f

		};

	}

	for ( int32_t w = 0; w < weights; w++ )
		out.weights [ w ] = value.weights [ w ] - reference.weights [ w ];

}

void animation::poses_mask ( const skeleton& on, const stock::list < stock::text >& names, stock::list < float >& out ) {

	out.clear ( );
	out.fill ( on.joints.count ( ), names.empty ( ) ? 1.0f : 0.0f );

	for ( const stock::text& name : names ) {

		int32_t top = skeletons_find ( on, name.get ( ) );

		if ( top < 0 )
			continue;

		for ( int32_t j = 0; j < on.joints.count ( ); j++ )
			if ( skeletons_above ( on, top, j ) )
				out [ j ] = 1.0f;

	}

}

void animation::poses_copy ( const pose& from, pose& into ) {

	into.locals.resize ( from.locals.count ( ) );
	into.weights.resize ( from.weights.count ( ) );
	stock::bytes_copy ( into.locals.data ( ), from.locals.data ( ), static_cast < int64_t > ( from.locals.count ( ) ) * SKELETONS_TRANSFORM_BYTES );
	stock::bytes_copy ( into.weights.data ( ), from.weights.data ( ), static_cast < int64_t > ( from.weights.count ( ) ) * 4 );

}