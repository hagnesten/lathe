#include "workshop/views/table/table.h"
#include "workshop/views/hierarchy/hierarchy.h"
#include "workshop/views/inspector/inspector.h"
#include "workshop/views/rows/rows.h"
#include "workshop/browsing/browsing.h"
#include "workshop/querying/querying.h"
#include "workshop/naming/naming.h"
#include "workshop/choosing/choosing.h"
#include "world/lines/lines.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/scroller/scroller.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::views_table_types ( const shell& made, const world::world& in, stock::list < int32_t >& out ) {

	out.clear ( );

	for ( int32_t type = 0; type < in.types.types.count ( ); type++ ) {

		if ( !world::scene_saved ( in, type ) || type == in.types.name || in.types.types [ type ].fields.empty ( ) )
			continue;

		bool fits = made.chosen.count ( ) > 1 ? views_inspector_shared ( made, in, type ) : false;

		for ( int32_t index = 0; !fits && made.chosen.count ( ) <= 1 && made.doc && index < in.entities.slots.count ( ); index++ ) {

			world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

			fits = one.valid ( ) && journal_holds ( *made.doc, world::scene_of ( in, one ) ) && world::world_has ( in, one, type );

		}

		if ( fits )
			out.push ( type );

	}

}

void workshop::views_table_rows ( const shell& made, const world::world& in, int32_t type, stock::list < uint64_t >& out ) {

	out.clear ( );

	if ( made.chosen.count ( ) > 1 ) {

		out = made.chosen;

		return;

	}

	for ( int32_t index = 0; made.doc && index < in.entities.slots.count ( ) && out.count ( ) < TABLE_ROWS_MOST; index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) && journal_holds ( *made.doc, world::scene_of ( in, one ) ) && world::world_has ( in, one, type ) )
			out.push ( world::scene_key ( in, one ) );

	}

}

void workshop::views_table_cell ( shell& made, const world::type_record& record, const world::field_record& field, int32_t index, uint64_t id, const uint8_t* data, stock::text& pending ) {

	gui::context& ui = made.ui;
	stock::text value = views_field_text ( *shell_world ( made ), field, data + field.offset );
	stock::text typed;
	stock::writer place;

	place.add ( record.name ).letter ( '.' ).add ( field.name );

	if ( made.play.playing || field.kind == world::field_kind::BUFFER ) {

		int32_t shown = gui::label ( ui, value.get ( ), gui::tone::TEXT, index );

		ui.nodes [ shown ].cut_end = true;

	} else if ( field.kind == world::field_kind::BOOLEAN && field.count == 1 ) {

		gui::align ( ui, gui::row ( ui, place.get ( ), 0.0f ), gui::node_align::CENTER );
		gui::size ( ui, gui::space ( ui, "table truth lead", 0.0f ), made.look.space_small, 0.0f );

		if ( gui::check ( ui, place.get ( ), value == "true", index ) )
			pending = action_line ( "field_set" ).entity ( "id", id ).text ( "field", place.get ( ) ).text ( "values", value == "true" ? "false" : "true" ).take ( );

		gui::end ( ui );

	} else if ( !field.names.empty ( ) && field.count == 1 ) {

		views_table_names ( made, field, place.get ( ), index, id, value, pending );

	} else {

		int32_t at = ui.nodes.count ( );

		if ( gui::field_kept ( gui::text_field ( ui, place.get ( ), value.get ( ), typed, index ) ) && !( typed == value ) )
			pending = action_line ( "field_set" ).entity ( "id", id ).text ( "field", place.get ( ) ).text ( "values", views_field_typed ( field, typed ) ).take ( );

		gui::flat ( ui, at );

	}

}

