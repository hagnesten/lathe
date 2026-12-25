#include "play/cording/cording.h"
#include "play/drawing/drawing.h"
#include "play/framing/framing.h"
#include "gpu/formats/formats.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/queries/queries.h"
#include "world/store/store.h"

void play::cording_points ( const world::world& in, world::entity one, const lathe::line_3d& of, stock::list < stock::vector3 >& out ) {

	world::store_handle handle = world::cells_handle ( of.points );
	int32_t given = stock::max ( world::store_size ( in.data, handle ), 0 ) / 12;
	world::placed_transform placed = drawing_place ( in, one );
	stock::quaternion back = stock::inverse ( placed.rotation );
	const world::entity* under = nullptr;
	int32_t count = given > 0 ? given : world::hierarchy_children ( in, one, under );

	out.clear ( );

	for ( int32_t i = 0; i < count; i++ ) {

		stock::vector3 at;

		if ( given > 0 ) {

			stock::bytes_copy ( &at, world::store_bytes ( in.data, handle ) + i * 12, 12 );
			at = { at.x * placed.scale.x, at.y * placed.scale.y, at.z * placed.scale.z };

		}

		else {

			if ( !world::world_has ( in, under [ i ], in.types.position ) )
				continue;

			at = stock::rotate ( back, stock::relative ( drawing_place ( in, under [ i ] ).position, placed.position ) );

		}

		if ( !stock::is_finite ( at.x ) || !stock::is_finite ( at.y ) || !stock::is_finite ( at.z ) )
			continue;

		at = { stock::floor ( at.x * CORDING_FINE + 0.5f ) / CORDING_FINE, stock::floor ( at.y * CORDING_FINE + 0.5f ) / CORDING_FINE, stock::floor ( at.z * CORDING_FINE + 0.5f ) / CORDING_FINE };

		if ( out.empty ( ) || stock::length ( at - out.back ( ) ) > CORDS_NEAR )
			out.push ( at );

	}

}

bool play::cording_read ( const world::world& in, world::entity one, const lathe::line_3d& of, uint64_t game, graphics::cord_mesh& out ) {

	cording_points ( in, one, of, out.points );

	if ( out.points.count ( ) < 2 || !( of.radius > 0.0f ) )
		return false;

	if ( of.sag != 0.0f )
		out.down = stock::rotate ( stock::inverse ( drawing_place ( in, one ).rotation ), { 0.0f, -1.0f, 0.0f } );

	out.radius = of.radius;
	out.sag = of.sag;
	out.repeat = of.repeat;
	out.metal = of.metal;
	out.rough = of.rough;
	out.sides = static_cast < int32_t > ( stock::clamp ( of.sides, static_cast < uint32_t > ( CORDS_SIDES_LEAST ), static_cast < uint32_t > ( CORDS_SIDES_MOST ) ) );
	out.closed = of.closed;
	out.smooth = of.smooth;
	out.version = graphics::cords_version ( out );
	out.key = stock::name ( stock::writer ( ).add ( "line " ).natural ( game ).letter ( ' ' ).number ( one.index ).letter ( ' ' ).number ( one.generation ).get ( ) );

	return true;

}

bool play::cording_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out ) {

	lathe::line_3d of;
	graphics::cord_mesh made;
	stock::list < stock::vector3 > path;

	out.clear ( );

	if ( !world::cells_read ( in, one, in.types.line_3d, of ) || !cording_read ( in, one, of, 0, made ) || !graphics::cords_path ( made, path ) )
		return false;

	world::placed_transform placed = drawing_place ( in, one );

	for ( int32_t i = 0; i < ( made.closed && path.count ( ) > 2 ? path.count ( ) : path.count ( ) - 1 ); i++ ) {

		out.push ( stock::offset ( placed.position, stock::rotate ( placed.rotation, path [ i ] ) ) );
		out.push ( stock::offset ( placed.position, stock::rotate ( placed.rotation, path [ ( i + 1 ) % path.count ( ) ] ) ) );

	}

	return true;

}

void play::cording_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, uint64_t game, stock::list < graphics::cord_mesh >& cords, stock::list < graphics::mesh_item >& out ) {

	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.line_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			lathe::line_3d of;
			graphics::cord_mesh made;
			graphics::mesh_item item;

			world::cells_read ( in, one, in.types.line_3d, of );

			if ( !framing_shown ( in, one, sees ) || !cording_read ( in, one, of, game, made ) )
				continue;

			world::placed_transform placed = drawing_place ( in, one );

			placed.scale = { 1.0f, 1.0f, 1.0f };
			item.file = made.key;
			gpu::format_srgb_light ( &of.color.x, item.color );
			drawing_material ( in, one, item );
			drawing_item_place ( in, one, origin, item );
			drawing_mover_place ( placed, origin, item.model );
			item.casts = of.shadows;
			cords.push ( stock::move ( made ) );
			out.push ( stock::move ( item ) );

		}

	}

}