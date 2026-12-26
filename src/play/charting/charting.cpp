#include "play/charting/charting.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/text/text.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/links/transforms/transforms.h"
#include "world/queries/queries.h"

world::entity play::charting_find ( world::world& in, lathe::bake_3d& out ) {

	world::query_walk walk;
	world::query_chunk chunk;
	world::entity found;
	uint64_t best = ~0ull;

	while ( in.types.bake_3d >= 0 && world::query_each ( in, in.types.bake_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			uint64_t key = world::scene_key ( in, chunk.ids [ r ] );

			if ( key >= best )
				continue;

			best = key;
			found = chunk.ids [ r ];
			world::cells_read ( in, found, in.types.bake_3d, out );

		}

	}

	return found;

}

void play::charting_view ( world::world& in, graphics::scene_view& out ) {

	lathe::bake_3d bake;

	if ( !charting_find ( in, bake ).valid ( ) )
		return;

	out.baked = stock::name ( world::cells_text ( in, bake.file ) );
	out.baked_strength = stock::clamp ( bake.strength, 0.0f, CHARTING_STRENGTH_MOST );

}

void play::charting_drawn ( const world::world& in, world::entity one, graphics::mesh_item& item ) {

	lathe::baked_3d baked;

	if ( !world::cells_read ( in, one, in.types.baked_3d, baked ) || baked.slot < 0 )
		return;

	item.baked = baked.slot;
	item.baked_key = charting_key ( in, one, item );

}

uint64_t play::charting_lamp ( const world::world& in, world::entity one, const graphics::mesh_lamp& lamp ) {

	if ( !world::world_has ( in, one, in.types.baked_3d ) || !lamp.shade.empty ( ) )
		return 0;

	world::placed_transform placed = world::transforms_world ( in, one );
	uint64_t key = stock::hash_bytes ( &placed.position, 24, static_cast < uint64_t > ( lamp.kind ) );

	return stock::hash_bytes ( &placed.rotation, 16, key );

}

uint64_t play::charting_key ( const world::world& in, world::entity one, const graphics::mesh_item& item ) {

	world::placed_transform placed = world::transforms_world ( in, one );
	stock::text file ( item.file.get ( ) );
	float turned [ 7 ];
	int32_t shape = item.file.empty ( ) ? static_cast < int32_t > ( item.shape ) : 0;

	stock::bytes_copy ( turned, &placed.rotation, 16 );
	stock::bytes_copy ( turned + 4, &placed.scale, 12 );

	uint64_t key = stock::hash_bytes ( &placed.position, 24, static_cast < uint64_t > ( shape ) );

	key = stock::hash_bytes ( turned, sizeof ( turned ), key );

	return stock::hash_bytes ( file.get ( ), file.size ( ), key );

}