void workshop::views_table_names ( shell& made, const world::field_record& field, const char* place, int32_t index, uint64_t id, const stock::text& value, stock::text& pending ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > titles;
	stock::text current = value;
	int64_t held = -1;
	int32_t picked = -1;
	int32_t at = ui.nodes.count ( );

	stock::scan_number ( value.get ( ), value.size ( ), held );

	for ( const stock::text& one : field.names )
		titles.push ( naming_label ( one.get ( ) ) );

	if ( held >= 0 && held < titles.count ( ) )
		current = titles [ static_cast < int32_t > ( held ) ];

	if ( gui::choice ( ui, place, current.get ( ), titles, picked, index ) && picked != held )
		pending = action_line ( "field_set" ).entity ( "id", id ).text ( "field", place ).text ( "values", stock::writer ( ).number ( picked ).take ( ) ).take ( );

	gui::flat ( ui, at );

}

bool workshop::views_table_shade ( const world::world& in, const world::field_record& field, const uint8_t* data, float* shade ) {

	bool numbers = field.kind == world::field_kind::FLOAT32 && field.count == 4;
	bool record = field.kind == world::field_kind::RECORD && field.count == 1 && field.record >= 0 && in.types.types [ field.record ].size == TABLE_SHADE_BYTES;

	if ( !field.color || ( !numbers && !record ) )
		return false;

	stock::bytes_copy ( shade, data + field.offset, TABLE_SHADE_BYTES );

	return true;

}

int32_t workshop::views_table_choice ( shell& made, const world::world* in, const stock::list < int32_t >& types ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > files;
	stock::list < stock::text > titles;
	stock::text shown;
	int32_t picked = -1;

	views_rows_types ( made, files );

	if ( types.empty ( ) && files.empty ( ) )
		return -1;

	for ( int32_t one : types ) {

		titles.push ( naming_label ( in->types.types [ one ].name.get ( ) ) );

		if ( shown.empty ( ) || in->types.types [ one ].name == made.table_type )
			shown = titles.back ( );

	}

	for ( const stock::text& one : files )
		titles.push ( one );

	if ( !made.table_file.path.empty ( ) )
		shown = querying_relative ( browsing_root ( *made.at->game ), made.table_file.path );

	int32_t bar = gui::row ( ui, "table bar", made.look.space );

	ui.nodes [ bar ].inset = made.look.space;
	gui::align ( ui, bar, gui::node_align::CENTER );
	gui::label ( ui, "Show", gui::tone::TEXT_DIM );

	int32_t chooser = ui.nodes.count ( );

	if ( gui::choice ( ui, "table type", shown.empty ( ) ? "Pick a table" : shown.get ( ), titles, picked ) && picked >= 0 ) {

		bool file = picked >= types.count ( );

		made.table_file.path = file ? stock::path_join ( browsing_root ( *made.at->game ), files [ picked - types.count ( ) ] ) : stock::text ( );

		if ( !file )
			made.table_type = in->types.types [ types [ picked ] ].name;

	}

	ui.nodes [ chooser ].want_width = TABLE_NAME_WIDTH;

	return bar;

}

