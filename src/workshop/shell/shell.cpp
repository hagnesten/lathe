#include "workshop/shell/shell.h"
#include "workshop/views/hierarchy/hierarchy.h"
#include "workshop/views/inspector/inspector.h"
#include "workshop/views/game/game.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/console/console.h"
#include "workshop/views/code/code.h"
#include "workshop/views/start/start.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/slider/slider.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "stock/strings/paths/paths.h"

void workshop::shell_start ( shell& made, document* doc, const action_registry& registry, action_context& at, const fonts::face* font, bool dark ) {

	made.doc = doc;
	made.registry = &registry;
	made.at = &at;
	made.font = font;
	made.dark = dark;
	made.look = dark ? gui::style_dark ( ) : gui::style_light ( );
	made.status = stock::text ( doc ? "Ready" : "No scene is open" );
	at.play = &made.play;
	at.modules = &made.modules;

}

void workshop::shell_frame ( shell& made, float width, float height, const gui::pointer_state& pointer ) {

	gui::context& ui = made.ui;

	if ( made.play.playing != made.was_playing ) {

		made.middle = made.play.playing ? SHELL_GAME : SHELL_SCENE;
		made.was_playing = made.play.playing;

	}

	gui::nodes_begin ( ui, made.look, made.font, width, height, pointer );

	if ( made.hub ) {

		int32_t bar = gui::row ( ui, "bar", made.look.space, made.look.space );

		ui.nodes [ bar ].fill = gui::tone::PANEL;
		gui::size ( ui, bar, 0.0f, SHELL_BAR_HEIGHT );
		gui::align ( ui, bar, gui::node_align::CENTER );
		gui::label ( ui, "Lathe" );
		gui::label ( ui, "Start", gui::tone::TEXT_DIM );
		gui::end ( ui );
		views_start ( made );
		shell_status ( made );
		gui::nodes_end ( ui );
		ui.keys = gui::keyboard_state ( );

		return;

	}

	shell_bar ( made );

	int32_t middle = gui::row ( ui, "middle", made.look.space, made.look.space );

	gui::grow ( ui, middle, 1.0f );
	views_hierarchy ( made );
	shell_views ( made );
	views_inspector ( made );
	gui::end ( ui );
	shell_status ( made );
	gui::nodes_end ( ui );
	ui.keys = gui::keyboard_state ( );

}

void workshop::shell_views ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t holder = gui::column ( ui, "views", made.look.space_small );

	gui::grow ( ui, holder, 1.0f );
	gui::row ( ui, "tabs", made.look.space_small );

	const char* tabs [ 4 ] = { "Scene", "Game", "Code", "Console" };

	for ( int32_t tab = 0; tab < 4; tab++ ) {

		stock::writer name;

		name.add ( tabs [ tab ] );

		if ( tab == SHELL_CODE && made.problems.errors > 0 )
			name.add ( " (" ).number ( made.problems.errors ).letter ( ')' );

		if ( gui::selectable ( ui, name.get ( ), made.middle == tab ) )
			made.middle = tab;

	}

	gui::end ( ui );

	if ( made.middle == SHELL_CONSOLE )
		views_console ( made );
	else if ( made.middle == SHELL_CODE )
		views_code ( made );
	else if ( made.middle == SHELL_GAME )
		views_game ( made );
	else
		views_scene ( made );

	gui::end ( ui );

}

void workshop::shell_bar ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t bar = gui::row ( ui, "bar", made.look.space, made.look.space );

	ui.nodes [ bar ].fill = gui::tone::PANEL;
	gui::size ( ui, bar, 0.0f, SHELL_BAR_HEIGHT );
	gui::align ( ui, bar, gui::node_align::CENTER );
	gui::label ( ui, made.at && made.at->game ? made.at->game->name.get ( ) : "Lathe" );

	int32_t title = gui::label ( ui, made.doc ? stock::path_name ( made.doc->name ).get ( ) : "", gui::tone::TEXT_DIM );

	gui::grow ( ui, title, 1.0f );

	if ( made.play.playing ) {

		const play::play_past& past = made.play.past;

		if ( made.play.remembering && past.last > past.first ) {

			int32_t place = ui.nodes.count ( );
			double picked = 0.0;

			if ( gui::slider ( ui, "timeline", static_cast < double > ( made.play.ticks ), static_cast < double > ( past.first ), static_cast < double > ( past.last ), picked ) ) {

				int64_t tick = stock::round_to_int64 ( picked );

				if ( tick != made.play.ticks )
					shell_act ( made, stock::text ( stock::writer ( ).add ( "play_rewind tick=" ).number ( tick ).get ( ) ).get ( ) );

			}

			gui::size ( ui, place, SHELL_TIMELINE_WIDTH, 0.0f );

		}

		if ( gui::button ( ui, made.play.paused ? "Resume" : "Pause" ) )
			shell_act ( made, made.play.paused ? "play_pause paused=false" : "play_pause" );

		if ( made.play.paused && gui::button ( ui, "Step" ) )
			shell_act ( made, "play_step" );

		if ( gui::button ( ui, "Stop" ) )
			shell_play ( made, false );

		gui::end ( ui );

		return;

	}

	if ( gui::button ( ui, "Play" ) )
		shell_play ( made, true );

	if ( made.at && made.at->game && gui::button ( ui, "Ship" ) )
		shell_act ( made, "game_ship" );

	if ( gui::button ( ui, "Create" ) ) {

		stock::writer line;

		line.add ( "entity_create" );

		if ( made.selected )
			line.add ( " parent=@" ).natural ( made.selected );

		shell_act ( made, line.get ( ) );

	}

	if ( gui::button ( ui, "Undo" ) )
		shell_act ( made, "edit_undo" );

	if ( gui::button ( ui, "Redo" ) )
		shell_act ( made, "edit_redo" );

	gui::end ( ui );

}

