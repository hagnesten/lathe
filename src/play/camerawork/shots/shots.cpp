#include "play/camerawork/shots/shots.h"
#include "play/drawing/drawing.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/links/smoothing/smoothing.h"
#include "world/queries/queries.h"
#include "world/resources/resources.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void play::shots_add ( world::schedule& plan, const world::type_registry* types ) {

	if ( world::schedule_find ( plan, SHOTS_SYSTEM ) >= 0 )
		return;

	world::system_record made;

	made.name = stock::text ( SHOTS_SYSTEM );
	made.when = world::phase::AFTER_TICK;
	made.run = shots_tick;
	made.module = -1;
	made.reads.push ( types->tick );
	made.reads.push ( types->camera_2d );
	made.reads.push ( types->camera_3d );
	made.reads.push ( types->camera_picture );
	made.writes.push ( types->shot );
	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::shots_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	float step = shots_step_of ( in );

	shots_advance ( in, in.types.camera_2d, step );
	shots_advance ( in, in.types.camera_3d, step );

}

float play::shots_step_of ( const world::world& in ) {

	const uint8_t* ticked = world::resource_read ( in, in.types.tick );
	double step = SHOTS_STEP;

	if ( ticked )
		stock::bytes_copy ( &step, ticked, 8 );

	return static_cast < float > ( step );

}

void play::shots_advance ( world::world& in, int32_t cameras, float step ) {

	world::entity best = shots_best ( in, cameras );
	world::entity before = shots_live ( in, cameras );
	lathe::shot next;
	bool held = shots_read ( in, best, next );

	if ( best != before ) {

		lathe::shot last;
		bool blends = held && next.ease > 0.0f && shots_read ( in, before, last );
		float gone = blends ? shots_ease ( last.passed ) : 1.0f;
		world::query_walk walk;
		world::query_chunk chunk;

		while ( world::query_each ( in, in.types.shot, walk, chunk ) ) {

			for ( int32_t r = 0; r < chunk.count; r++ ) {

				world::entity one = chunk.ids [ r ];
				lathe::shot kept;

				if ( !world::world_has ( in, one, cameras ) || !shots_read ( in, one, kept ) )
					continue;

				kept.share = kept.share * ( 1.0f - gone ) + ( blends && one == before ? gone : 0.0f );
				kept.live = one == best;
				kept.passed = kept.live && !blends ? 1.0f : 0.0f;
				stock::bytes_copy ( world::world_write ( in, one, in.types.shot ), &kept, sizeof ( kept ) );

			}

		}

		shots_read ( in, best, next );

	}

	if ( !held || next.passed >= 1.0f )
		return;

	next.passed = next.ease > step ? stock::min ( next.passed + step / next.ease, 1.0f ) : 1.0f;
	stock::bytes_copy ( world::world_write ( in, best, in.types.shot ), &next, sizeof ( next ) );

}

bool play::shots_read ( const world::world& in, world::entity one, lathe::shot& out ) {

	const uint8_t* cell = world::world_read ( in, one, in.types.shot );

	if ( cell )
		stock::bytes_copy ( &out, cell, sizeof ( out ) );

	return cell != nullptr;

}

world::entity play::shots_best ( world::world& in, int32_t cameras ) {

	world::entity best;
	world::query_walk walk;
	world::query_chunk chunk;
	int32_t highest = 0;
	uint64_t lowest = 0;
	bool filled = false;

	while ( world::query_each ( in, cameras, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			uint64_t key = world::scene_key ( in, one );
			bool whole = shots_whole ( in, one, cameras );
			lathe::shot read;

			if ( cameras == in.types.camera_3d && world::world_has ( in, one, in.types.camera_picture ) )
				continue;

			shots_read ( in, one, read );

			if ( best.valid ( ) && whole == filled && ( read.rank < highest || ( read.rank == highest && key >= lowest ) ) )
				continue;

			if ( best.valid ( ) && filled && !whole )
				continue;

			best = one;
			filled = whole;
			highest = read.rank;
			lowest = key;

		}

	}

	return best;

}

bool play::shots_whole ( const world::world& in, world::entity one, int32_t cameras ) {

	lathe::camera_2d flat;
	lathe::camera_3d lens;

	if ( cameras == in.types.camera_2d )
		return world::cells_read ( in, one, cameras, flat ) && drawing_whole ( flat.view );

	return world::cells_read ( in, one, cameras, lens ) && drawing_whole ( lens.view );

}

world::entity play::shots_live ( world::world& in, int32_t cameras ) {

	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.shot, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::shot read;

			if ( world::world_has ( in, chunk.ids [ r ], cameras ) && shots_read ( in, chunk.ids [ r ], read ) && read.live )
				return chunk.ids [ r ];

		}

	}

	return world::entity ( );

}

float play::shots_ease ( float passed ) {

	float at = stock::clamp ( passed, 0.0f, 1.0f );

	return at * at * ( 3.0f - 2.0f * at );

}

float play::shots_passed_seen ( const world::world& in, float passed, float seconds ) {

	return in.smooth && seconds > 0.0f && passed < 1.0f ? passed - shots_step_of ( in ) * ( 1.0f - in.smooth->blend ) / seconds : passed;

}

play::shot_seen play::shots_seen ( world::world& in, int32_t cameras ) {

	shot_seen made;
	lathe::shot read;

	made.live = shots_best ( in, cameras );

	if ( shots_read ( in, made.live, read ) && read.live )
		made.gone = shots_ease ( shots_passed_seen ( in, read.passed, read.ease ) );

	return made;

}

float play::shots_share ( const world::world& in, const shot_seen& seen, world::entity one ) {

	float share = one == seen.live ? seen.gone : 0.0f;
	lathe::shot read;

	return seen.gone < 1.0f && shots_read ( in, one, read ) ? share + read.share * ( 1.0f - seen.gone ) : share;

}