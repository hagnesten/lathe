#include "workshop/toolbar/toolbar.h"
#include "workshop/menus/menus.h"
#include "workshop/viewing/viewing.h"
#include "world/assets/assets.h"
#include "workshop/arranging/arranging.h"
#include "gui/widgets/floating/floating.h"
#include "os/files/folders/folders.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/slider/slider.h"
#include "gui/widgets/icon/icon.h"
#include "gui/paint/paint.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "stock/strings/paths/paths.h"

bool workshop::shell_caption_button ( shell& made, const char* words, const char* action, gui::glyph shape, bool closing ) {

	gui::context& ui = made.ui;
	int32_t at = ui.nodes.count ( );
	bool clicked = gui::button ( ui, words );
	gui::node& one = ui.nodes [ at ];

	gui::with_icon ( ui, at, shape );
	gui::icon_only ( ui, at );
	gui::flat ( ui, at );
	gui::tip ( ui, at, shell_tip ( made, action ).get ( ) );
	one.want_width = SHELL_CAPTION_BUTTON;
	one.want_height = SHELL_MENU_HEIGHT;
	one.icon_size = SHELL_CAPTION_GLYPH;
	one.square = true;

	if ( closing ) {

		one.hover_fill = gui::tone::DANGER;
		one.hover_ink = gui::tone::ACCENT_TEXT;

	}

	made.caption_nodes.push ( at );

	if ( clicked )
		shell_act ( made, action );

	return clicked;

}

void workshop::shell_bar ( shell& made ) {

	gui::context& ui = made.ui;

	shell_caption ( made );

	int32_t tools = gui::row ( ui, "tools" );

	ui.nodes [ tools ].inset = made.look.space_small;
	gui::size ( ui, tools, 0.0f, SHELL_TOOLS_HEIGHT );
	gui::align ( ui, tools, gui::node_align::CENTER );
	shell_tools_edit ( made );
	shell_tools_play ( made );
	shell_tools_game ( made );
	gui::end ( ui );

}

void workshop::shell_caption ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t bar = gui::row ( ui, "bar" );

	made.caption_nodes.clear ( );
	ui.nodes [ bar ].inset = made.own_frame ? 0.0f : made.look.space + made.look.space_small;
	gui::size ( ui, bar, 0.0f, SHELL_MENU_HEIGHT );
	gui::align ( ui, bar, gui::node_align::CENTER );

	if ( made.own_frame ) {

		gui::size ( ui, gui::column ( ui, "before logo" ), made.look.space + made.look.space_small, 0.0f );
		gui::end ( ui );

	}

	gui::icon ( ui, "logo", gui::glyph::LOGO, SHELL_LOGO, gui::tone::ACCENT );
	gui::size ( ui, gui::column ( ui, "after logo" ), made.look.space_small, 0.0f );
	gui::end ( ui );
	shell_menu_titles ( made );
	gui::space ( ui, "middle", 1.0f );

	if ( made.at && made.at->game ) {

		int32_t name = gui::label ( ui, made.at->game->name.get ( ), gui::tone::TEXT_DIM );

		gui::keep_start ( ui, name );
		gui::icon ( ui, "between", gui::glyph::RIGHT, PAINT_ARROW, gui::tone::TEXT_DIM );
		ui.nodes [ name ].inset = made.look.space_small;

	}

	int32_t title = gui::label ( ui, made.doc ? stock::path_name ( stock::path_normalize ( made.doc->name ) ).get ( ) : "", gui::tone::TEXT_DIM );

	ui.nodes [ title ].cut_middle = true;
	ui.nodes [ title ].inset = made.look.space_small;

	if ( made.own_frame ) {

		gui::size ( ui, gui::column ( ui, "before buttons" ), made.look.space, 0.0f );
		gui::end ( ui );
		shell_caption_button ( made, "Minimize", "window_minimize", gui::glyph::MINIMIZE, false );
		shell_caption_button ( made, made.window_zoomed ? "Restore" : "Maximize", "window_maximize", made.window_zoomed ? gui::glyph::RESTORE : gui::glyph::MAXIMIZE, false );
		shell_caption_button ( made, "Close", "window_close", gui::glyph::CLOSE_WINDOW, true );

	}

	gui::end ( ui );

}

