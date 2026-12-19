#include "animation/reaching/reaching.h"
#include "animation/affine/affine.h"
#include "animation/bones/bones.h"
#include "animation/channels/channels.h"
#include "world/links/transforms/transforms.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "world/queries/queries.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/memory/bytes/bytes.h"

bool animation::reaching_read ( const world::world& in, world::entity one, reach_goal& out ) {

	const uint8_t* cell = in.types.ik_2d >= 0 ? world::world_read ( in, one, in.types.ik_2d ) : nullptr;
	world::entity target;

	out = reach_goal ( );

	if ( !cell || !bones_is ( in, one ) )
		return false;

	stock::bytes_copy ( &target, cell, 8 );
	stock::bytes_copy ( &out.kind, cell + 8, 4 );
	stock::bytes_copy ( &out.chain, cell + 12, 4 );
	stock::bytes_copy ( &out.iterations, cell + 16, 4 );
	stock::bytes_copy ( &out.weight, cell + 20, 4 );
	stock::bytes_copy ( &out.order, cell + 24, 4 );
	out.flip = cell [ 28 ] != 0;
	out.effector = one;
	out.target = world::world_link ( in, target );
	out.key = world::scene_key ( in, one );
	out.weight = stock::is_finite ( out.weight ) ? stock::clamp ( out.weight, 0.0f, 1.0f ) : 0.0f;

	return out.target.valid ( ) && out.target != one;

}

void animation::reaching_gather ( world::world& in, stock::list < reach_goal >& out ) {

	out.clear ( );

	if ( in.types.ik_2d < 0 )
		return;

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	world::query_add ( all, in.types.ik_2d, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			reach_goal goal;

			if ( reaching_read ( in, chunk.ids [ r ], goal ) )
				out.push ( goal );

		}

	}

	stock::sort_stable ( out, [ ] ( const reach_goal& a, const reach_goal& b ) {

		if ( a.order != b.order )
			return a.order < b.order;

		return a.key < b.key;

	} );

}

int32_t animation::reaching_solve_all ( world::world& in ) {

	stock::list < reach_goal > goals;
	int32_t solved = 0;

	reaching_gather ( in, goals );

	for ( const reach_goal& goal : goals )
		if ( reaching_solve ( in, goal ) )
			solved++;

	return solved;

}

bool animation::reaching_solve ( world::world& in, const reach_goal& goal ) {

	if ( !( goal.weight > 0.0f ) || !world::entities_alive ( in.entities, goal.target ) )
		return false;

	world::placed_transform aimed = world::transforms_world ( in, goal.target );

	if ( goal.kind == TYPES_IK_TWO_BONE )
		return reaching_two_bone ( in, goal, aimed.position.x, aimed.position.y );

	return reaching_ccd ( in, goal, aimed.position.x, aimed.position.y );

}

void animation::reaching_turn ( world::world& in, world::entity bone, float from, float to, float weight ) {

	float change = affine_wrap ( to - from );

	channels_set ( in, bone, CHANNELS_ANGLE, affine_wrap ( from + ( weight >= 1.0f ? change : change * weight ) ) );

}

