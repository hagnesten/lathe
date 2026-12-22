#include "workshop/views/shortcuts/shortcuts.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/keys/keys.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/icon/icon.h"
#include "stock/strings/writer/writer.h"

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

	if ( picked && !picked->shortcut.empty ( ) && shell_button ( made, "Clear", "shortcut_set" ) )
		pending = stock::text ( stock::writer ( ).add ( "shortcut_set action=" ).add ( picked->name ).get ( ) );

	if ( picked && !( picked->shortcut == picked->standard ) && shell_button ( made, "Reset", "shortcut_reset" ) )
		pending = stock::text ( stock::writer ( ).add ( "shortcut_reset action=" ).add ( picked->name ).get ( ) );

	if ( changed && shell_button ( made, "Reset all", "shortcut_reset" ) )
		pending = stock::text ( "shortcut_reset" );

	gui::end ( ui );

	stock::text filter = ui.nodes [ search ].focused ? ui.editing : made.shortcuts_search;

	gui::scroller ( ui, "rows", made.look.space_small );

	for ( int32_t i = 0; made.registry && i < made.registry->actions.count ( ); i++ ) {

		const action_definition& one = made.registry->actions [ i ];
		stock::writer haystack;

		haystack.add ( one.title ).letter ( ' ' ).add ( one.name ).letter ( ' ' ).add ( one.shortcut );

		if ( !stock::contains_folded ( haystack.get ( ), filter.get ( ) ) )
			continue;

		int32_t row = gui::row ( ui, one.name.get ( ), made.look.space );
		int32_t title = gui::label ( ui, one.title.get ( ), &one == picked ? gui::tone::ACCENT : gui::tone::TEXT, i );
		stock::text pressed;

		gui::align ( ui, row, gui::node_align::CENTER );
		gui::grow ( ui, title, 1.0f );
		gui::keep_start ( ui, title );
		gui::tip ( ui, title, stock::text ( stock::writer ( ).add ( one.name ).add ( ": " ).add ( one.description ).get ( ) ).get ( ) );

		int32_t field = ui.nodes.count ( );

		if ( gui::keys_field ( ui, "keys", one.shortcut.get ( ), pressed, i ) && !( pressed == one.shortcut ) )
			pending = stock::text ( stock::writer ( ).add ( "shortcut_set action=" ).add ( one.name ).add ( " keys=" ).add ( actions_quoted ( pressed ) ).get ( ) );

		if ( ui.nodes [ field ].focused )
			made.shortcut_picked = one.name;

		gui::field_hint ( ui, field, "none" );
		ui.nodes [ field ].want_width = SHORTCUTS_KEYS_WIDTH;
		gui::end ( ui );

	}

	gui::end ( ui );
	gui::end ( ui );

	if ( !pending.empty ( ) )
		shell_act ( made, pending.get ( ) );

}