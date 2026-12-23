#include "play/rope_looks/rope_looks.h"
#include "play/framing/framing.h"
#include "play/roping/roping.h"
#include "play/strands/strands.h"
#include "gpu/formats/formats.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"

void play::rope_looks_gather ( const world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out ) {

	stock::list < world::entity > ropes;
	stock::list < strand > all;
	stock::list < strand_spot > spots;
	stock::vector3 shift = stock::rough ( origin );

	roping_gather ( in, false, ropes );
	strands_read ( in, false, all );

	for ( world::entity one : ropes ) {

		lathe::rope_3d what;
		graphics::mesh_item item;

		if ( !framing_shown ( in, one, sees ) )
			continue;

		stock::bytes_copy ( &what, world::world_read ( in, one, in.types.rope_3d ), sizeof ( what ) );
		gpu::format_srgb_light ( &what.color.x, item.color );
		item.rough = ROPE_LOOKS_ROUGH;
		strands_shown ( in, one, false, all, spots );

		for ( int32_t i = 0; i < spots.count ( ); i++ ) {

			stock::vector3 at = spots [ i ].point - shift;

			item.shape = graphics::solid::SPHERE;
			rope_looks_piece ( at - stock::vector3 { 0.0f, what.radius, 0.0f }, at + stock::vector3 { 0.0f, what.radius, 0.0f }, what.radius, item );
			out.push ( item );

			if ( spots [ i ].start )
				continue;

			item.shape = graphics::solid::CYLINDER;
			rope_looks_piece ( spots [ i - 1 ].point - shift, at, what.radius, item );
			out.push ( item );

		}

	}

}

void play::rope_looks_piece ( stock::vector3 from, stock::vector3 to, float radius, graphics::mesh_item& item ) {

	stock::transform shaped;

	shaped.position = ( from + to ) * 0.5f;
	shaped.rotation = stock::rotation_between ( { 0.0f, 1.0f, 0.0f }, to - from );
	shaped.scale = { radius * 2.0f, stock::length ( to - from ), radius * 2.0f };

	stock::matrix4 model = stock::transform_matrix ( shaped );

	stock::bytes_copy ( item.model, &model, 64 );

}

void play::rope_looks_flat ( const world::world& in, const drawing_frame& view, stock::list < lathe::shape >& out ) {

	stock::list < world::entity > ropes;
	stock::list < strand > all;
	stock::list < strand_spot > spots;

	out.clear ( );
	roping_gather ( in, true, ropes );
	strands_read ( in, true, all );

	auto place = [ & ] ( stock::vector3 point ) {

		return stock::vector2 { view.left + view.width * 0.5f + ( point.x - static_cast < float > ( view.x ) ) * view.scale, view.top + view.height * 0.5f - ( point.y - static_cast < float > ( view.y ) ) * view.scale };

	};

	for ( world::entity one : ropes ) {

		lathe::rope_2d what;
		lathe::shape made;

		if ( !framing_shown ( in, one, view.sees ) )
			continue;

		stock::bytes_copy ( &what, world::world_read ( in, one, in.types.rope_2d ), sizeof ( what ) );
		stock::bytes_copy ( made.color, &what.color, 16 );
		strands_shown ( in, one, true, all, spots );

		float thick = what.radius * 2.0f * view.scale;

		for ( int32_t i = 0; i < spots.count ( ); i++ ) {

			stock::vector2 at = place ( spots [ i ].point );

			made.kind = lathe::shape_kind::ELLIPSE;
			made.center [ 0 ] = at.x;
			made.center [ 1 ] = at.y;
			made.size [ 0 ] = thick;
			made.size [ 1 ] = thick;
			made.angle = 0.0f;
			out.push ( made );

			if ( spots [ i ].start )
				continue;

			stock::vector2 from = place ( spots [ i - 1 ].point );
			stock::vector2 along = at - from;

			made.kind = lathe::shape_kind::BOX;
			made.center [ 0 ] = ( from.x + at.x ) * 0.5f;
			made.center [ 1 ] = ( from.y + at.y ) * 0.5f;
			made.size [ 0 ] = stock::length ( along );
			made.angle = stock::atan2 ( along.y, along.x );
			out.push ( made );

		}

	}

}

bool play::rope_looks_lines ( const world::world& in, world::entity one, bool flat, stock::list < stock::vector3d >& out ) {

	stock::list < strand > all;
	stock::list < strand_spot > spots;

	out.clear ( );

	if ( !world::world_has ( in, one, flat ? in.types.rope_2d : in.types.rope_3d ) )
		return false;

	strands_read ( in, flat, all );
	strands_shown ( in, one, flat, all, spots );

	for ( int32_t i = 1; i < spots.count ( ); i++ ) {

		if ( spots [ i ].start )
			continue;

		out.push ( stock::precise ( spots [ i - 1 ].point ) );
		out.push ( stock::precise ( spots [ i ].point ) );

	}

	return true;

}