bool animation::reaching_two_bone ( world::world& in, const reach_goal& goal, double x, double y ) {

	world::entity lower = goal.effector;
	world::entity upper = bones_parent ( in, lower );
	bone_shape shape;
	float from = 0.0f;

	bones_read ( in, lower, shape );

	if ( !upper.valid ( ) ) {

		channels_get ( in, lower, CHANNELS_ANGLE, from );
		reaching_turn ( in, lower, from, bones_aim ( in, lower, static_cast < double > ( shape.length ), 0.0, x, y ), goal.weight );

		return true;

	}

	affine_2d high = bones_place ( in, upper );
	affine_2d low = bones_place ( in, lower );
	double tip_x = 0.0;
	double tip_y = 0.0;

	bones_tip ( in, lower, tip_x, tip_y );

	double first = stock::sqrt ( ( low.x - high.x ) * ( low.x - high.x ) + ( low.y - high.y ) * ( low.y - high.y ) );
	double second = stock::sqrt ( ( tip_x - low.x ) * ( tip_x - low.x ) + ( tip_y - low.y ) * ( tip_y - low.y ) );
	double dx = x - high.x;
	double dy = y - high.y;
	double reach = stock::sqrt ( dx * dx + dy * dy );

	if ( first < 1.0e-9 || second < 1.0e-9 ) {

		channels_get ( in, lower, CHANNELS_ANGLE, from );
		reaching_turn ( in, lower, from, bones_aim ( in, lower, static_cast < double > ( shape.length ), 0.0, x, y ), goal.weight );

		return true;

	}

	reach = stock::clamp ( reach, stock::abs ( first - second ) + 1.0e-9, first + second - 1.0e-9 );

	double cosine = stock::clamp ( ( first * first + reach * reach - second * second ) / ( 2.0 * first * reach ), -1.0, 1.0 );
	double base = dx == 0.0 && dy == 0.0 ? 0.0 : stock::atan2 ( dy, dx );
	double elbow = base + ( goal.flip ? -1.0 : 1.0 ) * stock::acos ( cosine );
	affine_2d back;
	double local_x = 0.0;
	double local_y = 0.0;

	if ( !affine_invert ( high, back ) )
		return false;

	affine_point ( back, low.x, low.y, local_x, local_y );
	channels_get ( in, upper, CHANNELS_ANGLE, from );
	reaching_turn ( in, upper, from, bones_aim ( in, upper, local_x, local_y, high.x + stock::cos ( elbow ) * first, high.y + stock::sin ( elbow ) * first ), goal.weight );
	channels_get ( in, lower, CHANNELS_ANGLE, from );
	reaching_turn ( in, lower, from, bones_aim ( in, lower, static_cast < double > ( shape.length ), 0.0, x, y ), goal.weight );

	return true;

}

int32_t animation::reaching_chain ( const world::world& in, world::entity effector, uint32_t length, world::entity* out ) {

	int32_t count = 0;
	int32_t most = static_cast < int32_t > ( stock::clamp < uint32_t > ( length, 1u, REACHING_CHAIN_MOST ) );

	for ( world::entity at = effector; at.valid ( ) && count < most; at = bones_parent ( in, at ) )
		out [ count++ ] = at;

	return count;

}

bool animation::reaching_ccd ( world::world& in, const reach_goal& goal, double x, double y ) {

	world::entity chain [ REACHING_CHAIN_MOST ];
	float before [ REACHING_CHAIN_MOST ] = { };
	int32_t count = reaching_chain ( in, goal.effector, goal.chain, chain );
	int32_t rounds = static_cast < int32_t > ( stock::min < uint32_t > ( goal.iterations, REACHING_ITERATIONS_MOST ) );
	double tip_x = 0.0;
	double tip_y = 0.0;

	for ( int32_t j = 0; j < count; j++ )
		channels_get ( in, chain [ j ], CHANNELS_ANGLE, before [ j ] );

	for ( int32_t round = 0; round < rounds; round++ ) {

		bool close = false;

		for ( int32_t j = 0; j < count && !close; j++ ) {

			affine_2d at = bones_place ( in, chain [ j ] );
			float angle = 0.0f;

			bones_tip ( in, goal.effector, tip_x, tip_y );

			double miss_x = tip_x - x;
			double miss_y = tip_y - y;

			if ( miss_x * miss_x + miss_y * miss_y < REACHING_TOLERANCE * REACHING_TOLERANCE ) {

				close = true;

				continue;

			}

			double now_x = tip_x - at.x;
			double now_y = tip_y - at.y;
			double want_x = x - at.x;
			double want_y = y - at.y;

			if ( ( now_x == 0.0 && now_y == 0.0 ) || ( want_x == 0.0 && want_y == 0.0 ) )
				continue;

			float turn = affine_wrap ( static_cast < float > ( stock::atan2 ( want_y, want_x ) - stock::atan2 ( now_y, now_x ) ) );

			channels_get ( in, chain [ j ], CHANNELS_ANGLE, angle );
			channels_set ( in, chain [ j ], CHANNELS_ANGLE, affine_wrap ( angle + turn ) );

		}

		if ( close )
			break;

	}

	if ( goal.weight < 1.0f ) {

		for ( int32_t j = 0; j < count; j++ ) {

			float solved = 0.0f;

			channels_get ( in, chain [ j ], CHANNELS_ANGLE, solved );
			reaching_turn ( in, chain [ j ], before [ j ], solved, goal.weight );

		}

	}

	return count > 0;

}