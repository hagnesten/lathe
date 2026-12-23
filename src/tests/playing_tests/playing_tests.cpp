#include "tests/playing_tests/playing_tests.h"
#include "tests/modules_tests/modules_tests.h"
#include "tests/mcp_tests/mcp_tests.h"
#include "workshop/mcp/mcp.h"
#include "play/drawing/drawing.h"
#include "play/recording/recording.h"
#include "tests/build_tests/build_tests.h"
#include "image/png/png.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/codecs/base64/base64.h"
#include "stock/strings/paths/paths.h"
#include "workshop/browsing/browsing.h"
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
	stock::text pictured = mcp_ask ( server, "{\"jsonrpc\":\"2.0\",\"id\":5,\"method\":\"tools/call\",\"params\":{\"name\":\"lathe_play_picture\",\"arguments\":{\"width\":64,\"height\":36}}}" );
	stock::text before ( "\"type\":\"image\",\"data\":\"" );
	int32_t from = pictured.find ( before.get ( ) ) + before.size ( );
	int32_t to = pictured.find ( "\",\"mimeType\":\"image/png\"" );
	stock::list < uint8_t > bytes;
	image::picture seen;

	report.expect ( from > before.size ( ) && to > from && stock::base64_read ( pictured.get ( ) + from, to - from, bytes ) && image::png_read ( bytes.data ( ), bytes.count ( ), seen ) == image::status::OK && seen.width == 64 && seen.height == 36, "a picture comes back in the answer" );
	report.expect ( server.feed.count ( ) == 3 && server.feed [ 1 ].actor == "Claude Code" && server.feed [ 1 ].tool == "lathe_play_step", "and the feed shows who played" );

}

double tests::playing_x ( const play::play_state& state, uint64_t id ) {

	if ( !state.in )
		return -1.0;

	world::entity one = world::scenes_find ( *state.in, id );
	const uint8_t* cell = one.valid ( ) && world::world_has ( *state.in, one, state.in->types.position ) ? world::world_read ( *state.in, one, state.in->types.position ) : nullptr;
	double x = -1.0;

	if ( cell )
		stock::bytes_copy ( &x, cell, 8 );

	return x;

}

void tests::playing_rewinds_and_plays_on ( check& report ) {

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
	at.play = &play;
	at.modules = &modules;
	code::module_host_start ( authoring, bench.game, authoring_plan );
	code::module_register ( authoring, module_entry, why );
	modules.push ( module_entry );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_add ( bench.doc, one, "position" );
	workshop::journal_add ( bench.doc, one, "module_mover" );
	workshop::actions_command ( registry, at, "play_start paused=true" );

	workshop::action_result ninety = workshop::actions_command ( registry, at, "play_step ticks=90" );

	report.expect ( workshop::actions_command ( registry, at, "play_status" ).message.find ( "rewinds to ticks 0 to 90" ) >= 0 && play.past.marks.count ( ) == 4, "the play world keeps a mark every 30 ticks and every tick's input" );

	workshop::action_result back = workshop::actions_command ( registry, at, "play_rewind tick=45" );
	double x = playing_x ( play, one );

	report.expect ( back.fine && back.message == "back at tick 45" && play.ticks == 45 && play.paused && x > 2.999 && x < 3.001, back.message.get ( ) );

	workshop::action_result forward = workshop::actions_command ( registry, at, "play_rewind tick=90" );

	report.expect ( forward.fine && forward.message == "at tick 90" && forward.value == ninety.value, "it goes forward again to the same world, hash for hash" );
	report.expect ( workshop::actions_command ( registry, at, "play_rewind tick=91" ).message == "tick 91 is out of reach; the game can go from tick 0 to 90", "a tick not yet played is out of reach" );

	workshop::actions_command ( registry, at, "play_rewind tick=31" );

	workshop::action_result again = workshop::actions_command ( registry, at, "play_step ticks=59" );

	report.expect ( again.value == ninety.value && play.past.last == 90, "playing on from tick 31 makes the same world, since nothing else was held" );

	workshop::actions_command ( registry, at, "play_rewind tick=0" );
	report.expect ( playing_x ( play, one ) == 0.0 && world::world_count ( *play.in ) == 1, "tick 0 is the scene as it started" );

	workshop::actions_command ( registry, at, "play_step ticks=10" );
	report.expect ( play.past.last == 10 && workshop::actions_command ( registry, at, "play_rewind tick=50" ).message == "tick 50 is out of reach; the game can go from tick 0 to 10", "playing on from an earlier tick replaces what came after it" );
	workshop::actions_command ( registry, at, "play_stop" );
	code::module_host_stop ( authoring );

}

