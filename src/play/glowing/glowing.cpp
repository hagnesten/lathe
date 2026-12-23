#include "play/glowing/glowing.h"
#include "play/graining/graining.h"
#include "play/stretching/stretching.h"
#include "play/tiling/tiling.h"
#include "world/lines/lines.h"
#include "world/queries/queries.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

bool play::glowing_flood ( world::world& in, const drawing_frame& frame, graphics::flat_flood& out ) {

	world::query_walk walk;
	world::query_chunk chunk;
	uint64_t best = 0;
	bool any = false;

	while ( world::query_each ( in, in.types.flood_2d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			uint64_t key = world::scene_key ( in, chunk.ids [ r ] );
			lathe::flood_2d flood;

			if ( any && key >= best )
				continue;

			stock::bytes_copy ( &flood, world::world_read ( in, chunk.ids [ r ], in.types.flood_2d ), sizeof ( flood ) );
			out.strength = stock::max ( flood.strength, 0.0f );
			out.sky [ 0 ] = flood.sky.x;
			out.sky [ 1 ] = flood.sky.y;
			out.sky [ 2 ] = flood.sky.z;
			out.depth = stock::max ( flood.depth, 0.0f ) * frame.scale;
			out.pixels = static_cast < int32_t > ( stock::clamp ( flood.pixels, 1u, GLOWING_PIXELS_MOST ) );
			out.bounces = flood.bounces < 2 ? 1 : 2;
			best = key;
			any = true;

		}

	}

	return any;

}

void play::glowing_gather ( world::world& in, const drawing_frame& frame, lineup_state& kept ) {

	const int32_t kinds [ LINEUP_KINDS ] = { in.types.shape_2d, in.types.tile_map_2d, in.types.sprite_2d, in.types.grains_2d, in.types.ribbon_2d };
	world::query_walk walk;
	world::query_chunk chunk;

	kept.glows.clear ( );
	kept.glowing.clear ( );

	while ( world::query_each ( in, in.types.glow_2d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lineup_item made;

			made.drawn = drawing_item_of ( in, chunk.ids [ r ] );

			for ( int32_t k = 0; k < LINEUP_RIBBON; k++ ) {

				if ( !world::world_has ( in, made.drawn.one, kinds [ k ] ) )
					continue;

				made.drawn.tiles = k == LINEUP_TILES;
				made.drawn.sprite = k == LINEUP_SPRITE;
				made.drawn.grains = k == LINEUP_GRAINS;
				kept.glowing.push ( made );

			}

		}

	}

	stock::sort_stable ( kept.glowing, [ ] ( const lineup_item& a, const lineup_item& b ) {

		return lineup_before ( a, b );

	} );

	for ( const lineup_item& one : kept.glowing )
		glowing_add ( in, one.drawn, frame, kept );

}

void play::glowing_add ( const world::world& in, const drawing_item& item, const drawing_frame& frame, lineup_state& kept ) {

	lathe::glow_2d glow;
	code::module_picture picture;
	int32_t first = kept.glows.count ( );

	stock::bytes_copy ( &glow, world::world_read ( in, item.one, in.types.glow_2d ), sizeof ( glow ) );

	if ( item.tiles ) {

		kept.cells.clear ( );
		tiling_pictures ( in, item.one, item.placed, frame, kept.cells );

		for ( const code::module_picture& cell : kept.cells )
			kept.glows.push ( glowing_picture ( cell ) );

	} else if ( item.grains ) {

		if ( graining_picture ( in, item.one, item.placed, frame, picture ) )
			kept.glows.push ( glowing_picture ( picture ) );

	} else if ( item.sprite ) {

		kept.cells.clear ( );
		stretching_pictures ( in, item, frame, kept.cells );

		for ( const code::module_picture& cell : kept.cells )
			kept.glows.push ( glowing_picture ( cell ) );

	} else {

		lathe::shape shape = drawing_shape ( in, item, frame );
		graphics::flat_glow made;

		made.round = shape.kind == lathe::shape_kind::ELLIPSE;
		made.angle = shape.angle;
		stock::bytes_copy ( made.center, shape.center, 8 );
		stock::bytes_copy ( made.size, shape.size, 8 );
		stock::bytes_copy ( made.tint, shape.color, 16 );
		kept.glows.push ( made );

	}

	for ( int32_t i = first; i < kept.glows.count ( ); i++ ) {

		graphics::flat_glow& made = kept.glows [ i ];

		made.shine [ 0 ] = glow.color.x * glow.intensity;
		made.shine [ 1 ] = glow.color.y * glow.intensity;
		made.shine [ 2 ] = glow.color.z * glow.intensity;
		made.bounce = glow.bounce;

	}

}

graphics::flat_glow play::glowing_picture ( const code::module_picture& from ) {

	graphics::flat_glow made;

	made.picture = from.path;
	made.angle = from.angle;
	made.flip_x = from.flip_x;
	made.flip_y = from.flip_y;
	stock::bytes_copy ( made.center, from.center, 8 );
	stock::bytes_copy ( made.size, from.size, 8 );
	stock::bytes_copy ( made.window, from.window, 16 );
	stock::bytes_copy ( made.tint, from.color, 16 );

	return made;

}