#include "play/framing/framing.h"
#include "world/cells/cells.h"
#include "world/tables/tables.h"

uint32_t play::framing_layer ( const world::world& in, world::entity one ) {

	lathe::view_layer on;

	world::cells_read ( in, one, in.types.view_layer, on );

	return on.layer < FRAMING_LAYERS ? on.layer : 0;

}

uint32_t play::framing_sees ( const world::world& in, world::entity camera ) {

	lathe::camera_layers kept;

	world::cells_read ( in, camera, in.types.camera_layers, kept );

	return kept.draws;

}

bool play::framing_shown ( const world::world& in, world::entity one, uint32_t sees ) {

	return world::world_shown ( in, one ) && ( sees == LATHE_LAYERS_ALL || ( ( sees >> framing_layer ( in, one ) ) & 1u ) != 0 );

}

bool play::framing_moved ( const world::world& in, uint64_t since ) {

	for ( const world::table& rows : in.tables ) {

		int32_t column = world::table_column_of ( rows, in.types.view_layer );

		for ( int32_t c = 0; column != TABLE_NO_COLUMN && c < rows.chunks.count ( ); c++ )
			if ( rows.chunks [ c ].written [ column ] >= since )
				return true;

	}

	return false;

}