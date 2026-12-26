#include "play/livening/livening.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "world/cells/cells.h"
#include "world/queries/queries.h"
#include "world/store/store.h"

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

void play::livening_herds ( world::world& in, stock::list < graphics::herd_item >& out ) {

	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.live_buffer, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::live_buffer buffer;
			graphics::herd_item made;

			world::cells_read ( in, chunk.ids [ r ], in.types.live_buffer, buffer );
			made.name = stock::name ( world::cells_text ( in, buffer.name ) );
			made.file = stock::name ( world::cells_text ( in, buffer.file ) );
			made.rows = buffer.rows;
			made.rate = buffer.rate;
			stock::bytes_copy ( made.own, &buffer.own, 16 );

			world::store_handle handle = world::cells_handle ( buffer.given );
			int32_t count = stock::min ( stock::max ( world::store_size ( in.data, handle ), 0 ) / 16, HERDING_GIVEN_MOST );

			made.given.resize ( count * 4 );

			if ( count > 0 )
				stock::bytes_copy ( made.given.data ( ), world::store_bytes ( in.data, handle ), static_cast < int64_t > ( count ) * 16 );

			out.push ( stock::move ( made ) );

		}

	}

}