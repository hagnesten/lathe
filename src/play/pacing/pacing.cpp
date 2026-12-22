#include "play/pacing/pacing.h"
#include "play/characters/characters.h"
#include "world/queries/queries.h"
#include "world/resources/resources.h"
#include "world/store/store.h"
#include "world/links/transforms/transforms.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"

void play::pacing_tick ( world::world& in ) {

	if ( in.types.pace_3d < 0 || in.types.skeleton_3d < 0 )
		return;

	stock::list < world::entity > paced;
	stock::list < stock::vector3d > eyes;
	stock::list < pacing_one > ones;
	lathe::pace_budget budget;
	lathe::tick now;

	characters_gather ( in, in.types.pace_3d, paced );

	if ( paced.empty ( ) )
		return;

	pacing_eyes ( in, eyes );

	for ( int32_t p = 0; p < paced.count ( ); p++ ) {

		const animation::shelf_model* model = characters_model ( in, paced [ p ] );
		pacing_one made;

		if ( !model || model->failed || !world::cells_read ( in, paced [ p ], in.types.pace_3d, made.kept ) )
			continue;

		stock::vector3d at = world::transforms_world ( in, paced [ p ] ).position;

		made.one = paced [ p ];
		made.place = p;
		made.joints = model->bones.joints.count ( );

		for ( int32_t e = 0; e < eyes.count ( ); e++ ) {

			stock::vector3d apart = at - eyes [ e ];
			float away = stock::sqrt ( static_cast < float > ( apart.x * apart.x + apart.y * apart.y + apart.z * apart.z ) );

			made.away = e == 0 ? away : stock::min ( made.away, away );

		}

		bool busy = pacing_busy ( in, made.one );

		made.slowest = busy ? 1 : stock::clamp ( made.kept.slowest, 1, PACING_SLOWEST_MOST );
		made.kept.every = busy ? 1 : pacing_every ( made.kept, made.away );
		ones.push ( made );

	}

	if ( world::cells_resource ( in, in.types.pace_budget, budget ) && budget.joints > 0 )
		pacing_share ( in, budget.joints, ones );

	world::cells_resource ( in, in.types.tick, now );

	for ( pacing_one& one : ones ) {

		lathe::pace_3d& kept = one.kept;
		int32_t phase = static_cast < int32_t > ( ( now.number + one.place ) % kept.every );
		bool fresh = kept.span == 0;

		if ( fresh || phase == 0 || kept.since + 1 >= kept.every * 2 ) {

			kept.passed = fresh ? 1 : kept.since + 1;
			kept.shown = fresh ? 1.0f : stock::min ( static_cast < float > ( kept.passed ) / static_cast < float > ( kept.span ), 1.0f );
			kept.since = 0;
			kept.span = kept.every - phase;

		} else {

			kept.since++;

		}

		world::cells_write ( in, one.one, in.types.pace_3d, kept );

	}

}

void play::pacing_eyes ( world::world& in, stock::list < stock::vector3d >& out ) {

	world::query_walk walk;
	world::query_chunk chunk;

	out.clear ( );

	while ( in.types.camera_3d >= 0 && world::query_each ( in, in.types.camera_3d, walk, chunk ) )
		for ( int32_t r = 0; r < chunk.count; r++ )
			out.push ( world::transforms_world ( in, chunk.ids [ r ] ).position );

}

int32_t play::pacing_every ( const lathe::pace_3d& kept, float away ) {

	int32_t slowest = stock::clamp ( kept.slowest, 1, PACING_SLOWEST_MOST );

	if ( away <= kept.near )
		return 1;

	if ( away >= kept.far )
		return slowest;

	return 1 + static_cast < int32_t > ( static_cast < float > ( slowest - 1 ) * ( away - kept.near ) / ( kept.far - kept.near ) );

}

bool play::pacing_busy ( const world::world& in, world::entity one ) {

	lathe::ragdoll_3d doll;

	if ( !world::cells_read ( in, one, in.types.ragdoll_3d, doll ) )
		return false;

	return doll.active || doll.ragdolled || doll.faded < doll.recover || world::store_size ( in.data, world::cells_handle ( doll.reaction ) ) > 0;

}

void play::pacing_share ( world::world& in, int32_t joints, stock::list < pacing_one >& ones ) {

	stock::list < world::entity > every;
	stock::list < int32_t > far;
	float room = static_cast < float > ( joints );
	bool slower = true;

	characters_gather ( in, in.types.animator_3d, every );

	for ( world::entity one : every ) {

		const animation::shelf_model* model = characters_model ( in, one );

		if ( model && !model->failed && !world::world_has ( in, one, in.types.pace_3d ) )
			room -= static_cast < float > ( model->bones.joints.count ( ) );

	}

	for ( int32_t i = 0; i < ones.count ( ); i++ ) {

		room -= static_cast < float > ( ones [ i ].joints ) / static_cast < float > ( ones [ i ].kept.every );
		far.push ( i );

	}

	stock::sort_stable ( far, [ & ] ( int32_t a, int32_t b ) {

		return ones [ a ].away > ones [ b ].away;

	} );

	while ( slower && room < 0.0f ) {

		slower = false;

		for ( int32_t f = 0; f < far.count ( ) && room < 0.0f; f++ ) {

			pacing_one& one = ones [ far [ f ] ];
			int32_t next = stock::min ( one.kept.every * 2, one.slowest );

			if ( next == one.kept.every )
				continue;

			room += static_cast < float > ( one.joints ) * ( 1.0f / static_cast < float > ( one.kept.every ) - 1.0f / static_cast < float > ( next ) );
			one.kept.every = next;
			slower = true;

		}

	}

}

bool play::pacing_poses ( const world::world& in, world::entity one, world::entity only ) {

	lathe::pace_3d kept;

	return ( only.valid ( ) && one == only ) || !world::cells_read ( in, one, in.types.pace_3d, kept ) || kept.since == 0;

}

float play::pacing_step ( const world::world& in, world::entity one, float step ) {

	lathe::pace_3d kept;

	return world::cells_read ( in, one, in.types.pace_3d, kept ) ? step * static_cast < float > ( stock::max ( kept.passed, 1 ) ) : step;

}

float play::pacing_blend ( const world::world& in, world::entity one, float part ) {

	lathe::pace_3d kept;

	if ( !world::cells_read ( in, one, in.types.pace_3d, kept ) || kept.span <= 1 )
		return part;

	return stock::min ( ( static_cast < float > ( kept.since ) + part ) / static_cast < float > ( kept.span ), 1.0f );

}

void play::pacing_wake ( world::world& in ) {

	stock::list < world::entity > paced;

	if ( in.types.pace_3d < 0 )
		return;

	characters_gather ( in, in.types.pace_3d, paced );

	for ( world::entity one : paced ) {

		lathe::pace_3d kept;

		world::cells_read ( in, one, in.types.pace_3d, kept );
		kept.since = 0;
		kept.span = 1;
		world::cells_write ( in, one, in.types.pace_3d, kept );

	}

}