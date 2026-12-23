#include "animation/flesh/settling/settling.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"

void animation::settling_open ( const models::model& from, settling_skin& out ) {

	stock::vector3 low { from.low [ 0 ], from.low [ 1 ], from.low [ 2 ] };
	stock::vector3 high { from.high [ 0 ], from.high [ 1 ], from.high [ 2 ] };
	float grid = stock::max ( stock::length ( high - low ) * SETTLING_WELD, SETTLING_SMALL );
	stock::lookup met;

	out = settling_skin ( );
	out.spot_of.fill ( from.vertices.count ( ), 0 );

	for ( int32_t v = 0; v < from.vertices.count ( ); v++ ) {

		const float* at = from.vertices [ v ].position;
		int32_t cell [ 3 ] = { };

		for ( int32_t a = 0; a < 3; a++ )
			cell [ a ] = static_cast < int32_t > ( stock::round ( at [ a ] / grid ) );

		uint64_t key = stock::hash_bytes ( cell, sizeof ( cell ) ) | 1ull;
		int32_t spot = stock::lookup_find ( met, key );

		if ( spot < 0 ) {

			spot = out.spots.count ( );
			out.spots.push ( stock::vector3 { at [ 0 ], at [ 1 ], at [ 2 ] } );
			out.vertex_of.push ( v );
			stock::lookup_set ( met, key, spot );

		}

		out.spot_of [ v ] = spot;

	}

	for ( int32_t i = 0; i + 2 < from.indices.count ( ); i += 3 ) {

		int32_t a = out.spot_of [ static_cast < int32_t > ( from.indices [ i ] ) ];
		int32_t b = out.spot_of [ static_cast < int32_t > ( from.indices [ i + 1 ] ) ];
		int32_t c = out.spot_of [ static_cast < int32_t > ( from.indices [ i + 2 ] ) ];

		if ( a == b || b == c || c == a )
			continue;

		out.corners.push ( a );
		out.corners.push ( b );
		out.corners.push ( c );

	}

}

void animation::settling_shares ( const models::model& from, const settling_skin& skin, int32_t joint, stock::list < float >& out ) {

	stock::list < uint8_t > under;

	under.fill ( from.nodes.count ( ), 0 );
	out.fill ( skin.spots.count ( ), 0.0f );

	for ( int32_t n = 0; n < from.nodes.count ( ); n++ ) {

		int32_t at = n;

		for ( int32_t depth = 0; depth < MODEL_DEPTH_MOST && at >= 0 && at != joint; depth++ )
			at = from.nodes [ at ].parent;

		under [ n ] = at == joint ? 1 : 0;

	}

	for ( int32_t s = 0; s < skin.spots.count ( ); s++ ) {

		int32_t vertex = skin.vertex_of [ s ];

		if ( vertex >= from.binds.count ( ) )
			continue;

		const models::model_bind& bind = from.binds [ vertex ];

		if ( bind.skin < 0 || bind.skin >= from.skins.count ( ) )
			continue;

		const stock::list < int32_t >& joints = from.skins [ bind.skin ].joints;
		float share = 0.0f;
		float total = 0.0f;

		for ( int32_t k = 0; k < MODEL_INFLUENCES; k++ ) {

			int32_t one = bind.joints [ k ];

			if ( !( bind.weights [ k ] > 0.0f ) || one < 0 || one >= joints.count ( ) || joints [ one ] < 0 || joints [ one ] >= under.count ( ) )
				continue;

			total += bind.weights [ k ];
			share += under [ joints [ one ] ] ? bind.weights [ k ] : 0.0f;

		}

		out [ s ] = total > 0.0f ? share / total : 0.0f;

	}

}

void animation::settling_loosen ( const settling_skin& skin, const stock::list < float >& shares, stock::list < float >& out ) {

	stock::list < float > before;

	out.resize ( shares.count ( ) );

	for ( int32_t s = 0; s < shares.count ( ); s++ )
		out [ s ] = stock::clamp ( 4.0f * shares [ s ] * ( 1.0f - shares [ s ] ), 0.0f, 1.0f );

	for ( int32_t round = 0; round < SETTLING_SPREAD; round++ ) {

		before = out;

		for ( int32_t c = 0; c < skin.corners.count ( ); c += 3 ) {

			float most = 0.0f;

			for ( int32_t k = 0; k < 3; k++ )
				most = stock::max ( most, before [ skin.corners [ c + k ] ] );

			for ( int32_t k = 0; k < 3; k++ )
				out [ skin.corners [ c + k ] ] = stock::max ( out [ skin.corners [ c + k ] ], most * 0.5f );

		}

	}

}

