#include "tests/seating_tests/seating_tests.h"
#include "play/fuzzing/fuzzing.h"
#include "play/gripping/gripping.h"
#include "play/recording/recording.h"
#include "world/resources/resources.h"

bool tests::seating_bench::open ( check& report ) {

	stock::text why;

	world::world_start ( authored );

	if ( !report.expect ( play::play_controls ( play, SEATING_ACTIONS, stock::length ( SEATING_ACTIONS ), why ) && play::play_start ( play, authored, none ), why.get ( ) ) )
		return false;

	frame.connected [ 0 ] = true;
	frame.connected [ 2 ] = true;

	return true;

}

void tests::seating_bench::press ( int32_t pad, os::pad_button button, bool down ) {

	input::device_change one;

	one.kind = input::change_kind::PAD_BUTTON;
	one.pad = pad;
	one.code = static_cast < int32_t > ( button );
	one.down = down;
	one.time = frame.changes.window_start;
	input::stamps_add ( frame.changes, one );
	input::devices_apply ( frame, one, true );

}

void tests::seating_bench::key ( os::key which, bool down ) {

	input::device_change one;

	one.kind = input::change_kind::KEY;
	one.code = static_cast < int32_t > ( which );
	one.down = down;
	one.time = frame.changes.window_start;
	input::stamps_add ( frame.changes, one );
	input::devices_apply ( frame, one, true );

}

const lathe::local_inputs& tests::seating_bench::tick ( ) {

	int64_t length = play::timing_interval ( play.time );

	input::stamps_window ( frame.changes, frame.changes.window_start, length );
	play::play_tick ( play, &frame );
	input::stamps_window ( frame.changes, frame.changes.window_start + length, length );
	input::stamps_prune ( frame.changes, frame.changes.window_start );

	return *reinterpret_cast < const lathe::local_inputs* > ( world::resource_read ( *play.in, play.in->types.local_inputs ) );

}

void tests::players_join_with_the_device_they_press ( check& report ) {

	seating_bench bench;
	lathe::control waved;

	if ( !bench.open ( report ) )
		return;

	report.same ( static_cast < int32_t > ( bench.tick ( ).present ), 0, "nobody plays before a button is pressed" );
	bench.press ( 2, os::pad_button::SOUTH, true );

	const lathe::local_inputs& all = bench.tick ( );

	report.expect ( all.present == 1 && all.joined ( 0 ) && all.players [ 0 ].pressed == 1, "the third pad joins as the first player, and its press counts" );
	bench.key ( os::key::D, true );
	bench.press ( 0, os::pad_button::NORTH, true );
	os::pad_move ( bench.frame.pads [ 2 ], os::pad_axis::LEFT_X, -1.0f );
	bench.tick ( );
	report.same ( static_cast < int32_t > ( all.present ), 7, "the keyboard and the first pad join as the next two" );
	report.expect ( all.players [ 0 ].move.x == -1.0f && all.players [ 1 ].move.x + all.players [ 2 ].move.x == 1.0f, "each device moves its own player only" );

	int32_t typing = all.players [ 1 ].move.x == 1.0f ? 1 : 2;

	report.expect ( play::gripping_seat ( &bench.play, 0, false ) == 2 && play::gripping_seat ( &bench.play, 3 - typing, false ) == 0 && play::gripping_seat ( &bench.play, typing, false ) == -1, "the game can ask which pad is whose" );
	report.expect ( play::gripping_read ( &bench.play, "wave", 3 - typing, waved ) && waved.held && play::gripping_read ( &bench.play, "wave", 0, waved ) && !waved.held, "and read an action by name for each" );
	bench.press ( 1, os::pad_button::SOUTH, true );
	bench.tick ( );
	report.expect ( all.present == 7 && all.players [ 0 ].buttons == 1 && all.players [ 1 ].buttons == 0 && all.players [ 2 ].buttons == 0, "a fourth device has no place in a game for three" );

}