void tests::playing_sets_values_and_replays_them ( check& report ) {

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
	at.play = &play;
	at.modules = &modules;
	code::module_host_start ( authoring, bench.game, authoring_plan );
	code::module_register ( authoring, module_entry, why );
	modules.push ( module_entry );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_add ( bench.doc, one, "position" );
	workshop::journal_add ( bench.doc, one, "module_mover" );
	at.selection.push ( one );

	stock::text before = journal_text ( bench );
	stock::text place ( stock::writer ( ).add ( "play_set id=@" ).natural ( one ).add ( " field=position.value values=\"100 5 0\"" ).get ( ) );

	report.expect ( !workshop::actions_command ( registry, at, place.get ( ) ).fine, "with nothing playing there is nothing to set" );
	workshop::actions_command ( registry, at, "play_start paused=true" );
	workshop::actions_command ( registry, at, "play_record" );
	workshop::actions_command ( registry, at, "play_step ticks=40" );

	workshop::action_result set = workshop::actions_command ( registry, at, place.get ( ) );

	report.expect ( set.fine && set.message == "set position.value at tick 40" && playing_x ( play, one ) == 100.0 && !play.recording, set.message.get ( ) );
	report.expect ( workshop::actions_command ( registry, at, "play_set field=position.value part=1 values=8" ).fine && playing_x ( play, one ) == 100.0, "without an id the selection is set, and a part leaves the other numbers alone" );
	report.expect ( workshop::actions_command ( registry, at, "play_set field=position.value part=1 values=9" ).fine && play.past.changes.count ( ) == 1 && play.past.changes.back ( ).values.find ( "9" ) >= 0, "setting the same field again in one tick keeps only the last value" );

	workshop::action_result later = workshop::actions_command ( registry, at, "play_step ticks=50" );
	workshop::action_result back = workshop::actions_command ( registry, at, "play_rewind tick=20" );

	report.expect ( back.fine && playing_x ( play, one ) < 2.0, "before the change the value is as it was" );
	report.expect ( workshop::actions_command ( registry, at, "play_rewind tick=40" ).fine && playing_x ( play, one ) == 100.0, "at its tick the change is there again" );
	report.expect ( workshop::actions_command ( registry, at, "play_rewind tick=90" ).value == later.value, "and playing past it makes the same world, hash for hash" );
	workshop::actions_command ( registry, at, "play_rewind tick=65" );
	report.expect ( workshop::actions_command ( registry, at, "play_rewind tick=90" ).value == later.value, "a mark taken after the change does not make it twice" );

	workshop::actions_command ( registry, at, "play_rewind tick=20" );
	workshop::actions_command ( registry, at, "play_step ticks=70" );
	report.expect ( play.past.changes.empty ( ) && playing_x ( play, one ) < 10.0, "playing on from before a change drops it" );

	workshop::action_result unread = workshop::actions_command ( registry, at, "play_set field=position.value values=near" );
	double kept = playing_x ( play, one );

	report.expect ( !unread.fine && !unread.message.empty ( ) && !unread.message.starts ( "line " ) && kept > 1.0 && kept < 10.0 && play.past.changes.empty ( ), unread.message.get ( ) );
	report.expect ( workshop::actions_command ( registry, at, "play_set field=scale.value values=\"2 2 2\"" ).message == "that entity has no scale", "a component the entity lacks is not added" );
	report.expect ( workshop::actions_command ( registry, at, "play_set field=position.nothing values=1" ).message == "there is no field position.nothing", "a field that does not exist is named" );
	workshop::actions_command ( registry, at, "play_stop" );
	report.expect ( journal_text ( bench ) == before.get ( ), "the scene keeps its own values" );
	code::module_host_stop ( authoring );

}

