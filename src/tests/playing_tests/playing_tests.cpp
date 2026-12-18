#include "tests/playing_tests/playing_tests.h"
#include "tests/modules_tests/modules_tests.h"
#include "tests/mcp_tests/mcp_tests.h"
#include "workshop/mcp/mcp.h"
#include "world/resources/resources.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

float tests::playing_move_x ( const play::play_state& state ) {

	if ( !state.in )
		return -1.0f;

	const uint8_t* cell = world::resource_read ( *state.in, world::types_find ( state.in->types, "input" ) );
	lathe::input seen;

	if ( !cell )
		return -1.0f;

	stock::bytes_copy ( &seen, cell, sizeof ( lathe::input ) );

	return seen.move.x;

}

void tests::playing_runs_through_actions ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	world::schedule authoring_plan;
	code::module_host authoring;
	play::play_state play;
	stock::list < code::module_entry > modules;
	stock::text why;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	code::module_host_start ( authoring, bench.game, authoring_plan );
	code::module_register ( authoring, module_entry, why );
	modules.push ( module_entry );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_add ( bench.doc, one, "position" );
	workshop::journal_add ( bench.doc, one, "module_mover" );

	stock::text before = journal_text ( bench );
	int32_t steps = bench.doc.steps.count ( );

	report.expect ( workshop::actions_command ( registry, at, "play_start" ).message == "this needs a place to play; the editor and lathe --mcp have one", "without a place to play, play_start says so" );

	at.play = &play;
	at.modules = &modules;
	report.expect ( workshop::actions_command ( registry, at, "play_step" ).message == "this needs the game to be playing; run play_start first", "stepping before play is refused" );

	workshop::action_result started = workshop::actions_command ( registry, at, "play_start paused=true" );

	report.expect ( started.fine && play.playing && play.paused && at.playing, started.message.get ( ) );
	report.expect ( !workshop::actions_command ( registry, at, "entity_create" ).fine, "editing is refused while the game plays" );

	workshop::action_result stepped = workshop::actions_command ( registry, at, "play_step ticks=3" );

	report.expect ( stepped.fine && stepped.message == "tick 3" && stepped.value.size ( ) == 16 && play.ticks == 3, "play_step runs ticks and returns the world's hash" );

	stock::writer asked;

	asked.add ( "play_read id=@" ).natural ( one );

	workshop::action_result read = workshop::actions_command ( registry, at, asked.get ( ) );
	stock::writer head;

	head.letter ( '@' ).natural ( one ).add ( " entity" );
	report.expect ( read.fine && read.value.starts ( head.get ( ) ) && read.value.find ( "position.value 0.2" ) >= 0, read.fine ? read.value.get ( ) : read.message.get ( ) );
	report.expect ( !workshop::actions_command ( registry, at, "play_read id=@12345" ).fine, "reading an entity the play world lacks is refused" );

	workshop::action_result status = workshop::actions_command ( registry, at, "play_status" );

	report.expect ( status.fine && status.message.starts ( "paused at tick 3, " ) && status.value == stepped.value, status.message.get ( ) );
	report.expect ( workshop::actions_command ( registry, at, "play_pause paused=false" ).fine && !play.paused, "play_pause lets it go on" );
	report.expect ( workshop::actions_command ( registry, at, "play_stop" ).fine && !play.playing && !at.playing && workshop::actions_command ( registry, at, "play_status" ).message == "stopped", "play_stop throws the play world away" );
	report.expect ( journal_text ( bench ) == before.get ( ) && bench.doc.steps.count ( ) == steps, "and none of it touched the scene or its steps" );
	code::module_host_stop ( authoring );

}