void tests::a_player_who_leaves_makes_room ( check& report ) {

	seating_bench bench;
	stock::text why;

	if ( !bench.open ( report ) )
		return;

	bench.press ( 0, os::pad_button::SOUTH, true );
	bench.key ( os::key::SPACE, true );

	const lathe::local_inputs& all = bench.tick ( );

	play::gripping_seat ( &bench.play, 0, true );
	bench.tick ( );
	report.expect ( all.present == 2 && all.players [ 0 ].buttons == 0, "a player who left stays out while their button is still down" );
	bench.press ( 2, os::pad_button::SOUTH, true );
	bench.tick ( );
	report.expect ( all.present == 3 && play::gripping_seat ( &bench.play, 0, false ) == 2, "the next to press takes the free place" );
	report.expect ( play::play_hold_action ( bench.play, "jump", 2, 1.0f, 0.0f, why, 2 ), why.get ( ) );
	bench.tick ( );
	report.expect ( all.present == 7 && all.players [ 2 ].pressed == 1, "an action held from outside joins its player" );
	report.expect ( !play::play_hold_action ( bench.play, "jump", 2, 1.0f, 0.0f, why, 3 ) && why == "the action file lets 3 players play on this computer", why.get ( ) );

}

void tests::shared_games_rewind_and_replay ( check& report ) {

	seating_bench bench;
	play::fuzz_wish wish;
	play::fuzz_found found;
	world::world_replay read;
	stock::list < uint8_t > bytes;
	stock::text why;

	if ( !bench.open ( report ) )
		return;

	bench.tick ( );
	report.expect ( play::recording_start ( bench.play, why ), why.get ( ) );
	bench.press ( 0, os::pad_button::SOUTH, true );
	bench.tick ( );
	bench.press ( 0, os::pad_button::SOUTH, false );
	bench.press ( 2, os::pad_button::SOUTH, true );

	for ( int32_t t = 0; t < 8; t++ )
		bench.tick ( );

	report.expect ( play::play_rewind ( bench.play, 2, why ), why.get ( ) );

	const lathe::local_inputs& all = *reinterpret_cast < const lathe::local_inputs* > ( world::resource_read ( *bench.play.in, bench.play.in->types.local_inputs ) );

	report.expect ( all.present == 1 && all.players [ 0 ].buttons == 1, "going back shows what every player held then" );
	bench.tick ( );
	report.expect ( all.present == 1 && all.players [ 0 ].buttons == 0, "and playing on goes from there, before the second player joined" );
	bench.press ( 2, os::pad_button::SOUTH, false );
	bench.press ( 2, os::pad_button::SOUTH, true );
	bench.tick ( );
	report.expect ( all.present == 3 && all.players [ 1 ].buttons == 1, "who joins again with a press" );
	play::recording_end ( bench.play );
	world::replay_save ( bench.play.tape, bytes );
	report.expect ( world::replay_load ( bytes.data ( ), bytes.count ( ), read ), "the recording of a shared game reads back" );

	world::replay_check checked = play::recording_check ( read, &bench.authored, bench.play.time, bench.none );

	report.expect ( checked.fine && checked.ticks == world::replay_ticks ( read ), checked.problem.get ( ) );
	wish.from = &read;
	wish.authored = &bench.authored;
	wish.modules = &bench.none;
	wish.runs = 20;
	wish.buttons = play::fuzzing_buttons ( read );
	play::fuzzing_search ( wish, found );
	report.expect ( wish.buttons == 1 && found.fine, found.problem.empty ( ) ? "and holds under fuzzing" : found.problem.get ( ) );

}

void tests::seating_tests ( suite& into ) {

	into.add ( "players_join_with_the_device_they_press", players_join_with_the_device_they_press );
	into.add ( "a_player_who_leaves_makes_room", a_player_who_leaves_makes_room );
	into.add ( "shared_games_rewind_and_replay", shared_games_rewind_and_replay );

}