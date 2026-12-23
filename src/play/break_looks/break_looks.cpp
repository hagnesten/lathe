#include "play/break_looks/break_looks.h"
#include "play/framing/framing.h"
#include "gpu/formats/formats.h"
#include "play/drawing/drawing.h"
#include "play/enclosing/enclosing.h"
#include "play/moving/moving.h"
#include "world/cells/cells.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"

void play::break_looks_gather ( const world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out ) {

	stock::list < world::entity > all;

	if ( in.types.broken_3d < 0 )
		return;

	moving_gather ( in, in.types.broken_3d, all );

	for ( world::entity one : all ) {

		world::placed_transform placed = drawing_place ( in, one );
		break_thing what;
		stock::transform shaped;
		graphics::mesh_item item;

		if ( !framing_shown ( in, one, sees ) || !breaking_look_up ( in, one, placed.scale, what ) || !breaking_cut ( what ) )
			continue;

		float size = 1.0f;

		if ( what.rule.keep > 0.0f && what.state.since > 0 )
			size = stock::clamp ( ( what.rule.keep - breaking_age ( in, what.state ) ) / BREAK_LOOKS_SHRINK, 0.0f, 1.0f );

		what.placed.position = placed.position;
		what.placed.rotation = placed.rotation;
		shaped.scale = { size, size, size };
		shaped.rotation = placed.rotation;
		shaped.position = stock::relative ( breaking_out ( what, breaking_middle ( what ) * ( 1.0f - size ) ), origin );

		stock::matrix4 model = stock::transform_matrix ( shaped );

		stock::bytes_copy ( item.model, &model, 64 );
		break_looks_thing ( in, what, item, out );

	}

}

void play::break_looks_thing ( const world::world& in, const break_thing& what, graphics::mesh_item item, stock::list < graphics::mesh_item >& out ) {

	int32_t pieces = what.cut.set.get ( )->pieces.count ( );
	break_mask held;

	stock::bytes_copy ( &held, what.state.held, sizeof ( held ) );
	item.sheet = what.cut.sheet;
	item.metal = what.state.metal;
	item.rough = what.state.rough;

	for ( int32_t look = 0; look <= what.cut.looks; look++ ) {

		bool inside = look == what.cut.looks;

		item.part = look;
		item.file = inside ? stock::name ( ) : stock::name ( what.model.get ( ) );
		item.picture = inside ? stock::name ( world::cells_text ( in, what.rule.inside ) ) : stock::name ( );
		gpu::format_srgb_light ( inside ? &what.rule.inside_color.x : &what.state.color.x, item.color );

		for ( int32_t i = 0; i < pieces; i++ ) {

			int32_t first = i;

			while ( i < pieces && held.has ( i ) )
				i++;

			item.sheet_first = what.cut.firsts [ look * pieces + first ];
			item.sheet_count = what.cut.firsts [ look * pieces + i ] - item.sheet_first;

			if ( item.sheet_count > 0 )
				out.push ( item );

		}

	}

}

void play::break_looks_edges ( const break_thing& what, const physics::hull& solid, stock::vector3 offset, stock::list < stock::vector3d >& out ) {

	for ( int32_t e = 0; e < solid.edges.count ( ); e++ ) {

		if ( solid.edges [ e ].twin < e )
			continue;

		const int32_t ends [ 2 ] = { solid.edges [ e ].origin, solid.edges [ solid.edges [ e ].next ].origin };

		for ( int32_t end : ends )
			out.push ( breaking_out ( what, solid.points [ end ] + offset ) );

	}

}

bool play::break_looks_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out ) {

	break_thing what;
	break_mask held;

	out.clear ( );

	if ( !breaking_look_up ( in, one, drawing_place ( in, one ).scale, what ) || !breaking_cut ( what ) )
		return false;

	stock::bytes_copy ( &held, what.state.held, sizeof ( held ) );

	const stock::list < physics::shard_piece >& pieces = what.cut.set.get ( )->pieces;

	for ( int32_t i = 0; i < pieces.count ( ); i++ ) {

		if ( what.broken && !held.has ( i ) )
			continue;

		for ( const physics::hull& solid : pieces [ i ].solids )
			break_looks_edges ( what, solid, { }, out );

	}

	enclosing_lines ( in, enclosing_of ( in, one ), 0, out );

	return true;

}