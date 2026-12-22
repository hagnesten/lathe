#include "tests/watching_tests/watching_tests.h"
#include "tests/hearing_tests/hearing_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/modules_tests/modules_tests.h"
#include "tests/prediction_tests/prediction_tests.h"
#include "play/recording/recording.h"
#include "workshop/actions/actions.h"
#include "workshop/networking/networking.h"
#include "workshop/playing/playing.h"
#include "world/scenes/scenes.h"
#include "world/resources/resources.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

double tests::watching_place ( const world::world& in, world::entity which ) {

	double place [ 3 ] = { -1.0, 0.0, 0.0 };

	prediction_place ( in, which, place );

	return place [ 0 ];

}

void tests::a_recording_is_watched_after_its_code_is_gone ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	world::schedule authoring_plan;
	code::module_host authoring;
	play::play_state play;
	stock::list < code::module_entry > modules;
	stock::list < double > places;
	stock::text why;
	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-watching", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.play = &play;
	at.modules = &modules;
	code::module_host_start ( authoring, bench.game, authoring_plan );
	code::module_register ( authoring, module_entry, why );
	modules.push ( module_entry );

	uint64_t one = workshop::journal_create ( bench.doc );
	stock::text path = workshop::actions_quoted ( stock::path_join ( root, "run.replay" ) );
	stock::text save = stock::writer ( ).add ( "play_record_save out=" ).add ( path ).take ( );
	stock::text watch = stock::writer ( ).add ( "play_watch path=" ).add ( path ).take ( );

	workshop::journal_add ( bench.doc, one, "position" );
	workshop::journal_add ( bench.doc, one, "module_mover" );
	workshop::actions_command ( registry, at, "play_start paused=true" );
	workshop::actions_command ( registry, at, "play_step ticks=10" );
	workshop::actions_command ( registry, at, "play_record" );

	for ( int32_t t = 0; t <= 90; t++ ) {

		places.push ( watching_place ( *play.in, world::scenes_find ( *play.in, one ) ) );
		workshop::actions_command ( registry, at, "play_step" );

	}

	report.expect ( places [ 90 ] > places [ 0 ], "the module moves the entity while it is recorded" );
	report.expect ( workshop::actions_command ( registry, at, save.get ( ) ).fine && !workshop::actions_command ( registry, at, watch.get ( ) ).fine, "a recording is saved, and not watched while the game plays" );

	workshop::project game;

	game.file = stock::path_join ( root, "kite.project" );
	at.game = &game;

	workshop::action_result first = workshop::actions_command ( registry, at, "play_record_save" );
	workshop::action_result second = workshop::actions_command ( registry, at, "play_record_save" );

	report.expect ( first.fine && second.fine && first.value == stock::path_join ( root, "recordings/1.replay" ) && second.value == stock::path_join ( root, "recordings/2.replay" ), stock::text ( stock::writer ( ).add ( "without a name it is numbered in the game's recordings folder: " ).add ( first.message ).add ( ", " ).add ( second.message ).get ( ) ).get ( ) );
	at.game = nullptr;
	workshop::actions_command ( registry, at, "play_stop" );
	modules.clear ( );

	workshop::action_result opened = workshop::actions_command ( registry, at, watch.get ( ) );

	if ( !report.expect ( opened.fine && opened.message == "watching ticks 10 to 101 as game", opened.message.get ( ) ) )
		return;

	int32_t wrong = 0;

	for ( int32_t t = 0; t <= 90; t++ ) {

		wrong += play.ticks == 10 + t && watching_place ( *play.in, world::scenes_find ( *play.in, one ) ) == places [ t ] ? 0 : 1;
		workshop::actions_command ( registry, at, "play_step" );

	}

	report.same ( wrong, 0, "with the module gone, every tick shows the entity where it was" );
	report.expect ( workshop::actions_command ( registry, at, "play_step" ).fine && play.ticks == 101 && play.paused, "the last tick stays shown" );
	report.expect ( workshop::actions_command ( registry, at, "play_rewind tick=33" ).fine && play.ticks == 33 && watching_place ( *play.in, world::scenes_find ( *play.in, one ) ) == places [ 23 ], "any tick can be gone to" );
	report.expect ( !workshop::actions_command ( registry, at, "play_rewind tick=9" ).fine && !workshop::actions_command ( registry, at, "play_record" ).fine, "but none before the first, and a recording is not recorded" );
	workshop::actions_command ( registry, at, "play_stop" );
	report.expect ( !play.watch.on && play.watch.tape.reels.empty ( ), "stopping lets the recording go" );
	code::module_host_stop ( authoring );
	os::folder_remove_tree ( root );

}