void workshop::views_table ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t box = gui::panel ( ui, "table", gui::tone::PANEL, made.look.space_small, made.look.space );
	const world::world* shown = shell_world ( made );
	stock::list < int32_t > types;
	stock::text pending;

	gui::grow ( ui, box, 1.0f );

	if ( shown )
		views_table_types ( made, *shown, types );

	int32_t bar = views_table_choice ( made, shown, types );

	if ( !made.table_file.path.empty ( ) ) {

		rows_look ( made.table_file );
		views_rows ( made, bar );
		gui::end ( ui );

		return;

	}

	if ( !shown || types.empty ( ) ) {

		if ( bar >= 0 )
			gui::end ( ui );

		gui::label ( ui, made.chosen.count ( ) > 1 ? "The selected entities share no component" : "No scene is open, or nothing in it has a component", gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	const world::world& in = *shown;
	int32_t type = types [ 0 ];

	for ( int32_t one : types )
		if ( in.types.types [ one ].name == made.table_type )
			type = one;

	const world::type_record& record = in.types.types [ type ];
	stock::list < uint64_t > rows;

	made.table_type = record.name;
	views_table_rows ( made, in, type, rows );

	int32_t said = gui::label ( ui, stock::writer ( ).number ( rows.count ( ) ).add ( made.chosen.count ( ) > 1 ? " selected entities" : rows.count ( ) == 1 ? " entity has it" : " entities have it" ).take ( ).get ( ), gui::tone::TEXT_DIM );

	gui::grow ( ui, said, 1.0f );
	gui::end ( ui );

	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ box ].id );
	float room = before ? before->width - made.look.space * 2.0f - TABLE_NAME_WIDTH : 0.0f;
	float cell = stock::clamp ( ( room - made.look.space * static_cast < float > ( record.fields.count ( ) + TABLE_EDGE_GAPS ) ) / static_cast < float > ( stock::max ( 1, record.fields.count ( ) ) ), TABLE_CELL_LEAST, TABLE_CELL_MOST );

	gui::grow ( ui, gui::column ( ui, "table body" ), 1.0f );

	int32_t header = gui::row ( ui, "table header", made.look.space );

	gui::align ( ui, header, gui::node_align::CENTER );
	ui.nodes [ header ].fill = gui::tone::RAISED;
	ui.nodes [ header ].ruled = true;
	ui.nodes [ header ].want_height = made.look.control_height;

	int32_t title = gui::label ( ui, "Entity", gui::tone::TEXT_DIM );

	ui.nodes [ title ].want_width = TABLE_NAME_WIDTH;
	ui.nodes [ title ].inset = made.look.space;
	gui::with_icon ( ui, title, gui::glyph::ENTITY, gui::tone::TEXT_DIM );

	for ( int32_t f = 0; f < record.fields.count ( ); f++ ) {

		int32_t name = gui::label ( ui, naming_label ( record.fields [ f ].name.get ( ) ).get ( ), gui::tone::TEXT_DIM, f );

		ui.nodes [ name ].want_width = cell;
		ui.nodes [ name ].inset = made.look.space;
		ui.nodes [ name ].cut_end = true;

	}

	gui::row ( ui, "table edge" );
	gui::end ( ui );
	gui::end ( ui );

	int32_t list = gui::scroller ( ui, "table rows" );

	gui::grow ( ui, list, 1.0f );

	for ( int32_t r = 0; r < rows.count ( ); r++ ) {

		world::entity one = world::scenes_find ( in, rows [ r ] );
		const uint8_t* data = one.valid ( ) ? world::world_read ( in, one, type ) : nullptr;
		stock::writer key;

		if ( !data )
			continue;

		key.add ( "row " ).natural ( rows [ r ] );

		int32_t line = gui::row ( ui, key.get ( ), made.look.space );
		int32_t name = ui.nodes.count ( );

		gui::align ( ui, line, gui::node_align::CENTER );
		ui.nodes [ line ].ruled = true;
		ui.nodes [ line ].want_height = made.look.control_height + made.look.space_small;

		if ( gui::selectable ( ui, naming_title ( in, one ).get ( ), choosing_has ( made, rows [ r ] ), r ) && made.chosen.count ( ) <= 1 )
			choosing_only ( made, rows [ r ] );

		gui::with_icon ( ui, name, views_hierarchy_glyph ( in, one ), gui::tone::TEXT_DIM );
		ui.nodes [ name ].want_width = TABLE_NAME_WIDTH;
		ui.nodes [ name ].cut_end = true;

		for ( int32_t f = 0; f < record.fields.count ( ); f++ ) {

			float shade [ 4 ] = { };
			int32_t at = gui::row ( ui, "table cell", 0.0f, 0.0f, f );

			gui::align ( ui, at, gui::node_align::CENTER );
			ui.nodes [ at ].want_width = cell;

			if ( views_table_shade ( in, record.fields [ f ], data, shade ) )
				gui::swatch ( ui, "table swatch", shade, CHECK_SIZE + 4.0f );

			int32_t held = ui.nodes.count ( );

			views_table_cell ( made, record, record.fields [ f ], f, rows [ r ], data, pending );
			gui::grow ( ui, held, 1.0f );
			gui::end ( ui );

		}

		gui::row ( ui, "table edge" );
		gui::end ( ui );
		gui::end ( ui );

	}

	gui::end ( ui );
	gui::end ( ui );
	gui::end ( ui );

	if ( !pending.empty ( ) )
		shell_act ( made, pending.get ( ) );

}