void tests::playing_holds_actions_like_a_player ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	play::play_state play;
	stock::list < code::module_entry > modules;
	stock::text why;
	const char* controls = "lathe actions 1\naction move stick move\naction dash button 0\nbind move keys \"A\" \"D\" \"W\" \"S\"\nbind dash key \"Space\"\n";

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.play = &play;
	at.modules = &modules;
	workshop::journal_create ( bench.doc );
	workshop::actions_command ( registry, at, "play_start paused=true" );
	report.expect ( workshop::actions_command ( registry, at, "play_hold action=move" ).message == "the game has no action file, so it has no actions to hold", "a game without an action file has nothing to hold" );
	workshop::actions_command ( registry, at, "play_stop" );

	if ( !report.expect ( play::play_controls ( play, controls, stock::length ( controls ), why ), why.get ( ) ) )
		return;

	workshop::actions_command ( registry, at, "play_start paused=true" );
	report.expect ( workshop::actions_command ( registry, at, "play_hold action=jump" ).message == "the action file has no action named jump", "an action the file lacks is named" );

	workshop::action_result held = workshop::actions_command ( registry, at, "play_hold action=move ticks=2 x=1 y=0" );

	report.expect ( held.fine && held.message == "holding move for 2 ticks", held.message.get ( ) );
	workshop::actions_command ( registry, at, "play_step" );

	bool first = playing_move_x ( play ) == 1.0f;

	workshop::actions_command ( registry, at, "play_step" );

	bool second = playing_move_x ( play ) == 1.0f;

	workshop::actions_command ( registry, at, "play_step" );
	report.expect ( first && second && playing_move_x ( play ) == 0.0f, "a held stick reaches the game for exactly the ticks asked, then lets go" );

	workshop::actions_command ( registry, at, "play_hold action=dash" );
	workshop::actions_command ( registry, at, "play_step" );

	const uint8_t* cell = world::resource_read ( *play.in, world::types_find ( play.in->types, "input" ) );
	lathe::input seen;

	stock::bytes_copy ( &seen, cell, sizeof ( lathe::input ) );
	report.expect ( seen.buttons == 1u && seen.pressed == 1u, "a held button is down, and pressed on its first tick" );

	workshop::actions_command ( registry, at, "play_step" );
	stock::bytes_copy ( &seen, world::resource_read ( *play.in, world::types_find ( play.in->types, "input" ) ), sizeof ( lathe::input ) );
	report.expect ( seen.buttons == 0u && seen.pressed == 0u, "and up again when its tick is over" );

}

void tests::playing_answers_over_mcp ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::mcp_server server;
	play::play_state play;
	stock::list < code::module_entry > modules;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.play = &play;
	at.modules = &modules;
	workshop::mcp_start ( server, registry, at );
	mcp_ask ( server, "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{\"clientInfo\":{\"name\":\"claude-code\"}}}" );

	stock::text listed = mcp_ask ( server, "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/list\"}" );

	report.expect ( listed.find ( "\"lathe_play_start\"" ) >= 0 && listed.find ( "\"lathe_play_step\"" ) >= 0 && listed.find ( "\"lathe_play_hold\"" ) >= 0 && listed.find ( "\"lathe_play_read\"" ) >= 0, "the play actions are MCP tools" );

	stock::text started = mcp_ask ( server, "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"tools/call\",\"params\":{\"name\":\"lathe_play_start\",\"arguments\":{\"paused\":true}}}" );
	stock::text stepped = mcp_ask ( server, "{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"tools/call\",\"params\":{\"name\":\"lathe_play_step\",\"arguments\":{\"ticks\":30}}}" );

	report.expect ( started.find ( "\"isError\":false" ) >= 0 && stepped.find ( "tick 30" ) >= 0 && play.ticks == 30, "an agent starts the game and steps it" );
	report.expect ( server.feed.count ( ) == 2 && server.feed.back ( ).actor == "Claude Code" && server.feed.back ( ).tool == "lathe_play_step", "and the feed shows who played" );

}

void tests::playing_tests ( suite& into ) {

	into.add ( "playing_runs_through_actions", playing_runs_through_actions );
	into.add ( "playing_holds_actions_like_a_player", playing_holds_actions_like_a_player );
	into.add ( "playing_answers_over_mcp", playing_answers_over_mcp );

}