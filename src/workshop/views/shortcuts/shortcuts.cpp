#include "workshop/views/shortcuts/shortcuts.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/menus/menus.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/keys/keys.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/fold/fold.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/button/button.h"
#include "stock/strings/writer/writer.h"
#include "workshop/keying/keying.h"

void workshop::views_shortcuts ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t box = gui::panel ( ui, "shortcuts", gui::tone::PANEL, made.look.space_small, made.look.space );
	stock::text pending;
	const action_definition* picked = made.registry && !made.shortcut_picked.empty ( ) ? actions_find ( *made.registry, made.shortcut_picked.get ( ) ) : nullptr;
	bool changed = false;

	for ( int32_t i = 0; made.registry && i < made.registry->actions.count ( ); i++ )
		changed = changed || !( made.registry->actions [ i ].shortcut == made.registry->actions [ i ].standard );

	gui::grow ( ui, box, 1.0f );

	int32_t top = gui::row ( ui, "top", made.look.space_small );
	int32_t search = ui.nodes.count ( );
	stock::text typed;

	gui::align ( ui, top, gui::node_align::CENTER );

	if ( gui::field_kept ( gui::text_field ( ui, "shortcuts search", made.shortcuts_search.get ( ), typed ) ) )
		made.shortcuts_search = typed;

	gui::field_hint ( ui, search, "Search actions" );
	gui::with_icon ( ui, search, gui::glyph::SEARCH, gui::tone::TEXT_DIM );
	gui::grow ( ui, search, 1.0f );

	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ box ].id );
	bool wide = !before || before->width >= SHORTCUTS_WIDE;
	stock::text pressed;
	int32_t finder = ui.nodes.count ( );

	if ( gui::keys_field ( ui, "shortcuts keys", made.shortcuts_keys.get ( ), pressed ) )
		made.shortcuts_keys = keying_alias ( pressed.get ( ) );

	gui::field_hint ( ui, finder, "Find by keys" );
	gui::tip ( ui, finder, "Click, then press keys to see the action they run" );
	ui.nodes [ finder ].want_width = SHORTCUTS_KEYS_WIDTH;

	if ( !made.shortcuts_keys.empty ( ) && gui::button ( ui, "Show all" ) )
		made.shortcuts_keys = stock::text ( );

	if ( !wide ) {

		gui::end ( ui );
		gui::align ( ui, gui::row ( ui, "tools", made.look.space_small ), gui::node_align::CENTER );

	}

	if ( shell_button ( made, "Import...", "shortcut_import" ) )
		made.settings_browse = stock::text ( KEYING_BROWSE "import" );

	if ( shell_button ( made, "Export...", "shortcut_export" ) )
		made.settings_browse = stock::text ( KEYING_BROWSE "export" );

	if ( picked && !picked->shortcut.empty ( ) && shell_button ( made, "Clear", "shortcut_set" ) )
		pending = action_line ( "shortcut_set" ).text ( "action", picked->name ).take ( );

	if ( picked && !( picked->shortcut == picked->standard ) && shell_button ( made, "Reset", "shortcut_reset" ) )
		pending = action_line ( "shortcut_reset" ).text ( "action", picked->name ).take ( );

	stock::text why;

	if ( picked && tooling_find ( made.bar, picked->name.get ( ) ) >= 0 ) {

		if ( shell_button ( made, "Take off tool bar", "toolbar_remove" ) )
			pending = action_line ( "toolbar_remove" ).text ( "line", picked->name ).take ( );

	} else if ( picked && tooling_runs ( *picked, picked->name, why ) && shell_button ( made, "Add to tool bar", "toolbar_add" ) ) {

		pending = action_line ( "toolbar_add" ).text ( "line", picked->name ).take ( );

	}

	if ( changed && shell_button ( made, "Reset all", "shortcut_reset" ) )
		pending = stock::text ( "shortcut_reset" );

	gui::end ( ui );

	stock::text filter = ui.nodes [ search ].focused ? ui.editing : made.shortcuts_search;
	stock::list < stock::text > menus;

	shell_menu_names ( made, menus );
	menus.push ( stock::text ( ) );
	gui::scroller ( ui, "rows", made.look.space_small );

	if ( made.registry && !made.shortcuts_keys.empty ( ) && !keying_holder ( *made.registry, made.shortcuts_keys ) )
		gui::label ( ui, stock::writer ( ).add ( "No action runs on " ).add ( made.shortcuts_keys ).take ( ).get ( ), gui::tone::TEXT_DIM );

	for ( int32_t m = 0; m < menus.count ( ); m++ )
		views_shortcuts_menu ( made, menus [ m ], m, filter, picked, wide, pending );

	gui::end ( ui );
	gui::end ( ui );

	if ( !pending.empty ( ) )
		shell_act ( made, pending.get ( ) );

}

