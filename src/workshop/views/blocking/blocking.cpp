#include "workshop/views/blocking/blocking.h"
#include "workshop/blocking/blocking.h"
#include "workshop/views/space/space.h"
#include "play/drawing/drawing.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"

bool workshop::views_blocking_made ( const world::world& in, world::entity one ) {

	if ( in.types.blockout_3d < 0 || !world::world_has ( in, one, in.types.built ) )
		return false;

	world::entity above = world::hierarchy_parent ( in, one );

	return above.valid ( ) && world::world_has ( in, above, in.types.blockout_3d );

}

void workshop::views_blocking_lines ( const shell& made, const world::world& in, world::entity chosen, const double* eye, stock::list < graphics::mesh_line >& out ) {

	world::entity holder = made.play.playing ? world::entity ( ) : blocking_holder ( in, chosen );
	stock::list < world::entity > blocks;
	const float plain [ 4 ] = { 0.55f, 0.62f, 0.72f, 0.7f };
	const float cuts [ 4 ] = { 0.95f, 0.4f, 0.3f, 0.9f };

	if ( !holder.valid ( ) )
		return;

	blocking_blocks ( in, holder, blocks );

	for ( world::entity one : blocks ) {

		lathe::block_3d block;

		if ( one != chosen && world::cells_read ( in, one, in.types.block_3d, block ) )
			views_space_box ( play::drawing_place ( in, one ), 0.0f, eye, block.cut ? cuts : plain, out );

	}

}