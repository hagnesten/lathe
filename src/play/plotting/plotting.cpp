#include "play/plotting/plotting.h"
#include "play/drawing/drawing.h"
#include "play/framing/framing.h"
#include "gpu/formats/formats.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/queries/queries.h"
#include "world/store/store.h"

bool play::plotting_read ( const world::world& in, world::entity one, const lathe::shaped_3d& of, uint64_t game, graphics::shaped_mesh& out ) {

	const world::store_handle handles [ 4 ] = { world::cells_handle ( of.points ), world::cells_handle ( of.normals ), world::cells_handle ( of.across ), world::cells_handle ( of.corners ) };
	const uint8_t* bytes [ 4 ] = { };
	int32_t sizes [ 4 ] = { };

	for ( int32_t i = 0; i < 4; i++ ) {

		sizes [ i ] = stock::max ( world::store_size ( in.data, handles [ i ] ), 0 );
		bytes [ i ] = sizes [ i ] > 0 ? world::store_bytes ( in.data, handles [ i ] ) : nullptr;
		out.version = stock::hash_bytes ( bytes [ i ], sizes [ i ], out.version + static_cast < uint64_t > ( sizes [ i ] ) );

	}

	const float look [ 3 ] = { of.metal, of.rough, of.smooth ? 1.0f : 0.0f };

	out.version = stock::hash_bytes ( look, 12, out.version );
	out.key = stock::name ( stock::writer ( ).add ( "shaped " ).natural ( game ).letter ( ' ' ).number ( one.index ).letter ( ' ' ).number ( one.generation ).get ( ) );
	out.point_count = sizes [ 0 ] / 12;
	out.corner_count = sizes [ 3 ] / 4;
	out.points = reinterpret_cast < const float* > ( bytes [ 0 ] );
	out.normals = sizes [ 1 ] == sizes [ 0 ] ? reinterpret_cast < const float* > ( bytes [ 1 ] ) : nullptr;
	out.across = sizes [ 2 ] == out.point_count * 8 ? reinterpret_cast < const float* > ( bytes [ 2 ] ) : nullptr;
	out.corners = reinterpret_cast < const uint32_t* > ( bytes [ 3 ] );
	out.metal = of.metal;
	out.rough = of.rough;
	out.smooth = of.smooth;

	return out.point_count > 0;

}

void play::plotting_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, uint64_t game, stock::list < graphics::shaped_mesh >& shaped, stock::list < graphics::mesh_item >& out ) {

	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.shaped_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			lathe::shaped_3d of;
			graphics::shaped_mesh made;
			graphics::mesh_item item;

			world::cells_read ( in, one, in.types.shaped_3d, of );

			if ( !framing_shown ( in, one, sees ) || !plotting_read ( in, one, of, game, made ) )
				continue;

			item.file = made.key;
			gpu::format_srgb_light ( &of.color.x, item.color );
			drawing_material ( in, one, item );
			drawing_item_place ( in, one, origin, item );
			item.casts = of.shadows;
			shaped.push ( made );
			out.push ( stock::move ( item ) );

		}

	}

}