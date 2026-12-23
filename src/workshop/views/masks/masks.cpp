#include "workshop/views/masks/masks.h"
#include "gui/paint/paint.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/queries/queries.h"

void workshop::views_mask_names ( const world::world& in, int32_t boxes, stock::list < stock::text >& out ) {

	world::query_walk walk;
	world::query_chunk chunk;
	lathe::light_layers named;
	uint64_t best = ~0ull;

	while ( world::query_each ( const_cast < world::world& > ( in ), in.types.light_layers, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			uint64_t key = world::scene_key ( in, chunk.ids [ r ] );

			if ( key >= best )
				continue;

			world::cells_read ( in, chunk.ids [ r ], in.types.light_layers, named );
			best = key;

		}

	}

	const lathe::text given [ 16 ] = { named.layer_1, named.layer_2, named.layer_3, named.layer_4, named.layer_5, named.layer_6, named.layer_7, named.layer_8, named.layer_9, named.layer_10, named.layer_11, named.layer_12, named.layer_13, named.layer_14, named.layer_15, named.layer_16 };

	for ( int32_t i = 0; i < boxes; i++ ) {

		stock::text own ( world::cells_text ( in, given [ i ] ) );

		out.push ( own.empty ( ) ? stock::writer ( ).add ( "Layer " ).number ( i + 1 ).take ( ) : own );

	}

}

stock::text workshop::views_mask_brief ( uint32_t mask, const stock::list < stock::text >& names ) {

	stock::writer said;
	int32_t ticked = 0;

	for ( int32_t i = 0; i < names.count ( ); i++ ) {

		if ( ( mask & 1u << i ) == 0 )
			continue;

		if ( ticked > 0 )
			said.add ( ", " );

		said.add ( names [ i ] );
		ticked++;

	}

	return ticked == names.count ( ) ? stock::text ( "All" ) : ticked == 0 ? stock::text ( "None" ) : said.take ( );

}

void workshop::views_mask_drawer ( shell& made, const world::world& in, const world::field_record& field, const inspector_value& value ) {

	stock::list < stock::text > names;
	stock::text picking = views_inspector_picking ( made, value.key.get ( ) );
	stock::text brief ( INSPECTOR_MIXED );
	int32_t place = made.ui.nodes.count ( );
	int64_t mask = 0;

	views_mask_names ( in, field.boxes, names );

	if ( stock::scan_number ( value.shown.get ( ), value.shown.size ( ), mask ).fine )
		brief = views_mask_brief ( static_cast < uint32_t > ( mask ), names );

	if ( gui::drawer ( made.ui, value.key.get ( ), brief.get ( ), made.picking.open && made.picking.key == picking ) )
		views_inspector_toggle_picker ( made, picking );

	gui::grow ( made.ui, place, 1.0f );

}

bool workshop::views_mask_box ( shell& made, const char* name, bool ticked, int32_t index ) {

	int32_t row = gui::row ( made.ui, "mask box", made.look.space, 0.0f, index );
	int32_t label = gui::label ( made.ui, name, gui::tone::TEXT_DIM );

	gui::align ( made.ui, row, gui::node_align::CENTER );
	gui::size ( made.ui, row, 0.0f, made.look.control_height );
	gui::size ( made.ui, label, INSPECTOR_NAME_WIDTH, 0.0f );
	gui::keep_start ( made.ui, label );
	made.ui.nodes [ label ].inset = PAINT_ARROW + made.look.space_small;

	bool pressed = gui::check ( made.ui, "ticked", ticked );

	gui::space ( made.ui, "after", 1.0f );
	gui::end ( made.ui );

	return pressed;

}

void workshop::views_mask_boxes ( shell& made, const world::world& in, const world::field_record& field, const inspector_value& value, stock::text& pending ) {

	stock::list < stock::text > names;
	uint32_t all = static_cast < uint32_t > ( ( 1ull << field.boxes ) - 1 );
	int64_t mask = 0;

	if ( !made.picking.open || !( made.picking.key == views_inspector_picking ( made, value.key.get ( ) ) ) )
		return;

	views_mask_names ( in, field.boxes, names );
	stock::scan_number ( value.shown.get ( ), value.shown.size ( ), mask );

	uint32_t before = static_cast < uint32_t > ( mask ) & all;
	uint32_t after = before;

	if ( views_mask_box ( made, "All", before == all, 0 ) )
		after = before == all ? 0u : all;

	for ( int32_t i = 0; i < names.count ( ); i++ )
		if ( views_mask_box ( made, names [ i ].get ( ), ( before & 1u << i ) != 0, i + 1 ) )
			after ^= 1u << i;

	if ( after != before )
		pending = views_field_line ( made, value.key.get ( ), stock::writer ( ).number ( after ).take ( ) );

}