#include "workshop/views/start/start.h"
#include "workshop/kits/kits.h"
#include "workshop/project/project.h"
#include "workshop/stowing/stowing.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/scroller/scroller.h"
#include "os/time/clock/clock.h"
#include "stock/calendar/dates/dates.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_start ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t page = gui::row ( ui, "start", made.look.space_large, made.look.space_large );

	gui::grow ( ui, page, 1.0f );
	views_start_recent ( made );
	views_start_side ( made );
	gui::end ( ui );

}

void workshop::views_start_recent ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t open = gui::panel ( ui, "recent", gui::tone::PANEL, made.look.space, made.look.space_large );
	int32_t search = 0;
	stock::text typed;

	gui::grow ( ui, open, 1.0f );
	gui::label ( ui, "Open recent", gui::tone::TEXT );
	search = ui.nodes.count ( );

	gui::field_end searched = gui::text_field ( ui, "recent search", made.hub_search.get ( ), typed );

	if ( gui::field_kept ( searched ) )
		made.hub_search = typed;

	if ( searched == gui::field_end::ENTERED )
		views_start_enter ( made );

	gui::field_hint ( ui, search, "Search recent projects, or type a project's path" );
	gui::with_icon ( ui, search, gui::glyph::SEARCH, gui::tone::TEXT_DIM );

	stock::text filter = ui.nodes [ search ].focused ? ui.editing : made.hub_search;
	int64_t offset = made.hub_offset;
	int64_t now = os::calendar_now ( ) + offset;
	int32_t group = -1;
	int32_t shown = 0;
	stock::text wanted;

	gui::scroller ( ui, "recent list", 0.0f );

	for ( int32_t i = 0; i < made.hub_entries.count ( ); i++ ) {

		const hub_entry& one = made.hub_entries [ i ];

		if ( !hub_matches ( one, filter ) )
			continue;

		int32_t in = hub_group ( one.opened + offset, now, one.pinned );

		if ( in != group ) {

			if ( group >= 0 ) {

				gui::size ( ui, gui::column ( ui, hub_group_name ( in ) ), 0.0f, made.look.space );
				gui::end ( ui );

			}

			int32_t named = gui::label ( ui, hub_group_name ( in ), gui::tone::TEXT_DIM, in );

			ui.nodes [ named ].inset = made.look.space_small;
			ui.nodes [ named ].want_height = made.look.control_height;
			group = in;

		}

		views_start_row ( made, one, in, wanted );
		shown++;

	}

	if ( made.hub_entries.empty ( ) )
		gui::label ( ui, "No recent projects yet. Open one from disk or make a new one.", gui::tone::TEXT_DIM );
	else if ( shown == 0 )
		gui::label ( ui, "No recent project matches. Press Enter to open a typed path.", gui::tone::TEXT_DIM );

	gui::end ( ui );
	gui::end ( ui );

	if ( wanted.empty ( ) )
		return;

	shell_act ( made, wanted.get ( ) );
	hub_find ( made.hub_recent, made.hub_entries );

}

