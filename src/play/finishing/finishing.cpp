#include "play/finishing/finishing.h"
#include "models/finishing/finishing.h"
#include "play/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "world/cells/cells.h"
#include "world/queries/queries.h"

void play::finishing_drawn ( const world::world& in, world::entity one, graphics::mesh_item& item ) {

	lathe::finish_3d finish;
	models::finishing asked;

	if ( !world::cells_read ( in, one, in.types.finish_3d, finish ) )
		return;

	const lathe::text pictures [ FINISHING_STICKERS ] = { finish.sticker_1, finish.sticker_2, finish.sticker_3, finish.sticker_4 };
	const lathe::vector4 places [ FINISHING_STICKERS ] = { finish.place_1, finish.place_2, finish.place_3, finish.place_4 };
	const float scrapes [ FINISHING_STICKERS ] = { finish.scrape.x, finish.scrape.y, finish.scrape.z, finish.scrape.w };

	asked.material = item.material;
	asked.paint = stock::name ( world::cells_text ( in, finish.paint ) );
	asked.wear = finish.wear;
	asked.seed = finish.seed;
	asked.sticker_rough = finish.sticker_rough;
	asked.detail = static_cast < int32_t > ( stock::min ( finish.detail, static_cast < uint32_t > ( FINISHING_DETAIL_MOST ) ) );

	for ( int32_t s = 0; s < FINISHING_STICKERS; s++ ) {

		asked.stickers [ s ].picture = stock::name ( world::cells_text ( in, pictures [ s ] ) );
		asked.stickers [ s ].scrape = scrapes [ s ];
		stock::bytes_copy ( asked.stickers [ s ].place, &places [ s ], 16 );

	}

	item.material = models::finishing_name ( asked );

}

void play::finishing_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out ) {

	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.finish_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			graphics::mesh_item item;

			if ( !world::world_has ( in, chunk.ids [ r ], in.types.liquid_3d ) && drawing_solid_read ( in, chunk.ids [ r ], origin, sees, item ) )
				out.push ( item );

		}

	}

}