void workshop::views_shortcuts_menu ( shell& made, const stock::text& menu, int32_t index, const stock::text& filter, const action_definition* picked, bool wide, stock::text& pending ) {

	stock::list < int32_t > rows;
	int32_t keyed = 0;

	for ( int32_t i = 0; made.registry && i < made.registry->actions.count ( ); i++ ) {

		const action_definition& one = made.registry->actions [ i ];
		int32_t slash = one.menu.find ( "/" );
		stock::text top = slash > 0 ? one.menu.part ( 0, slash ) : stock::text ( );
		stock::writer haystack;

		haystack.add ( one.title ).letter ( ' ' ).add ( one.name ).letter ( ' ' ).add ( one.shortcut );

		if ( !( top == menu ) || !stock::contains_folded ( haystack.get ( ), filter.get ( ) ) )
			continue;

		if ( !made.shortcuts_keys.empty ( ) && !( one.shortcut == made.shortcuts_keys ) )
			continue;

		rows.push ( i );
		keyed += one.shortcut.empty ( ) ? 0 : 1;

	}

	if ( rows.empty ( ) )
		return;

	stock::writer total;
	int32_t folded = made.shortcuts_folded.find ( menu );
	bool open = folded < 0 || !filter.empty ( ) || !made.shortcuts_keys.empty ( );

	total.number ( keyed ).add ( " of " ).number ( rows.count ( ) ).add ( " with keys" );

	if ( gui::fold ( made.ui, "shortcuts menu", menu.empty ( ) ? "Not in a menu" : menu.get ( ), "", total.get ( ), open, index ) ) {

		if ( folded >= 0 )
			made.shortcuts_folded.remove ( folded );
		else
			made.shortcuts_folded.push ( menu );

	}

	for ( int32_t i = 0; open && i < rows.count ( ); i++ )
		views_shortcuts_row ( made, rows [ i ], &made.registry->actions [ rows [ i ] ] == picked, wide, pending );

}

void workshop::views_shortcuts_row ( shell& made, int32_t index, bool picked, bool wide, stock::text& pending ) {

	gui::context& ui = made.ui;
	const action_definition& one = made.registry->actions [ index ];
	stock::text pressed;
	int32_t row = gui::row ( ui, one.name.get ( ), made.look.space );

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].radius = made.look.radius;
	ui.nodes [ row ].inset = made.look.space_small;
	ui.nodes [ row ].fill = ui.nodes [ row ].hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;

	int32_t title = gui::label ( ui, one.title.get ( ), picked ? gui::tone::MARK : gui::tone::TEXT, index );

	gui::keep_start ( ui, title );
	ui.nodes [ title ].cut_end = true;
	gui::tip ( ui, title, stock::writer ( ).add ( one.name ).add ( ": " ).add ( one.description ).take ( ).get ( ) );

	if ( wide ) {

		gui::size ( ui, title, SHORTCUTS_TITLE_WIDTH, 0.0f );

		int32_t told = gui::label ( ui, one.description.get ( ), gui::tone::TEXT_DIM, index );

		gui::grow ( ui, told, 1.0f );
		gui::keep_start ( ui, told );
		ui.nodes [ told ].cut_end = true;

	} else {

		gui::grow ( ui, title, 1.0f );

	}

	int32_t field = ui.nodes.count ( );

	if ( gui::keys_field ( ui, "keys", one.shortcut.get ( ), pressed, index ) && !( pressed == one.shortcut ) )
		pending = action_line ( "shortcut_set" ).text ( "action", one.name ).text ( "keys", pressed ).take ( );

	if ( ui.nodes [ field ].focused )
		made.shortcut_picked = one.name;

	gui::field_hint ( ui, field, "none" );
	ui.nodes [ field ].want_width = SHORTCUTS_KEYS_WIDTH;
	gui::end ( ui );

}