#include "play/animating/animating.h"
#include "play/characters/characters.h"
#include "play/gesturing/gesturing.h"
#include "play/pacing/pacing.h"
#include "play/posture/posture.h"
#include "play/cels/playing/playing.h"
#include "play/roving/roving.h"
#include "play/shaping/shaping.h"
#include "play/striding/striding.h"
#include "play/tying/tying.h"
#include "play/sloshing/sloshing.h"
#include "play/trailing/trailing.h"
#include "play/swaying/swaying.h"
#include "play/wearing/wearing.h"
#include "play/ragdolling/ragdolling.h"
#include "play/stepping/stepping.h"
#include "animation/reaching/reaching.h"
#include "animation/posing/posing.h"
#include "world/queries/queries.h"
#include "world/resources/resources.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"

void play::animating_add ( world::schedule& plan ) {

	if ( world::schedule_find ( plan, ANIMATING_SYSTEM ) >= 0 )
		return;

	world::system_record made;

	made.name = stock::text ( ANIMATING_SYSTEM );
	made.when = world::phase::TICK;
	made.run = animating_tick;
	made.module = -1;
	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::animating_pages ( world::world& in, float step ) {

	if ( in.types.flipbook < 0 )
		return;

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	world::query_add ( all, in.types.flipbook, world::query_access::WRITE );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			uint8_t* cell = world::world_write ( in, one, in.types.flipbook );
			uint32_t first = 0;
			uint32_t count = 1;
			float rate = 0.0f;
			float time = 0.0f;

			if ( !cell )
				continue;

			stock::bytes_copy ( &first, cell, 4 );
			stock::bytes_copy ( &count, cell + 4, 4 );
			stock::bytes_copy ( &rate, cell + 8, 4 );
			stock::bytes_copy ( &time, cell + 12, 4 );

			if ( cell [ 17 ] != 0 ) {

				time += step;
				stock::bytes_copy ( cell + 12, &time, 4 );

			}

			uint32_t frame = animating_page ( first, count, rate, time, cell [ 16 ] != 0 );

			if ( in.types.sprite_2d >= 0 && world::world_has ( in, one, in.types.sprite_2d ) )
				stock::bytes_copy ( world::world_write ( in, one, in.types.sprite_2d ) + 40, &frame, 4 );

		}

	}

}

uint32_t play::animating_page ( uint32_t first, uint32_t count, float rate, float time, bool loop ) {

	if ( count == 0 || !( rate > 0.0f ) || !( time > 0.0f ) )
		return first;

	uint64_t step = static_cast < uint64_t > ( time * rate );

	return first + static_cast < uint32_t > ( loop ? step % count : stock::min < uint64_t > ( step, count - 1 ) );

}

void play::animating_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	const uint8_t* ticked = in.types.tick >= 0 ? world::resource_read ( in, in.types.tick ) : nullptr;
	double step = ANIMATING_STEP;

	if ( ticked )
		stock::bytes_copy ( &step, ticked, 8 );

	if ( !( step > 0.0 ) )
		return;

	animating_pages ( in, static_cast < float > ( step ) );
	cel_tick ( in, static_cast < float > ( step ) );
	animating_clips ( in, step );
	animation::posing_tick ( in, static_cast < float > ( step ) );
	animation::reaching_solve_all ( in );
	wearing_tick ( in );
	pacing_tick ( in );
	roving_tick ( in, static_cast < float > ( step ) );
	characters_tick ( in, static_cast < float > ( step ) );
	gesturing_tick ( in, static_cast < float > ( step ) );
	shaping_tick ( in );
	striding_tick ( in, static_cast < float > ( step ) );
	posture_tick ( in );
	tying_tick ( in );
	swaying_tick ( in, static_cast < float > ( step ) );
	ragdolling_tick ( in, static_cast < float > ( step ), context.workers );
	stepping_tick ( in );
	sloshing_tick ( in, static_cast < float > ( step ) );
	trailing_tick ( in );

}

void play::animating_repose ( world::world& in ) {

	pacing_wake ( in );
	characters_repose ( in );
	gesturing_repose ( in );
	shaping_tick ( in );
	striding_tick ( in, 0.0f );
	posture_tick ( in );
	tying_tick ( in );
	swaying_tick ( in, 0.0f );
	ragdolling_repose ( in );

}

void play::animating_pose ( world::world& in, const character_work& one, posed_sight* sight ) {

	animation::animator_scratch scratch;
	animation::pose posed;

	characters_work_out ( one, scratch, posed );

	if ( one.made && one.gesture.now_gesture != 0 )
		gesturing_pose ( *one.model, *one.made, one.gesture, scratch, posed );

	characters_pose_write ( in, one.one, posed, sight );
	shaping_tick ( in, one.one, sight );
	striding_tick ( in, 0.0f, one.one, sight );
	posture_tick ( in, one.one, sight );
	tying_tick ( in, one.one, sight );

}

void play::animating_clips ( world::world& in, double step ) {

	if ( in.types.animation_3d < 0 )
		return;

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	world::query_add ( all, in.types.animation_3d, world::query_access::WRITE );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			uint8_t* cell = world::world_write ( in, chunk.ids [ r ], in.types.animation_3d );
			float time = 0.0f;
			float speed = 1.0f;

			if ( !cell || cell [ 21 ] == 0 )
				continue;

			stock::bytes_copy ( &time, cell + 8, 4 );
			stock::bytes_copy ( &speed, cell + 12, 4 );
			time += static_cast < float > ( step ) * speed;
			stock::bytes_copy ( cell + 8, &time, 4 );

		}

	}

}