void workshop::shell_tools_edit ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t left = gui::row ( ui, "left", SHELL_TOOL_GAP );

	gui::align ( ui, left, gui::node_align::CENTER );
	gui::grow ( ui, left, 1.0f );
	ui.nodes [ left ].want_width = 1.0f;

	if ( made.play.playing ) {

		const play::play_past& past = made.play.past;

		if ( made.play.remembering && past.last > past.first ) {

			int32_t place = ui.nodes.count ( );
			double picked = 0.0;

			if ( gui::slider ( ui, "timeline", static_cast < double > ( made.play.ticks ), static_cast < double > ( past.first ), static_cast < double > ( past.last ), picked ) ) {

				int64_t tick = stock::round_to_int64 ( picked );

				if ( tick != made.play.ticks )
					shell_act ( made, action_line ( "play_rewind" ).number ( "tick", tick ) );

			}

			gui::size ( ui, place, SHELL_TIMELINE_WIDTH, 0.0f );
			ui.nodes [ place ].draw = shell_marks_draw;
			ui.nodes [ place ].given = &made;

		}

	} else {

		if ( shell_tool ( made, "Create", "entity_create", gui::glyph::ADD, gui::tone::NONE ) ) {

			action_line line ( "entity_create" );

			if ( made.selected )
				line.entity ( "parent", made.selected );

			shell_act ( made, line );

		}

		if ( shell_icon_tool ( made, "Undo", "edit_undo", gui::glyph::UNDO, gui::tone::NONE ) )
			shell_act ( made, "edit_undo" );

		if ( shell_icon_tool ( made, "Redo", "edit_redo", gui::glyph::REDO, gui::tone::NONE ) )
			shell_act ( made, "edit_redo" );

	}

	gui::end ( ui );

}

void workshop::shell_tools_play ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t middle = gui::row ( ui, "play", SHELL_TOOL_GAP, SHELL_TOOL_GAP );

	gui::align ( ui, middle, gui::node_align::CENTER );
	ui.nodes [ middle ].fill = gui::tone::RAISED;
	ui.nodes [ middle ].radius = made.look.radius;

	if ( made.play.playing ) {

		if ( shell_icon_tool ( made, "Stop", "play_stop", gui::glyph::STOP, gui::tone::ACCENT ) )
			shell_play ( made, false );

		if ( shell_icon_tool ( made, made.play.paused ? "Resume" : "Pause", "play_pause", made.play.paused ? gui::glyph::PLAY : gui::glyph::PAUSE, gui::tone::NONE ) )
			shell_act ( made, made.play.paused ? "play_pause paused=false" : "play_pause" );

	} else {

		if ( made.at && made.at->game )
			shell_players ( made, *made.at->game );

		if ( shell_icon_tool ( made, "Play", "play_start", gui::glyph::PLAY, gui::tone::ACCENT ) )
			shell_play ( made, true );

		shell_icon_tool ( made, "Pause", "play_pause", gui::glyph::PAUSE, gui::tone::NONE, false );

	}

	if ( shell_icon_tool ( made, "Step", "play_step", gui::glyph::STEP, gui::tone::NONE, made.play.playing && made.play.paused ) )
		shell_act ( made, "play_step" );

	gui::end ( ui );

}

void workshop::shell_tools_game ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t right = gui::row ( ui, "right", SHELL_TOOL_GAP );

	gui::align ( ui, right, gui::node_align::CENTER );
	gui::grow ( ui, right, 1.0f );
	ui.nodes [ right ].want_width = 1.0f;
	gui::grow ( ui, gui::column ( ui, "space" ), 1.0f );
	gui::end ( ui );

	if ( made.at && made.at->game && made.at->build && shell_tool ( made, made.code.building ? "Building" : "Build", "game_build", gui::glyph::CODE, gui::tone::NONE ) )
		shell_act ( made, "game_build" );

	if ( !made.play.playing && made.at && made.at->game && shell_tool ( made, "Ship", "game_ship", gui::glyph::SHIP, gui::tone::NONE ) ) {

		shell_show ( made, dock_view::SHIP );
		shell_act ( made, "game_ship" );

	}

	if ( !made.hub )
		shell_workspaces ( made );

	gui::end ( ui );

}