bool animation::settling_region_open ( const models::model& from, const settling_skin& skin, int32_t joint, settling_region& out ) {

	stock::list < float > shares;
	stock::list < float > loose;
	stock::list < int32_t > local;
	stock::vector3 child;
	int32_t children = 0;

	out = settling_region ( );
	settling_shares ( from, skin, joint, shares );
	settling_loosen ( skin, shares, loose );
	local.fill ( skin.spots.count ( ), -1 );

	for ( int32_t s = 0; s < skin.spots.count ( ); s++ ) {

		if ( loose [ s ] <= SETTLING_LOOSE )
			continue;

		local [ s ] = out.spots.count ( );
		out.spots.push ( s );

	}

	out.moving = out.spots.count ( );

	if ( out.moving < SETTLING_LEAST )
		return false;

	for ( int32_t c = 0; c < skin.corners.count ( ); c += 3 ) {

		bool near = false;

		for ( int32_t k = 0; k < 3; k++ )
			near = near || loose [ skin.corners [ c + k ] ] > SETTLING_LOOSE;

		for ( int32_t k = 0; k < 3 && near; k++ ) {

			int32_t spot = skin.corners [ c + k ];

			if ( local [ spot ] < 0 ) {

				local [ spot ] = out.spots.count ( );
				out.spots.push ( spot );

			}

			out.corners.push ( local [ spot ] );

		}

	}

	stock::matrix4 world = from.nodes [ joint ].rest_world;
	int32_t parent = from.nodes [ joint ].parent;

	out.joint = joint;
	out.pivot = stock::transform_point ( world, stock::vector3 { 0.0f, 0.0f, 0.0f } );

	if ( parent >= 0 ) {

		stock::matrix3 above = stock::upper ( from.nodes [ parent ].rest_world );

		for ( stock::vector3& column : above.columns )
			column = stock::normalize ( column );

		out.parent = stock::from_matrix ( above );

	}

	for ( int32_t i = 0; i < out.spots.count ( ); i++ ) {

		int32_t spot = out.spots [ i ];
		int32_t vertex = skin.vertex_of [ spot ];
		stock::matrix3 unbound;

		if ( vertex < from.binds.count ( ) )
			settling_unbind ( from, from.binds [ vertex ], unbound );

		out.rest.push ( skin.spots [ spot ] );
		out.shares.push ( shares [ spot ] );
		out.loose.push ( i < out.moving ? loose [ spot ] : 0.0f );
		out.unbound.push ( unbound );
		out.reach = stock::max ( out.reach, stock::length ( skin.spots [ spot ] - out.pivot ) );

		if ( shares [ spot ] > 0.5f ) {

			child = child + ( skin.spots [ spot ] - out.pivot );
			children++;

		}

	}

	out.along = children > 0 ? stock::normalize ( child ) : stock::vector3 { 0.0f, 0.0f, 0.0f };
	settling_edges ( out );
	settling_facing ( out, out.rest, out.facing );
	out.fine = settling_fineness ( out );
	out.volume = settling_volume ( out, out.rest );

	return true;

}

bool animation::settling_unbind ( const models::model& from, const models::model_bind& bind, stock::matrix3& out ) {

	stock::matrix3 blended = stock::diagonal ( stock::vector3 { 0.0f, 0.0f, 0.0f } );

	out = stock::matrix3 ( );

	if ( bind.skin < 0 || bind.skin >= from.skins.count ( ) )
		return false;

	const models::model_skin& skin = from.skins [ bind.skin ];

	for ( int32_t k = 0; k < MODEL_INFLUENCES; k++ ) {

		int32_t joint = bind.joints [ k ];

		if ( !( bind.weights [ k ] > 0.0f ) || joint < 0 || joint >= skin.joints.count ( ) || joint >= skin.inverse_binds.count ( ) )
			continue;

		int32_t node = skin.joints [ joint ];

		if ( node >= 0 && node < from.nodes.count ( ) )
			blended = blended + stock::upper ( from.nodes [ node ].rest_world * skin.inverse_binds [ joint ] ) * bind.weights [ k ];

	}

	if ( stock::invert ( blended, out ) )
		return true;

	out = stock::matrix3 ( );

	return false;

}