void tests::a_networked_recording_shows_what_each_side_had ( check& report ) {

	world::world authored;
	workshop::network_play playing;
	stock::list < code::module_entry > modules;
	workshop::network_setup setup;
	stock::text why;

	world::world_start ( authored );

	const int32_t types [ 3 ] = { authored.types.position, authored.types.rotation, authored.types.net_entity };
	world::entity runner = world::world_create_with ( authored, types, 3 );

	setup.conditions.delay = 50000000ll;
	setup.time.rate = 64;

	if ( !report.expect ( workshop::networking_begin ( playing, authored, modules, setup, why ), why.get ( ) ) )
		return;

	stock::list < double > seen;
	int64_t first = 0;

	for ( int32_t t = 0; t < 64 * 6; t++ ) {

		double place [ 3 ] = { ( playing.served->server.tick + 1 ) * 0.125, 0.0, 0.0 };

		stock::bytes_copy ( world::world_write ( *playing.served->play.in, runner, playing.served->play.in->types.position ), place, 24 );

		if ( t == 64 * 4 )
			workshop::networking_record ( playing );

		workshop::networking_tick ( playing, nullptr );

		if ( t < 64 * 4 )
			continue;

		const net::client_side& session = playing.guests [ 1 ]->session;

		if ( seen.empty ( ) )
			first = session.tick;

		seen.push ( session.view_time );

	}

	workshop::networking_record_end ( playing );

	play::play_state shown;
	world::world_replay kept = playing.tape;

	report.expect ( !play::recording_check ( kept, nullptr, setup.time, modules ).fine, "it holds no inputs to check" );

	if ( !report.expect ( play::watching_open ( shown, stock::move ( kept ), modules, why ) && play::watching_sides ( shown ) == "server, player 1, player 2", why.get ( ) ) )
		return;

	int64_t tick = first + 60;

	report.expect ( shown.time.rate == 64, "it plays at the rate it was recorded at" );
	report.expect ( play::watching_go ( shown, tick, why ) && watching_place ( *shown.in, runner ) == tick * 0.125, "the server had the runner where that tick put it" );
	report.expect ( play::watching_side ( shown, stock::text ( "player 2" ), why ) && shown.ticks == tick, "the other side is shown at the same tick" );

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;
	double place = -1.0;

	world::query_add ( all, shown.in->types.net_entity, world::query_access::READ );

	while ( world::query_next ( *shown.in, all, walk, chunk ) )
		for ( int32_t r = 0; r < chunk.count; r++ )
			place = watching_place ( *shown.in, chunk.ids [ r ] );

	report.expect ( stock::abs ( place - seen [ 60 ] * 0.125 ) < 0.01, stock::writer ( ).add ( "where the player's picture had it: at " ).fixed ( place, 3 ).add ( " m, drawn as of tick " ).fixed ( seen [ 60 ], 3 ).take ( ).get ( ) );
	report.expect ( tick * 0.125 - place > 0.125 * 6.4, "which is more than the 100 ms round trip behind the server" );
	report.expect ( !play::watching_side ( shown, stock::text ( "player 3" ), why ) && why == "the recording has no player 3; it has server, player 1, player 2", why.get ( ) );

}