void workshop::shell_status ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t bar = gui::row ( ui, "status", made.look.space, 0.0f );
	stock::writer steps;

	ui.nodes [ bar ].fill = gui::tone::PANEL;
	ui.nodes [ bar ].padding = made.look.space_small;
	ui.nodes [ bar ].inset = made.look.space_small;
	gui::size ( ui, bar, 0.0f, SHELL_STATUS_HEIGHT );
	gui::align ( ui, bar, gui::node_align::CENTER );
	stock::text said = made.status;

	if ( !said.empty ( ) && said [ 0 ] >= 'a' && said [ 0 ] <= 'z' )
		said = stock::text ( stock::writer ( ).letter ( static_cast < char > ( said [ 0 ] - 32 ) ).add ( said.get ( ) + 1 ).get ( ) );

	int32_t message = gui::label ( ui, said.get ( ), gui::tone::TEXT_DIM );

	gui::grow ( ui, message, 1.0f );

	if ( made.play.playing ) {

		steps.add ( made.play.paused ? "Paused at tick " : "Playing, tick " ).number ( made.play.ticks );

	} else if ( made.doc ) {

		steps.number ( made.doc->at ).add ( made.doc->at == 1 ? " step" : " steps" );

		if ( journal_dirty ( *made.doc ) )
			steps.add ( ", not saved" );

	}

	gui::label ( ui, steps.get ( ), gui::tone::TEXT_DIM );
	gui::end ( ui );

}

void workshop::shell_act ( shell& made, const char* line ) {

	action_result done = actions_command ( *made.registry, *made.at, line );
	stock::writer said;

	said.add ( line ).add ( done.fine ? ": " : ": refused, " ).add ( done.message );
	shell_say ( made, done.message.get ( ) );
	made.log.back ( ) = stock::text ( said.get ( ), said.size ( ) );

	uint64_t picked = done.fine && done.value.starts ( "@" ) ? actions_id ( done.value.get ( ) ) : 0;

	if ( picked )
		made.selected = picked;

	if ( made.selected && made.doc && !journal_entity ( *made.doc, made.selected ).valid ( ) )
		made.selected = 0;

}

void workshop::shell_say ( shell& made, const char* words ) {

	made.status = stock::text ( words ? words : "" );

	if ( made.log.count ( ) >= SHELL_LOG_MOST ) {

		stock::list < stock::text > kept;

		for ( int32_t i = SHELL_LOG_MOST / 2; i < made.log.count ( ); i++ )
			kept.push ( stock::move ( made.log [ i ] ) );

		made.log_seen -= made.log.count ( ) - kept.count ( );
		made.log_seen = made.log_seen < 0 ? 0 : made.log_seen;
		made.log = stock::move ( kept );

	}

	made.log.push ( made.status );

}

bool workshop::shell_shortcut ( shell& made, const char* chord ) {

	if ( !made.registry || !chord || !chord [ 0 ] )
		return false;

	for ( const action_definition& one : made.registry->actions ) {

		if ( one.shortcut.empty ( ) || !( one.shortcut == chord ) )
			continue;

		stock::writer line;

		line.add ( one.name );

		for ( const action_argument& argument : one.arguments )
			if ( argument.required && argument.kind == argument_kind::ENTITY && argument.name == "id" && made.selected )
				line.add ( " id=@" ).natural ( made.selected );

		shell_act ( made, line.get ( ) );

		return true;

	}

	return false;

}

const world::world* workshop::shell_world ( const shell& made ) {

	if ( made.play.playing && made.play.in )
		return made.play.in;

	return made.doc ? made.doc->in : nullptr;

}

void workshop::shell_play ( shell& made, bool on ) {

	if ( !on ) {

		shell_capture ( made, false );
		shell_act ( made, "play_stop" );

		return;

	}

	shell_act ( made, "play_start" );

}

void workshop::shell_play_ticks ( shell& made, int32_t ticks ) {

	for ( int32_t i = 0; i < ticks && made.play.playing; i++ ) {

		if ( !play::play_tick ( made.play, made.captured ? &made.held : nullptr ) ) {

			made.status = made.play.problem;
			made.play.paused = true;

			return;

		}

	}

}

void workshop::shell_capture ( shell& made, bool on ) {

	bool wanted = on && made.play.playing && made.play.controlled;

	if ( wanted == made.captured )
		return;

	made.captured = wanted;
	made.held = input::device_frame ( );

	if ( wanted )
		made.status = stock::text ( "Keys go to the game; Esc gives them back" );
	else if ( made.play.playing )
		made.status = stock::text ( "Keys are the editor's again" );

}