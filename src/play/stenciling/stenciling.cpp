#include "play/stenciling/stenciling.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "sdk/lathe/lathe.h"

play::stenciling_by play::stenciling_of ( const world::world& in, world::entity one ) {

	stenciling_by made;
	lathe::cut_2d cut;

	for ( world::entity at = one; at.valid ( ); at = world::hierarchy_parent ( in, at ) ) {

		if ( !world::cells_read ( in, at, in.types.cut_2d, cut ) )
			continue;

		stock::bytes_copy ( &made.stencil, &cut.by, sizeof ( made.stencil ) );
		made.outside = cut.outside;
		made.trims = cut.trims;

		break;

	}

	if ( made.stencil == one )
		made.stencil = world::entity ( );

	return made;

}

bool play::stenciling_read ( const world::world& in, world::entity one, bool& shown ) {

	lathe::stencil_2d stencil;

	if ( !world::cells_read ( in, one, in.types.stencil_2d, stencil ) )
		return false;

	shown = stencil.shown;

	return true;

}

float play::stenciling_edge ( const world::world& in, world::entity stencil ) {

	lathe::stencil_2d from;

	return world::cells_read ( in, stencil, in.types.stencil_2d, from ) ? stock::clamp ( from.edge, 0.0f, 1.0f ) : 0.0f;

}

bool play::stenciling_cuts ( const world::world& in, world::entity stencil ) {

	const int32_t drawn [ 5 ] = { in.types.shape_2d, in.types.sprite_2d, in.types.tile_map_2d, in.types.grains_2d, in.types.ribbon_2d };

	if ( !world::entities_slot ( in.entities, stencil ) || !world::world_has ( in, stencil, in.types.stencil_2d ) || world::world_has ( in, stencil, in.types.resting ) )
		return false;

	for ( int32_t type : drawn )
		if ( world::world_has ( in, stencil, type ) )
			return true;

	return false;

}

void play::stenciling_add ( const world::world& in, world::entity stencil, stock::list < world::entity >& path, stock::list < world::entity >& out ) {

	if ( out.find ( stencil ) >= 0 || path.find ( stencil ) >= 0 || !stenciling_cuts ( in, stencil ) )
		return;

	stenciling_by cut = stenciling_of ( in, stencil );

	path.push ( stencil );

	if ( cut.stencil.valid ( ) )
		stenciling_add ( in, cut.stencil, path, out );

	path.pop ( );
	out.push ( stencil );

}