#include "workshop/acting/acting.h"
#include "workshop/networking/networking.h"
#include "workshop/playing/playing.h"
#include "workshop/project/project.h"

void workshop::acting_register ( action_registry& registry ) {

	const uint32_t needs = ACTION_NEEDS_PLAYING;
	const argument_row name = { .name = "name", .tip = "Its path such as options/Resume, the end of it, or the words it shows", .required = true };
	const argument_row kind = { .name = "kind", .kind = argument_kind::CHOICE, .tip = "Only widgets of this kind", .choices = ACTING_KINDS };
	const action_row rows [ ] = {
		{
			.name = "interface_find",
			.title = "Find in the interface",
			.shape = gui::glyph::SEARCH,
			.description = "Draws a frame of the playing game's interface and returns the widgets a name or a kind matches, each with its path, words, value and state.",
			.keywords = "interface menu widget button find look state",
			.needs = needs,
			.journaled = false,
			.run = acting_find,
			.arguments = { { .name = "name", .tip = "A path such as options/Resume, the end of one, or words; every widget when left out" }, kind }
		},
		{
			.name = "interface_press",
			.title = "Press in the interface",
			.shape = gui::glyph::TARGET,
			.description = "Clicks a widget of the playing game's interface as a player would: scrolls to it, presses and lets go, with a tick of the game after each frame. Says why when it is covered, turned off or not there.",
			.keywords = "interface menu widget button click press",
			.needs = needs,
			.journaled = false,
			.run = acting_click,
			.arguments = { name, kind }
		},
		{
			.name = "interface_slide",
			.title = "Move a slider",
			.shape = gui::glyph::SIZE,
			.description = "Moves a slider of the playing game's interface.",
			.keywords = "interface menu widget slider value",
			.needs = needs,
			.journaled = false,
			.run = acting_slide,
			.arguments = { name, { .name = "share", .kind = argument_kind::NUMBER, .tip = "Where to, from 0 at its start to 1 at its end", .required = true, .least = 0.0, .most = 1.0 } }
		},
		{
			.name = "interface_write",
			.title = "Write in a field",
			.shape = gui::glyph::RENAME,
			.description = "Replaces what a text field of the playing game's interface holds and presses Enter.",
			.keywords = "interface menu widget field text type",
			.needs = needs,
			.journaled = false,
			.run = acting_write,
			.arguments = { name, { .name = "words", .tip = "What to write; empties the field when left out" } }
		},
		{
			.name = "interface_drag",
			.title = "Drag in the interface",
			.shape = gui::glyph::MOVE,
			.description = "Holds a widget of the playing game's interface, moves it onto another one or by a distance, and lets go.",
			.keywords = "interface menu widget drag drop inventory",
			.needs = needs,
			.journaled = false,
			.run = acting_drag,
			.arguments = {
				name,
				{ .name = "onto", .tip = "The widget to let go over" },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Pixels to the right, without onto", .fallback = "0" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Pixels down, without onto", .fallback = "0" }
			}
		},
		{
			.name = "interface_steer",
			.title = "Steer the interface",
			.shape = gui::glyph::REPLAY,
			.description = "Works the playing game's interface as a pad does: moves to the next widget, confirms, or goes back.",
			.keywords = "interface menu pad controller focus navigate confirm back",
			.needs = needs,
			.journaled = false,
			.run = acting_steer,
			.arguments = { { .name = "way", .kind = argument_kind::CHOICE, .tip = "Where to, or what to press", .required = true, .choices = "up down left right confirm back" } }
		}
	};

	actions_rows ( registry, rows );

}

play::play_state& workshop::acting_shown ( const action_context& at ) {

	return at.network && at.network->running ? *at.network->guests [ at.network->steered ]->play : *at.play;

}

bool workshop::acting_tick ( void* given ) {

	action_context& at = *static_cast < action_context* > ( given );

	return at.network && at.network->running ? networking_tick ( *at.network, nullptr ) : play::play_tick ( *at.play, nullptr );

}

void workshop::acting_view ( void* given, bool on ) {

	network_play& network = *static_cast < action_context* > ( given )->network;
	net::client_side& session = network.guests [ network.steered ]->session;

	if ( on )
		net::client_side_view_begin ( session, 1.0 );
	else
		net::client_side_view_end ( session );

}

void workshop::acting_ready ( action_context& at, play::acting_hand& hand ) {

	hand.play = &acting_shown ( at );
	hand.tick = acting_tick;
	hand.view = at.network && at.network->running ? acting_view : nullptr;
	hand.given = &at;

	if ( at.game ) {

		hand.width = static_cast < float > ( at.game->width );
		hand.height = static_cast < float > ( at.game->height );

	}

	playing_dress ( hand.play->stage, at.game );

}