void animation::settling_edges ( settling_region& of ) {

	stock::lookup sides;
	stock::lookup folds;

	for ( int32_t c = 0; c < of.corners.count ( ); c += 3 ) {

		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t a = of.corners [ c + k ];
			int32_t b = of.corners [ c + ( k + 1 ) % 3 ];
			int32_t far = of.corners [ c + ( k + 2 ) % 3 ];
			uint64_t key = static_cast < uint64_t > ( stock::min ( a, b ) ) << 32 | static_cast < uint64_t > ( stock::max ( a, b ) );
			int32_t other = stock::lookup_find ( sides, key );

			if ( other < 0 ) {

				stock::lookup_set ( sides, key, far );
				of.edges.push ( settling_edge { a, b, stock::length ( of.rest [ b ] - of.rest [ a ] ), SETTLING_STRETCH } );

				continue;

			}

			uint64_t fold = static_cast < uint64_t > ( stock::min ( far, other ) ) << 32 | static_cast < uint64_t > ( stock::max ( far, other ) );

			if ( far == other || stock::lookup_find ( folds, fold ) >= 0 )
				continue;

			stock::lookup_set ( folds, fold, 1 );
			of.edges.push ( settling_edge { far, other, stock::length ( of.rest [ other ] - of.rest [ far ] ), SETTLING_FOLD } );

		}

	}

}

stock::matrix3 animation::settling_turn ( const settling_region& of, stock::quaternion turn ) {

	return stock::rotation_matrix ( stock::normalize ( of.parent * turn * stock::conjugate ( of.parent ) ) );

}

void animation::settling_bend ( const settling_region& of, const stock::matrix3& turned, stock::list < stock::vector3 >& out ) {

	out.resize ( of.rest.count ( ) );

	for ( int32_t i = 0; i < of.rest.count ( ); i++ ) {

		stock::vector3 swung = of.pivot + turned * ( of.rest [ i ] - of.pivot );

		out [ i ] = of.rest [ i ] * ( 1.0f - of.shares [ i ] ) + swung * of.shares [ i ];

	}

}

void animation::settling_run ( const settling_region& of, const stock::matrix3& turned, int32_t rounds, stock::list < stock::vector3 >& at ) {

	stock::list < stock::vector3 > home;
	stock::list < stock::vector3 > pushes;
	stock::list < stock::vector3 > sums;
	stock::list < float > counts;
	stock::vector3 across = stock::normalize ( of.along + turned * of.along );

	settling_bend ( of, turned, home );
	at = home;

	for ( int32_t round = 0; round < rounds; round++ ) {

		settling_lengths ( of, at );
		settling_smooth ( of, home, SETTLING_SMOOTH, sums, counts, at );
		settling_smooth ( of, home, SETTLING_SMOOTH * of.fine, sums, counts, at );
		settling_fill ( of, pushes, at );

		for ( int32_t i = 0; i < of.moving; i++ )
			at [ i ] = at [ i ] + ( home [ i ] - at [ i ] ) * SETTLING_HOME;

		settling_crease ( of, across, at );

	}

	for ( int32_t i = 0; i < SETTLING_FINISHES; i++ )
		settling_smooth ( of, home, SETTLING_FINISH * of.fine, sums, counts, at );

}

void animation::settling_lengths ( const settling_region& of, stock::list < stock::vector3 >& at ) {

	for ( const settling_edge& edge : of.edges ) {

		float first = of.loose [ edge.a ];
		float second = of.loose [ edge.b ];
		stock::vector3 between = at [ edge.b ] - at [ edge.a ];
		float length = stock::length ( between );

		if ( first + second <= 0.0f || length <= SETTLING_SMALL )
			continue;

		float hold = length < edge.length ? edge.hold * SETTLING_GIVE : edge.hold;
		stock::vector3 pull = between * ( ( length - edge.length ) / length * hold / stock::max ( first + second, 1.0f ) );

		at [ edge.a ] = at [ edge.a ] + pull * first;
		at [ edge.b ] = at [ edge.b ] - pull * second;

	}

}