void tests::only_the_marked_parts_are_played ( check& report ) {

	world::world authored;
	play::play_state game;
	stock::list < code::module_entry > modules;
	stock::list < int64_t > shown;
	stock::list < uint8_t > bytes;
	world::world_replay kept;
	stock::text why;

	world::world_start ( authored );
	game.time.rate = 20;

	if ( !report.expect ( play::play_start ( game, authored, modules ) && play::recording_start ( game, why ), why.get ( ) ) )
		return;

	for ( int32_t t = 1; t <= 200; t++ ) {

		if ( t == 60 || t == 70 || t == 150 ) {

			game.hearing.moment = play::hearing_moment::TICK;
			stock::bytes_copy ( world::resource_add ( *game.in, game.in->types.tick ) + 8, &game.ticks, 8 );
			play::recording_mark ( &game, t == 150 ? "round won" : "kill", 0.5f, t == 60 ? 0.25f : 1.0f );
			game.hearing.moment = play::hearing_moment::AHEAD;
			play::recording_mark ( &game, "guessed", 0.5f, 0.5f );

		}

		play::play_tick ( game, nullptr );

	}

	world::replay_save ( game.tape, bytes );

	if ( !report.expect ( world::replay_load ( bytes.data ( ), bytes.count ( ), kept ) && kept.marks.count ( ) == 3, "the three marks of the ticks are in the file, and none of a guess" ) )
		return;

	const world::replay_mark& first = kept.marks [ 0 ];

	report.expect ( first.name == "kill" && first.tick == 59 && first.from == 49 && first.to == 64, "half a second before is 10 ticks at 20 a second, a quarter after is 5" );

	play::play_state again;

	if ( !report.expect ( play::watching_open ( again, stock::move ( kept ), modules, why ), why.get ( ) ) )
		return;

	again.watch.marked = true;

	for ( int32_t t = 0; t < 300 && !again.paused; t++ ) {

		play::watching_next ( again );

		if ( !again.paused )
			shown.push ( again.ticks );

	}

	report.expect ( shown.count ( ) == 41 + 31 && shown [ 0 ] == 49 && shown [ 40 ] == 89 && shown [ 41 ] == 139 && shown.back ( ) == 169, "ticks 49 to 89 and 139 to 169 are shown, the two parts that meet as one, and then it pauses" );
	play::recording_cut ( game, 100 );
	report.expect ( game.tape.marks.count ( ) == 2, "rewinding drops the marks after the tick gone to" );

	for ( int32_t cut = bytes.count ( ) - 90; cut < bytes.count ( ); cut++ )
		report.expect ( !world::replay_load ( bytes.data ( ), cut, kept ), "a file cut inside its marks is refused" );

}

void tests::a_recording_plays_the_sounds_of_its_ticks ( check& report ) {

	play::play_state recorded;
	play::hearing_state again;
	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-noted", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	os::folder_create ( stock::path_join ( root, "sounds" ) );
	hearing_tone_file ( stock::path_join ( root, "sounds/coin.wav" ) );

	play::hearing_state& state = recorded.hearing;

	state.root = root;
	again.root = root;
	play::hearing_start ( state, false );
	play::hearing_start ( again, false );
	state.noting = true;
	play::hearing_begin ( state, 1, play::hearing_moment::AHEAD );
	play::hearing_output_play ( &state, "coin", 0.5f, 1.0f );
	play::hearing_begin ( state, 1, play::hearing_moment::TICK );
	play::hearing_output_play ( &state, "coin", 0.5f, 1.0f );
	play::hearing_output_play ( &state, "coin", 0.25f, 2.0f );
	state.hushed = true;
	play::hearing_output_play ( &state, "coin", 0.5f, 1.0f );
	report.same ( state.played, 2, "a tick plays two sounds, one of them already ahead of it" );
	play::hearing_play_noted ( again, state.noted );
	report.same ( again.played, 2, "and playing back what was noted plays the two" );

	stock::list < uint8_t > cut = state.noted;

	cut.resize ( cut.count ( ) - 3 );
	play::hearing_play_noted ( again, cut );
	report.same ( again.played, 3, "a note cut short plays nothing" );
	play::hearing_stop ( state );
	play::hearing_stop ( again );
	os::folder_remove_tree ( root );

}

void tests::a_recording_is_named_from_the_games_folder ( check& report ) {

	workshop::action_context at;
	workshop::project game;

	game.file = stock::text ( "C:/games/kite/kite.project" );
	report.expect ( workshop::playing_tape_path ( at, "match.replay" ) == "match.replay", "without a project a name is left as it is" );
	at.game = &game;
	report.expect ( workshop::playing_tape_path ( at, "tapes/match.replay" ) == "C:/games/kite/tapes/match.replay", workshop::playing_tape_path ( at, "tapes/match.replay" ).get ( ) );
	report.expect ( workshop::playing_tape_path ( at, "D:/tapes/match.replay" ) == "D:/tapes/match.replay", "a full path is kept" );

}

void tests::watching_tests ( suite& into ) {

	into.add ( "a_recording_is_watched_after_its_code_is_gone", a_recording_is_watched_after_its_code_is_gone );
	into.add ( "a_networked_recording_shows_what_each_side_had", a_networked_recording_shows_what_each_side_had );
	into.add ( "only_the_marked_parts_are_played", only_the_marked_parts_are_played );
	into.add ( "a_recording_plays_the_sounds_of_its_ticks", a_recording_plays_the_sounds_of_its_ticks );
	into.add ( "a_recording_is_named_from_the_games_folder", a_recording_is_named_from_the_games_folder );

}