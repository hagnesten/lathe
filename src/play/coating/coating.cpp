#include "play/coating/coating.h"
#include "world/cells/cells.h"

bool play::coating_split ( const world::world& in, world::entity one, graphics::mesh_item& item, stock::list < graphics::mesh_item >& out ) {

	lathe::materials_3d from;

	if ( !world::cells_read ( in, one, in.types.materials_3d, from ) )
		return true;

	const lathe::text names [ COATING_SLOTS ] = { from.name_1, from.name_2, from.name_3, from.name_4, from.name_5, from.name_6, from.name_7, from.name_8 };
	const lathe::text files [ COATING_SLOTS ] = { from.file_1, from.file_2, from.file_3, from.file_4, from.file_5, from.file_6, from.file_7, from.file_8 };

	if ( item.materials.empty ( ) )
		item.others = true;

	for ( int32_t i = 0; i < COATING_SLOTS; i++ ) {

		stock::name name ( world::cells_text ( in, names [ i ] ) );

		if ( name.empty ( ) || ( item.materials.find ( name ) >= 0 ) == item.others )
			continue;

		graphics::mesh_item& made = out.emplace ( item );

		made.materials.clear ( );
		made.materials.push ( name );
		made.others = false;
		made.material = stock::name ( world::cells_text ( in, files [ i ] ) );
		made.value_count = 0;

		if ( item.others )
			item.materials.push ( name );
		else
			item.materials.remove ( item.materials.find ( name ) );

	}

	return item.others || !item.materials.empty ( );

}