void animation::settling_fill ( const settling_region& of, stock::list < stock::vector3 >& pushes, stock::list < stock::vector3 >& at ) {

	float missing = of.volume - settling_volume ( of, at );
	float total = 0.0f;
	float furthest = 0.0f;

	pushes.fill ( at.count ( ), stock::vector3 { 0.0f, 0.0f, 0.0f } );

	for ( int32_t c = 0; c < of.corners.count ( ); c += 3 ) {

		int32_t a = of.corners [ c ];
		int32_t b = of.corners [ c + 1 ];
		int32_t d = of.corners [ c + 2 ];
		stock::vector3 first = at [ a ] - of.pivot;
		stock::vector3 second = at [ b ] - of.pivot;
		stock::vector3 third = at [ d ] - of.pivot;

		pushes [ a ] = pushes [ a ] + stock::cross ( second, third ) / 6.0f;
		pushes [ b ] = pushes [ b ] + stock::cross ( third, first ) / 6.0f;
		pushes [ d ] = pushes [ d ] + stock::cross ( first, second ) / 6.0f;

	}

	for ( int32_t i = 0; i < of.moving; i++ ) {

		total += of.loose [ i ] * stock::length_squared ( pushes [ i ] );
		furthest = stock::max ( furthest, of.loose [ i ] * stock::length ( pushes [ i ] ) );

	}

	if ( !( total > 0.0f ) || !( furthest > 0.0f ) )
		return;

	float most = of.reach * SETTLING_STEP / furthest;
	float amount = stock::clamp ( missing / total * SETTLING_VOLUME, -most, most );

	for ( int32_t i = 0; i < of.moving; i++ )
		at [ i ] = at [ i ] + pushes [ i ] * ( amount * of.loose [ i ] );

}

void animation::settling_crease ( const settling_region& of, stock::vector3 across, stock::list < stock::vector3 >& at ) {

	for ( int32_t i = 0; i < of.moving; i++ ) {

		float before = stock::dot ( of.rest [ i ] - of.pivot, of.along );
		float now = stock::dot ( at [ i ] - of.pivot, across );
		bool child = of.shares [ i ] > 0.5f;
		bool through = child ? before >= 0.0f && now < 0.0f : before <= 0.0f && now > 0.0f;

		if ( through )
			at [ i ] = at [ i ] - across * ( now * stock::min ( of.loose [ i ] * 2.0f, 1.0f ) );

	}

}

float animation::settling_fineness ( const settling_region& of ) {

	float total = 0.0f;
	int32_t count = 0;

	for ( const settling_edge& edge : of.edges ) {

		if ( edge.hold != SETTLING_STRETCH )
			continue;

		total += edge.length;
		count++;

	}

	if ( total <= 0.0f )
		return 0.0f;

	return stock::clamp ( ( of.reach * static_cast < float > ( count ) / total - SETTLING_COARSE ) / ( SETTLING_FINE - SETTLING_COARSE ), 0.0f, 1.0f );

}

void animation::settling_smooth ( const settling_region& of, const stock::list < stock::vector3 >& home, float share, stock::list < stock::vector3 >& sums, stock::list < float >& counts, stock::list < stock::vector3 >& at ) {

	sums.fill ( at.count ( ), stock::vector3 { 0.0f, 0.0f, 0.0f } );
	counts.fill ( at.count ( ), 0.0f );

	for ( const settling_edge& edge : of.edges ) {

		if ( edge.hold != SETTLING_STRETCH )
			continue;

		sums [ edge.a ] = sums [ edge.a ] + ( at [ edge.b ] - home [ edge.b ] );
		sums [ edge.b ] = sums [ edge.b ] + ( at [ edge.a ] - home [ edge.a ] );
		counts [ edge.a ] += 1.0f;
		counts [ edge.b ] += 1.0f;

	}

	for ( int32_t i = 0; i < of.moving; i++ ) {

		stock::vector3 move = at [ i ] - home [ i ];

		if ( counts [ i ] > 0.0f )
			at [ i ] = at [ i ] + ( sums [ i ] / counts [ i ] - move ) * share;

	}

}