void workshop::views_start_row ( shell& made, const hub_entry& one, int32_t group, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::writer key;
	stock::writer when;

	key.add ( "recent " ).add ( one.path );

	int32_t row = gui::row ( ui, key.get ( ), made.look.space, made.look.space_small );
	bool clicked = gui::nodes_press ( ui, row );
	bool hovered = ui.nodes [ row ].hovered;
	bool pressed = ui.nodes [ row ].pressed;
	float side = made.look.control_height;
	bool pin = false;
	bool forget = false;

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].radius = made.look.radius;
	ui.nodes [ row ].fill = pressed ? gui::tone::CONTROL_PRESS : hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
	gui::icon ( ui, "kind", gui::glyph::GAME, START_ICON, gui::tone::TEXT_DIM );

	int32_t words = gui::column ( ui, "words", START_LINE_GAP );

	gui::grow ( ui, words, 1.0f );
	gui::label_name ( ui, one.name.get ( ), gui::tone::TEXT );

	int32_t where = gui::label ( ui, ( one.place.empty ( ) ? one.path : one.place ).get ( ), gui::tone::TEXT_DIM );

	ui.nodes [ where ].cut_middle = true;
	gui::end ( ui );

	if ( one.opened > 0 ) {

		stock::date_parts parts = stock::dates_split ( one.opened + made.hub_offset );

		if ( group == 1 || group == 2 )
			stock::dates_write_time ( parts, when );
		else
			stock::dates_write_day ( parts, when );

	}

	int32_t date = gui::label ( ui, when.get ( ), gui::tone::TEXT_DIM );

	ui.nodes [ date ].want_width = START_DATE_WIDTH;
	ui.nodes [ date ].cut_start = true;

	int32_t pin_at = ui.nodes.count ( );

	if ( hovered || one.pinned ) {

		pin = gui::button ( ui, one.pinned ? "Unpin" : "Pin" );
		gui::with_icon ( ui, pin_at, gui::glyph::PIN, one.pinned ? gui::tone::ACCENT : gui::tone::TEXT_DIM );
		gui::icon_only ( ui, pin_at );
		gui::flat ( ui, pin_at );
		gui::tip ( ui, pin_at, one.pinned ? "Unpin: let it move down the list again" : "Pin: keep it at the top of the list" );
		ui.nodes [ pin_at ].want_width = side;
		ui.nodes [ pin_at ].want_height = side;

	} else {

		gui::size ( ui, gui::row ( ui, "pin room" ), side, side );
		gui::end ( ui );

	}

	int32_t forget_at = ui.nodes.count ( );

	if ( hovered ) {

		forget = gui::button ( ui, "Remove from list" );
		gui::with_icon ( ui, forget_at, gui::glyph::CLOSE_WINDOW, gui::tone::TEXT_DIM );
		gui::icon_only ( ui, forget_at );
		gui::flat ( ui, forget_at );
		gui::tip ( ui, forget_at, "Remove from the list; the project's files stay" );
		ui.nodes [ forget_at ].want_width = side;
		ui.nodes [ forget_at ].want_height = side;
		ui.nodes [ forget_at ].icon_size = 8.0f;

	} else {

		gui::size ( ui, gui::row ( ui, "forget room" ), side, side );
		gui::end ( ui );

	}

	gui::end ( ui );

	if ( pin ) {

		wanted = action_line ( "project_pin" ).text ( "path", one.path ).truth ( "pinned", !one.pinned ).take ( );

	} else if ( forget ) {

		wanted = action_line ( "project_forget" ).text ( "path", one.path ).take ( );

	} else if ( clicked ) {

		made.hub_choice = one.path;

	}

}

bool workshop::views_start_action ( shell& made, const char* key, gui::glyph shape, const char* title, const char* note ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, key, made.look.space, made.look.space );
	bool clicked = gui::nodes_press ( ui, row );
	bool hovered = ui.nodes [ row ].hovered;
	bool pressed = ui.nodes [ row ].pressed;

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].radius = made.look.radius;
	ui.nodes [ row ].fill = pressed ? gui::tone::CONTROL_PRESS : hovered ? gui::tone::CONTROL_HOVER : gui::tone::CONTROL;
	gui::icon ( ui, "mark", shape, START_BIG_ICON, gui::tone::ACCENT );

	int32_t words = gui::column ( ui, "words", START_LINE_GAP );

	gui::grow ( ui, words, 1.0f );
	gui::label ( ui, title, gui::tone::TEXT );
	gui::label ( ui, note, gui::tone::TEXT_DIM );
	gui::end ( ui );
	gui::end ( ui );

	return clicked;

}

bool workshop::views_start_kit ( shell& made, const starter_kit& kit, bool picked ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, stock::writer ( ).add ( "kit " ).add ( kit.key ).take ( ).get ( ), made.look.space, made.look.space );
	bool clicked = gui::nodes_press ( ui, row );
	bool hovered = ui.nodes [ row ].hovered;
	bool pressed = ui.nodes [ row ].pressed;

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].radius = made.look.radius;
	ui.nodes [ row ].fill = pressed ? gui::tone::CONTROL_PRESS : hovered ? gui::tone::CONTROL_HOVER : picked ? gui::tone::CONTROL : gui::tone::NONE;
	gui::icon ( ui, "mark", kit.mark, START_ICON, picked ? gui::tone::ACCENT : gui::tone::TEXT_DIM );

	int32_t words = gui::column ( ui, "words", START_LINE_GAP );

	gui::grow ( ui, words, 1.0f );
	gui::label ( ui, kit.title, gui::tone::TEXT );
	gui::label ( ui, kit.about, gui::tone::TEXT_DIM );
	gui::end ( ui );
	gui::icon ( ui, "picked", picked ? gui::glyph::CHECK : gui::glyph::BLANK, START_CHECK, gui::tone::ACCENT );
	gui::end ( ui );

	return clicked;

}

void workshop::views_start_enter ( shell& made ) {

	stock::text file;
	stock::text why;

	if ( made.hub_search.empty ( ) )
		return;

	if ( project_locate ( made.hub_search, file, why ) ) {

		made.hub_choice = file;

		return;

	}

	for ( const hub_entry& one : made.hub_entries ) {

		if ( hub_matches ( one, made.hub_search ) ) {

			made.hub_choice = one.path;

			return;

		}

	}

	shell_say ( made, why.get ( ) );
	made.status_wrong = true;

}

