#include "tests/cursor_tests/cursor_tests.h"
#include "play/looking/looking.h"
#include "program/running/running.h"
#include "world/binary/binary.h"
#include "world/cells/cells.h"
#include "world/resources/resources.h"
#include "world/snapshots/snapshots.h"

void tests::the_mouse_is_held_while_it_turns_the_view ( check& report ) {

	const char* text = "lathe actions 1\ncontext foot\naction look stick look context foot\naction jump button 0\nbind look motion scale 0.002\nbind jump key \"Space\"\n";
	world::world authored;
	stock::list < code::module_entry > none;
	play::play_state played;
	input::device_frame held;
	stock::text why;

	world::world_start ( authored );

	if ( !report.expect ( play::play_controls ( played, text, stock::length ( text ), why ), why.get ( ) ) )
		return;

	report.expect ( !play::looking_held ( played ), "a game that does not run leaves the mouse alone" );

	if ( !report.expect ( play::play_start ( played, authored, none ), "the game starts" ) )
		return;

	lathe::cursor* told = reinterpret_cast < lathe::cursor* > ( world::resource_add ( *played.in, played.in->types.cursor ) );

	play::play_tick ( played, &held );
	report.expect ( told->mode == lathe::CURSOR_AUTO && play::looking_held ( played ), "a game that says nothing holds the mouse while mouse motion turns an action" );
	played.host.output.control_context ( &played, "foot", false );
	report.expect ( !play::looking_held ( played ), "and lets go while that action's context is off" );
	told->mode = lathe::CURSOR_HELD;
	report.expect ( play::looking_held ( played ), "a game can hold it all the same" );
	played.host.output.control_context ( &played, "foot", true );
	told->mode = lathe::CURSOR_SHOWN;
	report.expect ( !play::looking_held ( played ), "and show the pointer for a menu though the view could turn" );
	told->mode = lathe::CURSOR_HELD;
	played.paused = true;
	report.expect ( !play::looking_held ( played ), "a game that is paused from outside gives the mouse back" );
	played.paused = false;
	told->mode = 77;
	report.expect ( play::looking_held ( played ), "a mode that is not there counts as the automatic one" );
	play::play_stop ( played );

}

void tests::the_cursor_is_the_players_and_not_the_worlds ( check& report ) {

	world::world game;
	world::world read;
	world::snapshot before;
	stock::list < uint8_t > plain;
	stock::list < uint8_t > written;
	stock::text why;
	lathe::cursor told;

	world::world_start ( game );
	world::world_start ( read );
	world::world_create ( game );
	world::binary_write ( game, plain );

	uint64_t hash = world::snapshot_hash ( game );

	world::snapshot_take ( game, before );
	told.mode = lathe::CURSOR_SHOWN;
	stock::bytes_copy ( world::resource_add ( game, game.types.cursor ), &told, sizeof ( lathe::cursor ) );
	world::binary_write ( game, written );
	report.expect ( world::snapshot_hash ( game ) == hash, "showing the pointer changes nothing the computers compare" );
	report.expect ( written.count ( ) == plain.count ( ) && stock::bytes_equal ( written.data ( ), plain.data ( ), plain.count ( ) ), "and nothing a save or a replay writes" );
	told.mode = lathe::CURSOR_AUTO;
	report.expect ( world::snapshot_restore ( game, before ) && world::cells_resource ( game, game.types.cursor, told ) && told.mode == lathe::CURSOR_SHOWN, "going back in time leaves the player's menu its pointer" );
	told.mode = lathe::CURSOR_HELD;
	stock::bytes_copy ( world::resource_add ( read, read.types.cursor ), &told, sizeof ( lathe::cursor ) );
	report.expect ( world::binary_read ( read, written.data ( ), written.count ( ), why ) && world::cells_resource ( read, read.types.cursor, told ) && told.mode == lathe::CURSOR_HELD, "and so does a world that comes from the server" );

}

void tests::the_keyboard_player_decides_for_everyone_on_one_computer ( check& report ) {

	const char* text = "lathe actions 1\nplayers 2\naction look stick look\naction jump button 0\nbind look motion scale 0.002\nbind jump key \"Space\"\nbind jump pad south\n";
	world::world authored;
	stock::list < code::module_entry > none;
	play::play_state played;
	input::device_frame held;
	stock::text why;

	world::world_start ( authored );

	if ( !report.expect ( play::play_controls ( played, text, stock::length ( text ), why ) && play::play_start ( played, authored, none ), why.get ( ) ) )
		return;

	play::play_tick ( played, &held );
	played.seats.devices [ 0 ] = 1;
	report.expect ( played.shared && !play::looking_held ( played ), "with only a pad in play the mouse stays free" );
	played.seats.devices [ 1 ] = SEATING_KEYBOARD;
	report.expect ( play::looking_held ( played ), "the player who joins with the keyboard holds it" );
	play::play_stop ( played );

}

void tests::a_shipped_game_takes_no_clicks_while_the_mouse_is_held ( check& report ) {

	const char* text = "lathe actions 1\naction look stick look\naction fire button 0\nbind look motion scale 0.002\nbind fire mouse left\n";
	world::world authored;
	stock::list < code::module_entry > none;
	ship::player_state state;
	stock::text why;

	world::world_start ( authored );

	if ( !report.expect ( play::play_controls ( state.play, text, stock::length ( text ), why ) && play::play_start ( state.play, authored, none ), why.get ( ) ) )
		return;

	state.online.alone = &state.play;

	program::running_turn turn ( state, false );
	os::event click = os::event_make ( nullptr, os::event_kind::MOUSE_DOWN );
	gui::pointer_state& pointer = state.play.stage.pointer;

	click.button = os::mouse_button::LEFT;
	click.x = 40;
	click.y = 30;
	program::running_event ( turn, click );
	report.expect ( !program::running_looks ( turn ) && pointer.down && pointer.inside, "a player who has not given the game the mouse clicks its buttons" );
	turn.grasped = true;
	report.expect ( program::running_looks ( turn ), "one who has turns the view" );
	pointer.wheel = 1.0f;
	play::looking_blind ( pointer );
	report.expect ( !pointer.down && !pointer.inside && pointer.wheel == 0.0f && pointer.x == 40.0f, "and the interface is neither hovered, pressed nor scrolled" );
	program::running_event ( turn, click );
	report.same ( turn.held.changes.count, 2, "while both clicks reach the game" );
	play::play_stop ( state.play );

}

void tests::cursor_tests ( suite& into ) {

	into.add ( "the_mouse_is_held_while_it_turns_the_view", the_mouse_is_held_while_it_turns_the_view );
	into.add ( "the_cursor_is_the_players_and_not_the_worlds", the_cursor_is_the_players_and_not_the_worlds );
	into.add ( "the_keyboard_player_decides_for_everyone_on_one_computer", the_keyboard_player_decides_for_everyone_on_one_computer );
	into.add ( "a_shipped_game_takes_no_clicks_while_the_mouse_is_held", a_shipped_game_takes_no_clicks_while_the_mouse_is_held );

}