void tests::playing_swaps_code_and_plays_on ( check& report ) {

	journal_bench bench;
	world::schedule authoring_plan;
	code::module_host authoring;
	play::play_state play;
	stock::list < code::module_entry > modules;
	stock::text why;

	journal_bench_start ( bench );
	code::module_host_start ( authoring, bench.game, authoring_plan );
	code::module_register ( authoring, module_entry, why );
	modules.push ( module_entry );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_add ( bench.doc, one, "position" );
	workshop::journal_add ( bench.doc, one, "module_mover" );

	if ( !report.expect ( play::play_start ( play, bench.game, modules ), play.problem.get ( ) ) ) {

		code::module_host_stop ( authoring );

		return;

	}

	for ( int32_t i = 0; i < 45; i++ )
		play::play_tick ( play, nullptr );

	double before = playing_x ( play, one );
	int32_t counted = world::world_count ( *play.in );
	bool swapped = play::play_swap ( play, modules, why );

	report.expect ( swapped && play.playing && play.ticks == 45 && playing_x ( play, one ) == before && world::world_count ( *play.in ) == counted, why.empty ( ) ? "new code takes over the play world with every entity and value kept" : why.get ( ) );
	report.expect ( world::schedule_find ( play.plan, DRAWING_SYSTEM ) >= 0, "and the engine's own systems stay" );
	report.expect ( play.past.first == 45 && play.past.last == 45 && play.past.marks.count ( ) == 1 && !play::play_rewind ( play, 30, why ), "rewind starts again from the swap, since older marks hold the old code's layouts" );

	for ( int32_t i = 0; i < 15; i++ )
		play::play_tick ( play, nullptr );

	double after = playing_x ( play, one );

	report.expect ( after > 3.999 && after < 4.001, "and the game plays on from where it was" );
	play::play_stop ( play );
	code::module_host_stop ( authoring );

}

void tests::playing_takes_pictures ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	play::play_state play;
	stock::list < code::module_entry > modules;
	stock::text root;

	if ( os::folder_temp_make ( "lathe-picture", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.play = &play;
	at.modules = &modules;

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "position.value", "0 0 0" );
	workshop::journal_set ( bench.doc, one, "scale.value", "2 2 1" );
	workshop::journal_set ( bench.doc, one, "shape_2d.color", "1 0 0 1" );

	stock::text path = stock::path_join ( root, "shot.png" );
	stock::writer line;

	line.add ( "play_picture out=\"" ).add ( path ).add ( "\" width=64 height=36" );
	report.expect ( workshop::actions_command ( registry, at, line.get ( ) ).message == "this needs the game to be playing; run play_start first", "a picture needs the game playing" );
	workshop::actions_command ( registry, at, "play_start paused=true" );

	workshop::project game;

	game.folder = root;
	game.file = stock::path_join ( root, "game.project" );
	game.style = stock::text ( "game.style" );
	game.strings = stock::text ( "strings" );
	game.language = stock::text ( "fr" );
	at.game = &game;
	build_write ( root, "game.style", "lathe style 1\nsize text 21\n" );
	build_write ( root, "strings/fr.strings", "lathe strings 1\nlanguage fr \"French\"\nstring go \"Allez\"\n" );

	workshop::action_result taken = workshop::actions_command ( registry, at, line.get ( ) );

	report.expect ( play.stage.look.text == 21.0f && stock::equal ( gui::stage_language ( play.stage, nullptr ), "fr" ), "the first picture already wears the project's style and speaks its language" );

	stock::list < uint8_t > bytes;
	image::picture back;
	bool read = taken.fine && os::file_load ( path, bytes ) == os::file_error::NONE && image::png_read ( bytes.data ( ), bytes.count ( ), back ) == image::status::OK;

	report.expect ( read && taken.message == "drew tick 0, 64x36" && taken.value == path && back.width == 64 && back.height == 36, taken.message.get ( ) );

	if ( read ) {

		const uint8_t* middle = back.pixels + ( 18 * 64 + 32 ) * 4;
		const uint8_t* corner = back.pixels;

		report.expect ( middle [ 0 ] > 240 && middle [ 1 ] < 16 && middle [ 2 ] < 16 && corner [ 0 ] < 16 && corner [ 1 ] < 16 && corner [ 2 ] < 16, "the engine's red box is in the middle of a black picture" );

	}

	taken = workshop::actions_command ( registry, at, "play_picture width=64 height=36" );
	report.expect ( taken.fine && taken.value == stock::path_join ( workshop::browsing_root ( game ), "pictures/1.png" ) && os::file_exists ( taken.value ), "without a name it becomes the next number in the game's pictures folder" );
	workshop::actions_command ( registry, at, "play_stop" );
	os::folder_remove_tree ( root );

}