void workshop::shell_players ( shell& made, const project& game ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > counts;
	int32_t picked = -1;
	int32_t at = ui.nodes.count ( );

	for ( int32_t i = 1; i <= PROJECT_PLAYERS_MOST; i++ )
		counts.push ( stock::text ( stock::writer ( ).number ( i ).add ( i == 1 ? " player" : " players" ).get ( ) ) );

	if ( gui::choice ( ui, "players", counts [ game.players - 1 ].get ( ), counts, picked ) && picked >= 0 && picked < PROJECT_PLAYERS_MOST )
		shell_act ( made, action_line ( "project_set" ).text ( "field", "players" ).text ( "value", stock::writer ( ).number ( picked + 1 ).get ( ) ) );

	gui::tip ( ui, at, "How many players Play starts; two or more join a server run beside them" );

}

bool workshop::shell_icon_tool ( shell& made, const char* words, const char* action, gui::glyph shape, gui::tone ink, bool ready ) {

	int32_t at = made.ui.nodes.count ( );
	bool clicked = shell_tool ( made, words, action, shape, ready ? ink : gui::tone::TEXT_DIM );
	gui::node& one = made.ui.nodes [ at ];

	gui::icon_only ( made.ui, at );
	one.padding = made.look.space_small;
	one.want_width = SHELL_TOOL_SIDE;
	one.want_height = SHELL_TOOL_SIDE;

	if ( ready )
		return clicked;

	one.ink = gui::tone::TEXT_DIM;
	one.hovered = false;
	one.pressed = false;

	return false;

}

bool workshop::shell_tool ( shell& made, const char* words, const char* action, gui::glyph shape, gui::tone ink ) {

	int32_t at = made.ui.nodes.count ( );
	bool clicked = shell_button ( made, words, action );

	gui::with_icon ( made.ui, at, shape, ink );
	gui::flat ( made.ui, at );

	return clicked;

}

bool workshop::shell_button ( shell& made, const char* words, const char* action ) {

	int32_t at = made.ui.nodes.count ( );
	bool clicked = gui::button ( made.ui, words );

	gui::tip ( made.ui, at, shell_tip ( made, action ).get ( ) );

	return clicked;

}

void workshop::shell_workspaces ( shell& made ) {

	gui::context& ui = made.ui;

	if ( made.workspace_names.empty ( ) || ui.frame - made.workspace_read_at >= SHELL_WORKSPACES_READ ) {

		stock::list < os::folder_entry > found;

		made.workspace_names.clear ( );
		made.workspace_read_at = ui.frame;

		for ( const dock_workspace& one : dock_workspaces )
			made.workspace_names.push ( stock::text ( one.name ) );

		if ( made.at && !made.at->workspaces.empty ( ) && os::folder_list ( made.at->workspaces, found ) == os::file_error::NONE ) {

			os::folder_sort ( found );

			for ( const os::folder_entry& one : found ) {

				stock::text name = stock::path_stem ( one.name );

				if ( !one.folder && one.name.ends ( ARRANGING_EXTENSION ) && !( one.name == ARRANGING_LAST ) && made.workspace_names.find ( name ) < 0 )
					made.workspace_names.push ( name );

			}

		}

	}

	int32_t at = ui.nodes.count ( );
	int32_t picked = -1;

	if ( gui::choice ( ui, "workspace", made.layout.name.empty ( ) ? "Workspace" : made.layout.name.get ( ), made.workspace_names, picked ) && picked < made.workspace_names.count ( ) )
		shell_act ( made, action_line ( "workspace_use" ).text ( "name", made.workspace_names [ picked ] ) );

	gui::tip ( ui, at, shell_tip ( made, "workspace_use" ).get ( ) );

}