float animation::settling_volume ( const settling_region& of, const stock::list < stock::vector3 >& at ) {

	float total = 0.0f;

	for ( int32_t c = 0; c < of.corners.count ( ); c += 3 ) {

		stock::vector3 first = at [ of.corners [ c ] ] - of.pivot;
		stock::vector3 second = at [ of.corners [ c + 1 ] ] - of.pivot;
		stock::vector3 third = at [ of.corners [ c + 2 ] ] - of.pivot;

		total += stock::dot ( first, stock::cross ( second, third ) );

	}

	return total / 6.0f;

}

void animation::settling_facing ( const settling_region& of, const stock::list < stock::vector3 >& at, stock::list < stock::vector3 >& out ) {

	out.fill ( at.count ( ), stock::vector3 { 0.0f, 0.0f, 0.0f } );

	for ( int32_t c = 0; c < of.corners.count ( ); c += 3 ) {

		stock::vector3 first = at [ of.corners [ c ] ];
		stock::vector3 wide = stock::cross ( at [ of.corners [ c + 1 ] ] - first, at [ of.corners [ c + 2 ] ] - first );

		for ( int32_t k = 0; k < 3; k++ )
			out [ of.corners [ c + k ] ] = out [ of.corners [ c + k ] ] + wide;

	}

}

stock::matrix3 animation::settling_blend ( const settling_region& of, const stock::matrix3& turned, int32_t spot ) {

	return turned * of.shares [ spot ] + stock::matrix3 ( ) * ( 1.0f - of.shares [ spot ] );

}

stock::matrix3 animation::settling_unblend ( const settling_region& of, const stock::matrix3& turned, int32_t spot ) {

	stock::matrix3 blend = settling_blend ( of, turned, spot );
	stock::matrix3 flipped = stock::transpose ( blend );
	stock::matrix3 squared = flipped * blend + stock::matrix3 ( ) * SETTLING_DAMPING;
	stock::matrix3 undone;

	return stock::invert ( squared, undone ) ? undone * flipped : flipped;

}

void animation::settling_moves ( const settling_region& of, stock::quaternion turn, int32_t rounds, stock::list < float >& moves, stock::list < float >& turns, stock::list < stock::vector3 >& shown ) {

	stock::matrix3 turned = settling_turn ( of, turn );
	stock::list < stock::vector3 > home;
	stock::list < stock::vector3 > at;
	stock::list < stock::vector3 > facing;
	stock::list < stock::vector3 > leans;
	stock::list < stock::vector3 > still;
	stock::list < stock::vector3 > sums;
	stock::list < float > counts;

	settling_bend ( of, turned, home );
	settling_run ( of, turned, rounds, at );
	settling_facing ( of, at, facing );
	moves.fill ( of.moving * 3, 0.0f );
	turns.fill ( of.moving * 3, 0.0f );
	shown.clear ( );
	leans.fill ( at.count ( ), stock::vector3 { 0.0f, 0.0f, 0.0f } );
	still = leans;

	for ( int32_t i = 0; i < of.moving; i++ ) {

		stock::matrix3 undone = settling_unblend ( of, turned, i );
		stock::vector3 move = of.unbound [ i ] * ( undone * ( at [ i ] - home [ i ] ) );
		stock::vector3 before = stock::normalize ( of.unbound [ i ] * of.facing [ i ] );
		stock::vector3 after = stock::normalize ( of.unbound [ i ] * ( undone * facing [ i ] ) );

		leans [ i ] = after - before;
		moves [ i * 3 ] = move.x;
		moves [ i * 3 + 1 ] = move.y;
		moves [ i * 3 + 2 ] = move.z;
		shown.push ( at [ i ] - home [ i ] );

	}

	for ( int32_t i = 0; i < SETTLING_LEANS; i++ )
		settling_smooth ( of, still, SETTLING_FINISH * of.fine, sums, counts, leans );

	for ( int32_t i = 0; i < of.moving; i++ ) {

		turns [ i * 3 ] = leans [ i ].x;
		turns [ i * 3 + 1 ] = leans [ i ].y;
		turns [ i * 3 + 2 ] = leans [ i ].z;

	}

}