#include "play/spatial/listeners/listeners.h"
#include "play/drawing/drawing.h"
#include "world/queries/queries.h"
#include "world/lines/lines.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"

play::listener& play::listeners_keep ( stock::list < listener >& all, uint64_t key ) {

	for ( listener& one : all )
		if ( one.key == key )
			return one;

	listener made;

	made.key = key;
	all.push ( made );

	return all.back ( );

}

void play::listeners_follow ( world::world& in, stock::list < listener >& all, double seconds, float sound_speed ) {

	world::query_walk walk;
	world::query_chunk chunk;
	int32_t found = 0;

	for ( listener& one : all )
		one.seen = false;

	while ( world::query_each ( in, in.types.listener_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count && found < LISTENERS_MOST; r++ ) {

			world::entity one = chunk.ids [ r ];
			lathe::listener_3d settings;

			stock::bytes_copy ( &settings, world::world_read ( in, one, in.types.listener_3d ), sizeof ( settings ) );

			if ( !settings.active )
				continue;

			world::placed_transform placed = drawing_place ( in, one );
			listener& into = listeners_keep ( all, world::scene_key ( in, one ) );

			into.place = placed.position;
			into.turn = placed.rotation;
			into.volume = stock::clamp ( settings.volume, 0.0f, 4.0f );
			into.seen = true;
			found++;

		}

	}

	if ( found == 0 ) {

		listener& into = listeners_keep ( all, LISTENERS_CAMERA );
		drawing_eye eye;

		drawing_find_eye ( in, eye );
		into.place = eye.place;
		into.turn = eye.turn;
		into.seen = true;

	}

	for ( int32_t i = all.count ( ) - 1; i >= 0; i-- ) {

		if ( all [ i ].seen )
			motion_follow ( all [ i ].moving, all [ i ].place, seconds, sound_speed );
		else
			all.remove ( i );

	}

}