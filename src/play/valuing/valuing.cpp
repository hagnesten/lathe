#include "play/valuing/valuing.h"
#include "stock/memory/bytes/bytes.h"
#include "world/cells/cells.h"

void play::valuing_drawn ( const world::world& in, world::entity one, graphics::mesh_item& item ) {

	lathe::values_3d from;

	if ( item.material.empty ( ) || !world::cells_read ( in, one, in.types.values_3d, from ) )
		return;

	const lathe::text names [ MESH_VALUES_MOST ] = { from.name_1, from.name_2, from.name_3, from.name_4 };
	const lathe::vector4 values [ MESH_VALUES_MOST ] = { from.value_1, from.value_2, from.value_3, from.value_4 };

	for ( int32_t i = 0; i < MESH_VALUES_MOST; i++ ) {

		stock::name name ( world::cells_text ( in, names [ i ] ) );

		if ( name.empty ( ) )
			continue;

		models::material_shared& made = item.values [ item.value_count++ ];

		made.name = name;
		stock::bytes_copy ( made.values, &values [ i ], 16 );

	}

}