void workshop::views_start_side ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t side = gui::column ( ui, "side", made.look.space_large );

	gui::size ( ui, side, START_SIDE_WIDTH, 0.0f );

	gui::panel ( ui, "get started", gui::tone::PANEL, made.look.space, made.look.space_large );
	gui::label ( ui, "Get started", gui::tone::TEXT );

	if ( made.doc && made.at && made.at->game ) {

		stock::text back ( stock::writer ( ).add ( "Back to " ).add ( made.at->game->name ).get ( ) );

		if ( views_start_action ( made, "back", gui::glyph::UNDO, back.get ( ), "Return to the project that is still open" ) ) {

			made.hub = false;
			made.status = stock::text ( "Ready" );

		}

	}

	if ( views_start_action ( made, "open project", gui::glyph::FOLDER, "Open a project", "Pick a .lathe file on disk" ) )
		shell_act ( made, "project_open_pick" );

	gui::end ( ui );
	views_start_new ( made );
	gui::end ( ui );

}

void workshop::views_start_kits ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t own = made.hub_starters.count ( );
	float wanted = static_cast < float > ( KITS_COUNT + own ) * START_KIT_HEIGHT + ( own > 0 ? made.look.control_height : 0.0f );
	float room = ui.height - START_ABOVE_KITS - START_BELOW_KITS;

	if ( made.doc && made.at && made.at->game )
		room -= START_KIT_HEIGHT + made.look.space;

	int32_t list = gui::scroller ( ui, "starters" );

	gui::size ( ui, list, 0.0f, stock::min ( wanted, stock::max ( room, START_KITS_LEAST ) ) );

	for ( int32_t i = 0; i < KITS_COUNT; i++ )
		if ( views_start_kit ( made, kits_at ( i ), i == made.hub_kit ) )
			made.hub_kit = i;

	if ( own > 0 ) {

		int32_t named = gui::label ( ui, "Your starters", gui::tone::TEXT_DIM );

		ui.nodes [ named ].inset = made.look.space;
		ui.nodes [ named ].want_height = made.look.control_height;

	}

	for ( int32_t i = 0; i < made.hub_starters.count ( ); i++ ) {

		stock::text key = stock::writer ( ).add ( "own " ).add ( made.hub_starters [ i ].name ).take ( );
		starter_kit kit;

		kit.key = key.get ( );
		kit.title = made.hub_starters [ i ].name.get ( );
		kit.about = "Saved from a project of yours";
		kit.mark = gui::glyph::FOLDER;

		if ( views_start_kit ( made, kit, made.hub_kit == KITS_COUNT + i ) )
			made.hub_kit = KITS_COUNT + i;

	}

	gui::end ( ui );

}

void workshop::views_start_new ( shell& made ) {

	gui::context& ui = made.ui;
	gui::panel ( ui, "new", gui::tone::PANEL, made.look.space, made.look.space_large );
	stock::text typed;
	int32_t field = 0;

	gui::label ( ui, "New project", gui::tone::TEXT );
	gui::label ( ui, "Pick what to start from; its code is yours to change", gui::tone::TEXT_DIM );

	views_start_kits ( made );
	field = ui.nodes.count ( );

	gui::field_end named = gui::text_field ( ui, "project name", made.hub_name.get ( ), typed );

	if ( gui::field_kept ( named ) )
		made.hub_name = typed;

	gui::field_hint ( ui, field, "Name" );
	gui::keep_end ( ui, gui::label ( ui, stock::writer ( ).add ( "In " ).add ( made.hub_folder ).take ( ).get ( ), gui::tone::TEXT_DIM ) );
	gui::row ( ui, "create row", made.look.space );
	gui::space ( ui, "gap", 1.0f );

	if ( gui::button ( ui, "Create" ) || named == gui::field_end::ENTERED ) {

		stock::text made_path;
		stock::text why;

		int32_t own = made.hub_kit - KITS_COUNT;

		if ( made.hub_name.empty ( ) )
			shell_say ( made, "give the new project a name first" );
		else if ( own >= 0 && own < made.hub_starters.count ( ) ? stowing_make ( made.hub_starters [ own ], made.hub_folder, made.hub_name, made_path, why ) : starter_make ( made.hub_folder, made.hub_name, made_path, why, &kits_at ( made.hub_kit ) ) )
			made.hub_choice = made_path;
		else
			shell_say ( made, why.get ( ) );

	}

	gui::end ( ui );
	gui::end ( ui );

}