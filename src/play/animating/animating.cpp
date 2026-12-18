#include "play/animating/animating.h"
#include "world/queries/queries.h"
#include "world/resources/resources.h"
#include "stock/memory/bytes/bytes.h"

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

void play::animating_tick ( world::system_context& context ) {

	world::world& in = *context.in;

	if ( in.types.animation_3d < 0 )
		return;

	const uint8_t* ticked = in.types.tick >= 0 ? world::resource_read ( in, in.types.tick ) : nullptr;
	double step = ANIMATING_STEP;

	if ( ticked )
		stock::bytes_copy ( &step, ticked, 8 );

	if ( !( step > 0.0 ) )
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