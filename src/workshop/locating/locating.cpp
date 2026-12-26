#include "workshop/locating/locating.h"
#include "workshop/viewing/viewing.h"
#include "workshop/views/hierarchy/hierarchy.h"
#include "world/assets/assets.h"
#include "world/scenes/scenes.h"
#include "workshop/browsing/browsing.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/menu/menu.h"
#include "gui/widgets/scroller/scroller.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "stock/strings/paths/paths.h"

void workshop::shell_finder ( shell& made ) {

	gui::context& ui = made.ui;
	bool opening = made.finder.open && !made.finder.shown;

	made.finder.shown = made.finder.open;

	if ( !made.finder.open || !made.registry || !made.at )
		return;

	if ( opening ) {

		made.finder.root = made.at->game ? browsing_root ( *made.at->game ) : stock::text ( );
		made.finder.typed = stock::text ( );
		finding_files ( made.finder.root, made.finder.files );

	}

	float width = stock::min ( SHELL_FINDER_WIDTH, ui.width - made.look.space * 4.0f );
	int32_t box = gui::overlay ( ui, "finder", stock::round ( ( ui.width - width ) * 0.5f ), SHELL_MENU_HEIGHT + SHELL_TOOLS_HEIGHT + made.look.space * 2.0f, width, 0.0f, gui::tone::RAISED );

	ui.nodes [ box ].padding = made.look.space;
	ui.nodes [ box ].gap = made.look.space_small;
	gui::blocking ( ui, box );

	bool picking = made.finder.target.active;
	stock::text hint ( "Find actions, entities and files" );

	if ( picking )
		hint = stock::text ( stock::writer ( ).add ( "Pick " ).add ( made.finder.target.kind == TARGETING_ENTITY ? "an entity" : stock::text ( stock::writer ( ).add ( "a " ).add ( targeting_asset_name ( made.finder.target.asset ) ).get ( ) ).get ( ) ).add ( " for " ).add ( made.finder.target.title ).get ( ) );

	if ( picking )
		gui::label ( ui, hint.get ( ), gui::tone::TEXT_DIM );

	int32_t field = ui.nodes.count ( );
	stock::text typed;
	gui::field_end how = gui::text_field ( ui, "find", made.finder.typed.get ( ), typed );

	gui::field_hint ( ui, field, picking ? "Type to narrow" : hint.get ( ) );

	if ( opening ) {

		ui.focus = ui.nodes [ field ].id;
		ui.editing = made.finder.start;
		ui.caret = ui.editing.size ( );
		made.finder.start = stock::text ( );

	}

	if ( gui::field_kept ( how ) )
		made.finder.typed = typed;

	stock::text query = ui.focus == ui.nodes [ field ].id ? ui.editing : made.finder.typed;
	action_context here = *made.at;
	stock::list < find_hit > hits;
	const world::world* in = shell_world ( made );

	here.selection.clear ( );

	if ( made.selected )
		here.selection.push ( made.selected );

	if ( picking )
		finding_search_for ( in, made.doc ? journal_span ( *made.doc ) : 0, made.finder.files, made.finder.target, query.get ( ), hits );
	else
		finding_search ( *made.registry, here, in, made.doc ? journal_span ( *made.doc ) : 0, made.finder.root, made.finder.files, query.get ( ), hits );

	int32_t picked = how == gui::field_end::ENTERED && !hits.empty ( ) && hits [ 0 ].ready ? 0 : -1;
	float top = ui.nodes [ box ].place_y + made.look.space * 2.0f + made.look.control_height + made.look.space_small + ( picking ? made.look.control_height + made.look.space_small : 0.0f );
	bool scrolls = false;
	int32_t list = gui::scroller ( ui, "hits" );

	ui.nodes [ list ].grow = 0.0f;
	ui.nodes [ list ].want_height = shell_list_height ( made, top, stock::max ( 1, hits.count ( ) ), 0.0f, scrolls );

	for ( int32_t i = 0; i < hits.count ( ); i++ )
		if ( gui::menu_item ( ui, hits [ i ].words.get ( ), hits [ i ].words.get ( ), hits [ i ].detail.get ( ), hits [ i ].ready, i ) )
			picked = i;

	if ( hits.empty ( ) )
		gui::label ( ui, query.empty ( ) ? "Type to find" : "Nothing found", gui::tone::TEXT_DIM );

	gui::end ( ui );
	gui::end ( ui );

	if ( picked < 0 )
		return;

	made.finder.open = false;
	made.finder.shown = false;
	ui.focus = 0;

	if ( picking ) {

		shell_reference_pick ( made, hits [ picked ] );

		return;

	}

	shell_finder_pick ( made, hits [ picked ] );

}

