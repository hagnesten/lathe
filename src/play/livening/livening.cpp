#include "play/livening/livening.h"
#include "sdk/lathe/lathe.h"
#include "stock/memory/bytes/bytes.h"
#include "world/cells/cells.h"
#include "world/queries/queries.h"

void play::livening_gather ( world::world& in, stock::list < graphics::living_item >& out ) {

	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.live_picture, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::live_picture picture;
			graphics::living_item made;

			world::cells_read ( in, chunk.ids [ r ], in.types.live_picture, picture );
			made.name = stock::name ( world::cells_text ( in, picture.name ) );
			made.file = stock::name ( world::cells_text ( in, picture.file ) );
			made.width = picture.width;
			made.height = picture.height;
			made.rate = picture.rate;
			stock::bytes_copy ( made.own, &picture.own, 16 );
			out.push ( made );

		}

	}

}