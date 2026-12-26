#include "play/still_models/still_models.h"
#include "play/drawing/drawing.h"
#include "play/framing/framing.h"
#include "play/staying/staying.h"

bool play::still_models_table ( const world::world& in, const world::table& rows ) {

	const int32_t moving [ 6 ] = { in.types.animation_3d, in.types.materials_3d, in.types.skeleton_3d, in.types.stepped_3d, in.types.morph_3d, in.types.liquid_3d };

	for ( int32_t type : moving )
		if ( type >= 0 && world::table_column_of ( rows, type ) != TABLE_NO_COLUMN )
			return false;

	return true;

}

uint32_t play::still_models_stamp ( const world::world& in, const world::table& rows, const world::table_chunk& place ) {

	const int32_t read [ 10 ] = { in.types.model_3d, in.types.mesh_3d, in.types.material_3d, in.types.values_3d, in.types.finish_3d, in.types.lit_3d, in.types.view_layer, in.types.order_3d, in.types.mark_3d, in.types.baked_3d };
	uint32_t made = 0;

	for ( int32_t type : read ) {

		int32_t column = type >= 0 ? world::table_column_of ( rows, type ) : TABLE_NO_COLUMN;

		if ( column != TABLE_NO_COLUMN )
			made += place.edits [ column ];

	}

	return made;

}

void play::still_models_fill ( world::world& in, const world::query_chunk& chunk, graphics::model_block& out ) {

	stock::list < graphics::mesh_item > found;

	out.spots.clear ( );

	for ( int32_t r = 0; r < chunk.count; r++ ) {

		world::entity one = chunk.ids [ r ];
		stock::vector3d place = drawing_place ( in, one ).position;

		found.clear ( );
		drawing_file_read ( in, one, place, LATHE_LAYERS_ALL, found );

		for ( graphics::mesh_item& item : found ) {

			graphics::model_spot spot;

			spot.place [ 0 ] = place.x;
			spot.place [ 1 ] = place.y;
			spot.place [ 2 ] = place.z;
			spot.layer = framing_layer ( in, one );
			spot.item = stock::move ( item );
			out.spots.push ( stock::move ( spot ) );

		}

	}

}

const graphics::model_block& play::still_models_block ( world::world& in, const world::query_chunk& chunk, still_models_pass& pass, graphics::model_batch& kept ) {

	const world::table& rows = in.tables [ chunk.table_index ];
	const world::table_chunk& place = rows.chunks [ chunk.chunk ];
	uint32_t stamp = still_models_stamp ( in, rows, place );
	bool recent = false;

	if ( world::table_column_of ( rows, in.types.parent ) == TABLE_NO_COLUMN ) {

		solids_placed ( in, rows, place, stamp, recent );

	} else if ( world::table_column_of ( rows, in.types.still ) != TABLE_NO_COLUMN ) {

		solids_placed ( in, rows, place, stamp, recent );
		staying_above ( in, rows, chunk.chunk, stamp, recent );

	} else {

		if ( !pass.known )
			pass.parents = solids_parents_read ( in );

		pass.known = true;
		stamp += pass.parents.stamp;
		recent = pass.parents.recent;

	}

	if ( kept.used == kept.blocks.count ( ) )
		kept.blocks.push ( graphics::model_block ( ) );

	graphics::model_block& block = kept.blocks [ kept.used++ ];
	bool moving = in.smooth && recent;

	if ( !in.shown && !moving && !block.moving && block.source == place.serial && block.stamp == stamp )
		return block;

	still_models_fill ( in, chunk, block );
	block.source = in.shown ? 0 : place.serial;
	block.stamp = stamp;
	block.moving = moving;
	kept.filled++;

	return block;

}

void play::still_models_put ( const graphics::model_block& from, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out ) {

	for ( const graphics::model_spot& spot : from.spots ) {

		if ( sees != LATHE_LAYERS_ALL && ( ( sees >> spot.layer ) & 1u ) == 0 )
			continue;

		graphics::mesh_item& item = out.push ( spot.item );

		item.model [ 12 ] = static_cast < float > ( spot.place [ 0 ] - origin.x );
		item.model [ 13 ] = static_cast < float > ( spot.place [ 1 ] - origin.y );
		item.model [ 14 ] = static_cast < float > ( spot.place [ 2 ] - origin.z );

	}

}