void tests::playing_records_and_checks_replays ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	world::schedule authoring_plan;
	code::module_host authoring;
	play::play_state play;
	stock::list < code::module_entry > modules;
	stock::text why;
	stock::text root;

	if ( os::folder_temp_make ( "lathe-replays", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.play = &play;
	at.modules = &modules;
	code::module_host_start ( authoring, bench.game, authoring_plan );
	code::module_register ( authoring, module_entry, why );
	modules.push ( module_entry );

	uint64_t one = workshop::journal_create ( bench.doc );
	stock::text path = stock::path_join ( root, "run.replay" );
	stock::text save ( stock::writer ( ).add ( "play_record_save out=\"" ).add ( path ).letter ( '"' ).get ( ) );
	stock::text check ( stock::writer ( ).add ( "play_replay path=\"" ).add ( path ).letter ( '"' ).get ( ) );

	workshop::journal_add ( bench.doc, one, "position" );
	workshop::journal_add ( bench.doc, one, "module_mover" );
	workshop::actions_command ( registry, at, "play_start paused=true" );
	workshop::actions_command ( registry, at, "play_step ticks=10" );

	workshop::action_result started = workshop::actions_command ( registry, at, "play_record" );

	report.expect ( started.fine && started.message == "recording from tick 10" && play.recording, started.message.get ( ) );

	workshop::actions_command ( registry, at, "play_step ticks=40" );
	workshop::actions_command ( registry, at, "play_rewind tick=30" );
	report.expect ( play::recording_ticks ( play ) == 20 && play.recording, "rewinding cuts the recording back to that tick" );

	workshop::actions_command ( registry, at, "play_step ticks=30" );

	workshop::action_result saved = workshop::actions_command ( registry, at, save.get ( ) );

	report.expect ( saved.fine && saved.message.starts ( "saved 50 ticks to " ) && !play.recording && os::file_exists ( path ), saved.message.get ( ) );

	workshop::action_result fine = workshop::actions_command ( registry, at, check.get ( ) );

	report.expect ( fine.fine && fine.message == "all 50 ticks make the same world as recorded" && fine.value == "50" && play.ticks == 60, "the replay plays apart from the game, every tick the same world" );

	world::world_replay tape;

	play::recording_load ( path, tape, why );
	tape.hashes [ 20 ] ^= 0x5Au;
	play::recording_save ( tape, path, why );

	workshop::action_result bad = workshop::actions_command ( registry, at, check.get ( ) );

	report.expect ( !bad.fine && bad.message == "the game differs from the recording on its tick 21" && bad.value == "21", bad.message.get ( ) );

	build_write ( root, "junk.replay", "not a replay" );

	workshop::action_result junk = workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "play_replay path=\"" ).add ( stock::path_join ( root, "junk.replay" ) ).letter ( '"' ).get ( ) ).get ( ) );

	report.expect ( !junk.fine && junk.message.find ( "is not a replay" ) >= 0, "a file that is not a replay is refused" );
	report.expect ( workshop::actions_command ( registry, at, save.get ( ) ).message.starts ( "saved 50 ticks to " ) && workshop::actions_command ( registry, at, check.get ( ) ).fine, "a recording can be saved again" );

	workshop::actions_command ( registry, at, "play_stop" );
	report.expect ( !workshop::actions_command ( registry, at, "play_record" ).fine, "recording needs the game playing" );
	workshop::actions_command ( registry, at, "play_start paused=true" );
	report.expect ( workshop::actions_command ( registry, at, save.get ( ) ).message == "nothing has been recorded; run play_record first", "a new game has nothing recorded to save" );
	workshop::actions_command ( registry, at, "play_stop" );
	code::module_host_stop ( authoring );
	os::folder_remove_tree ( root );

}

void tests::playing_tests ( suite& into ) {

	into.add ( "playing_runs_through_actions", playing_runs_through_actions );
	into.add ( "playing_holds_actions_like_a_player", playing_holds_actions_like_a_player );
	into.add ( "playing_answers_over_mcp", playing_answers_over_mcp );
	into.add ( "playing_rewinds_and_plays_on", playing_rewinds_and_plays_on );
	into.add ( "playing_sets_values_and_replays_them", playing_sets_values_and_replays_them );
	into.add ( "playing_swaps_code_and_plays_on", playing_swaps_code_and_plays_on );
	into.add ( "playing_takes_pictures", playing_takes_pictures );
	into.add ( "playing_records_and_checks_replays", playing_records_and_checks_replays );

}