void workshop::shell_reference_pick ( shell& made, const find_hit& hit ) {

	find_target target = made.finder.target;
	stock::text values;

	made.finder.target.active = false;

	if ( target.kind == TARGETING_ENTITY )
		values = hit.id ? stock::text ( stock::writer ( ).letter ( '@' ).natural ( hit.id ).get ( ) ) : stock::text ( "none" );
	else
		values = targeting_text_value ( hit.line );

	if ( !target.object.empty ( ) && hit.line.empty ( ) )
		shell_act ( made, action_line ( "object_reset" ).text ( "path", target.object ).text ( "field", target.field ) );
	else if ( !target.object.empty ( ) )
		shell_act ( made, action_line ( "object_set" ).text ( "path", target.object ).text ( "field", target.field ).text ( "values", values ) );
	else
		shell_act ( made, action_line ( "field_set" ).entity ( "id", target.entity ).text ( "field", target.field ).text ( "values", values ) );

}

void workshop::shell_finder_pick ( shell& made, const find_hit& hit ) {

	if ( hit.kind == FINDING_ENTITY ) {

		made.selected = hit.id;

		const world::world* in = shell_world ( made );
		world::entity one = in ? world::scenes_find ( *in, hit.id ) : world::entity ( );

		if ( one.valid ( ) )
			made.status = stock::text ( stock::writer ( ).add ( "Selected " ).add ( naming_title ( *in, one ) ).get ( ) );

		return;

	}

	if ( hit.kind == FINDING_FILE && hit.path.ends ( ".scene" ) ) {

		shell_act ( made, action_line ( "scene_open" ).text ( "path", hit.path ) );

		return;

	}

	if ( hit.kind == FINDING_FILE ) {

		made.content.folder = stock::path_parent ( hit.path );
		made.content.picked = hit.path;
		shell_show ( made, dock_view::CONTENT );

		return;

	}

	if ( hit.asks ) {

		made.console_wants = hit.line;
		shell_show ( made, dock_view::CONSOLE );

		return;

	}

	shell_act ( made, hit.line.get ( ) );

}

void workshop::shell_row_marks ( shell& made ) {

	gui::context& ui = made.ui;

	if ( !made.hierarchy.dragging.moving )
		return;

	const world::world* in = shell_world ( made );
	world::entity one = in ? world::scenes_find ( *in, made.hierarchy.dragging.id ) : world::entity ( );

	for ( const row_place& place : made.rows ) {

		if ( place.id == made.hierarchy.dragging.id || !dock_box_hit ( place.box, ui.pointer.x, ui.pointer.y ) )
			continue;

		int32_t edge = views_hierarchy_edge ( made, place, ui.pointer.y );

		if ( edge == 0 )
			gui::overlay ( ui, "row drop", place.box.x, place.box.y, place.box.width, place.box.height, gui::tone::ACCENT_SOFT );
		else
			gui::overlay ( ui, "row drop", place.box.x, edge < 0 ? place.box.y - HIERARCHY_LINE * 0.5f : place.box.y + place.box.height - HIERARCHY_LINE * 0.5f, place.box.width, HIERARCHY_LINE, gui::tone::ACCENT );

		gui::end ( ui );

	}

	int32_t ghost = gui::overlay ( ui, "row ghost", ui.pointer.x + SHELL_GHOST_OFFSET, ui.pointer.y + SHELL_GHOST_OFFSET, 0.0f, 0.0f, gui::tone::RAISED );

	ui.nodes [ ghost ].padding = made.look.space_small;
	ui.nodes [ ghost ].inset = made.look.space_small;
	gui::label ( ui, one.valid ( ) ? naming_title ( *in, one ).get ( ) : "" );
	gui::end ( ui );

}

void workshop::shell_rows ( shell& made ) {

	made.rows.clear ( );

	for ( row_place place : made.rows_building ) {

		const gui::node& one = made.ui.nodes [ place.node ];

		place.box.x = one.x;
		place.box.y = one.y;
		place.box.width = one.width;
		place.box.height = one.height;
		made.rows.push ( place );

	}

	made.rows_building.clear ( );

	if ( made.rows_panel < 0 )
		return;

	const gui::node& panel = made.ui.nodes [ made.rows_panel ];

	made.rows_box.x = panel.x;
	made.rows_box.y = panel.y;
	made.rows_box.width = panel.width;
	made.rows_box.height = panel.height;

}