bool workshop::acting_done ( const action_context& at, const play::acting_hand& hand, bool fine, const char* did, const stock::text& name, action_result& out ) {

	const play::play_state& state = acting_shown ( at );
	stock::writer said;

	if ( fine )
		said.add ( did ).add ( name ).add ( ", tick " ).number ( state.ticks );
	else
		said.add ( !hand.problem.empty ( ) ? hand.problem : state.problem );

	out.message = said.take ( );

	return fine;

}

void workshop::acting_write_widget ( const play::acting_widget& one, stock::writer& out ) {

	const char* kind = gui::stage_kind_class ( one.kind );

	out.add ( kind ? kind : "controls" ).add ( " \"" ).add ( one.path ).letter ( '"' );

	if ( !one.words.empty ( ) && !one.path.ends ( one.words.get ( ) ) )
		out.add ( " says \"" ).add ( one.words ).letter ( '"' );

	if ( !one.value.empty ( ) )
		out.add ( " holds \"" ).add ( one.value ).letter ( '"' );

	out.add ( one.enabled ? "" : " disabled" ).add ( one.focused ? " focused" : "" ).add ( one.usable && one.enabled && !one.live ? " under another screen" : "" );

}

bool workshop::acting_find ( action_context& at, const action_values& given, action_result& out ) {

	play::acting_hand hand;
	stock::list < play::acting_widget > found;
	lathe::ui_kind kind = lathe::ui_kind::END;
	stock::writer said;

	acting_ready ( at, hand );
	play::acting_kind ( stock::text ( given.get ( "kind" ) ), kind );

	if ( !play::acting_open ( hand ) )
		return acting_done ( at, hand, false, "", stock::text ( ), out );

	play::acting_find ( hand.play->stage, stock::text ( given.get ( "name" ) ), kind, found );

	for ( const play::acting_widget& one : found ) {

		said.add ( said.empty ( ) ? "" : "\n" );
		acting_write_widget ( one, said );

	}

	out.value = said.take ( );
	out.message = stock::writer ( ).number ( found.count ( ) ).add ( found.count ( ) == 1 ? " widget" : " widgets" ).take ( );

	return true;

}

bool workshop::acting_click ( action_context& at, const action_values& given, action_result& out ) {

	play::acting_hand hand;
	stock::text name ( given.get ( "name" ) );
	lathe::ui_kind kind = lathe::ui_kind::END;

	acting_ready ( at, hand );
	play::acting_kind ( stock::text ( given.get ( "kind" ) ), kind );

	return acting_done ( at, hand, play::acting_click ( hand, name, kind ), "pressed ", name, out );

}

bool workshop::acting_slide ( action_context& at, const action_values& given, action_result& out ) {

	play::acting_hand hand;
	stock::text name ( given.get ( "name" ) );

	acting_ready ( at, hand );

	return acting_done ( at, hand, play::acting_slide ( hand, name, playing_real ( given.get ( "share" ) ) ), "moved ", name, out );

}

bool workshop::acting_write ( action_context& at, const action_values& given, action_result& out ) {

	play::acting_hand hand;
	stock::text name ( given.get ( "name" ) );

	acting_ready ( at, hand );

	return acting_done ( at, hand, play::acting_write ( hand, name, stock::text ( given.get ( "words" ) ) ), "wrote in ", name, out );

}

bool workshop::acting_drag ( action_context& at, const action_values& given, action_result& out ) {

	play::acting_hand hand;
	stock::text name ( given.get ( "name" ) );

	acting_ready ( at, hand );

	return acting_done ( at, hand, play::acting_drag ( hand, name, stock::text ( given.get ( "onto" ) ), playing_real ( given.get ( "x" ) ), playing_real ( given.get ( "y" ) ) ), "dragged ", name, out );

}

bool workshop::acting_steer ( action_context& at, const action_values& given, action_result& out ) {

	play::acting_hand hand;
	stock::text way ( given.get ( "way" ) );
	gui::stage_steer steer;

	steer.dx = way == "left" ? -1 : way == "right" ? 1 : 0;
	steer.dy = way == "up" ? -1 : way == "down" ? 1 : 0;
	steer.confirm = way == "confirm";
	steer.back = way == "back";
	acting_ready ( at, hand );

	return acting_done ( at, hand, play::acting_steer ( hand, steer ), "steered ", way, out );

}