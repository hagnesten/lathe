#include "tests/storing_tests/storing_tests.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "tests/generator_tests/generator_tests.h"
#include "tests/saving_tests/saving_tests.h"
#include "world/scenes/scenes.h"
#include "world/snapshots/snapshots.h"
#include "stock/essentials/basics/basics.h"

bool tests::storing_bench ( check& report, play::play_state& game, stock::text& folder ) {

	world::world authored;
	world::scene_set set;
	stock::list < code::module_entry > modules;

	if ( !saving_house ( report, authored, set ) || !report.expect ( os::folder_temp_make ( "storing", folder ) == os::file_error::NONE && play::play_start ( game, authored, modules ), "a game starts beside a folder for its saves" ) )
		return false;

	game.storing.folder = folder;
	game.storing.game = "Cellar";

	return true;

}

bool tests::storing_asks ( play::play_state& game, lathe::save_act act, const char* slot, const char* title ) {

	int32_t number = 0;

	return play::storing_hear ( &game, act, slot, title, number, nullptr );

}

void tests::games_keep_and_open_saves_between_ticks ( check& report ) {

	play::play_state game;
	stock::text folder;

	if ( !storing_bench ( report, game, folder ) )
		return;

	for ( int32_t i = 0; i < 20; i++ )
		play::play_tick ( game, nullptr );

	uint64_t saved = world::snapshot_hash ( *game.in );

	report.expect ( storing_asks ( game, lathe::save_act::KEEP, "one", "Before the door" ), "a game asks to be saved" );
	report.expect ( !os::file_exists ( play::slots_file ( folder, "one" ) ), "nothing is written while its systems run" );
	play::play_tick ( game, nullptr );
	report.expect ( os::file_exists ( play::slots_file ( folder, "one" ) ), "it is written before the next tick" );

	for ( int32_t i = 0; i < 30; i++ )
		play::play_tick ( game, nullptr );

	report.expect ( storing_asks ( game, lathe::save_act::OPEN, "one", "" ) && game.ticks == 51, "it asks for the save back" );
	report.expect ( play::storing_settle ( game ) && game.ticks == 20 && world::snapshot_hash ( *game.in ) == saved, "and is where it was" );
	report.expect ( !play::storing_settle ( game ), "an ask is carried out once" );
	report.expect ( storing_asks ( game, lathe::save_act::KEEP, "two", "" ) && !play::storing_settle ( game ) && game.ticks == 20 && os::file_exists ( play::slots_file ( folder, "two" ) ), "a game that stands still can be saved too" );
	os::folder_remove_tree ( folder );

}

void tests::games_see_their_saves_newest_first ( check& report ) {

	play::play_state game;
	stock::text folder;
	lathe::save_facts facts;
	int32_t number = 0;

	if ( !storing_bench ( report, game, folder ) )
		return;

	report.expect ( play::storing_hear ( &game, lathe::save_act::COUNT, "", "", number, nullptr ) && number == 0, "a new game has no saves" );
	storing_asks ( game, lathe::save_act::KEEP, "one", "First" );
	play::storing_settle ( game );
	os::clock_rest ( 20000000 );

	for ( int32_t i = 0; i < 20; i++ )
		play::play_tick ( game, nullptr );

	storing_asks ( game, lathe::save_act::KEEP, "two", "Second" );
	play::storing_settle ( game );
	report.expect ( play::storing_hear ( &game, lathe::save_act::COUNT, "", "", number, nullptr ) && number == 2, "both are counted" );
	number = 0;
	report.expect ( play::storing_hear ( &game, lathe::save_act::LOOK, "", "", number, &facts ) && stock::equal ( facts.slot, "two" ) && stock::equal ( facts.title, "Second" ), "the newest comes first" );
	report.expect ( facts.written > 1700000000 && facts.written < 10000000000 && facts.size > 0 && !facts.problem [ 0 ], "with the time in seconds and its size" );
	report.same ( facts.tick, 20, "and the tick the game was in" );
	number = 1;
	report.expect ( play::storing_hear ( &game, lathe::save_act::LOOK, "", "", number, &facts ) && facts.tick == 0, "the older one was made before the first tick" );
	number = 2;
	report.expect ( !play::storing_hear ( &game, lathe::save_act::LOOK, "", "", number, &facts ), "there is no third" );
	storing_asks ( game, lathe::save_act::DROP, "two", "" );
	play::storing_settle ( game );
	report.expect ( !storing_asks ( game, lathe::save_act::FIND, "two", "" ) && storing_asks ( game, lathe::save_act::FIND, "one", "" ), "a deleted one is not found" );
	storing_asks ( game, lathe::save_act::RESTORE, "two", "" );
	play::storing_settle ( game );
	report.expect ( storing_asks ( game, lathe::save_act::FIND, "two", "" ), "until it is brought back" );
	os::folder_remove_tree ( folder );

}

void tests::saves_that_cannot_be_opened_are_refused_at_once ( check& report ) {

	play::play_state game;
	stock::text folder;

	if ( !storing_bench ( report, game, folder ) )
		return;

	os::file_save ( play::slots_file ( folder, "torn" ), "LSAV", 4 );
	report.expect ( !storing_asks ( game, lathe::save_act::OPEN, "nine", "" ), "one that is not there" );
	report.expect ( !storing_asks ( game, lathe::save_act::OPEN, "torn", "" ), "one that is damaged" );
	report.expect ( !storing_asks ( game, lathe::save_act::KEEP, "../out", "" ), "a slot that is a path" );
	game.storing.folder = stock::text ( );
	report.expect ( !storing_asks ( game, lathe::save_act::KEEP, "one", "" ), "a game without a place for saves" );
	report.expect ( game.storing.asks.empty ( ), "none of them waits" );
	os::folder_remove_tree ( folder );

}

void tests::nothing_is_saved_while_the_past_is_played_again ( check& report ) {

	play::play_state game;
	stock::text folder;

	if ( !storing_bench ( report, game, folder ) )
		return;

	game.hearing.hushed = true;
	report.expect ( !storing_asks ( game, lathe::save_act::KEEP, "one", "" ), "a tick that is run again saves nothing" );
	game.hearing.hushed = false;
	game.watch.on = true;
	report.expect ( !storing_asks ( game, lathe::save_act::KEEP, "one", "" ), "nor does a recording that is watched" );
	game.watch.on = false;
	report.expect ( storing_asks ( game, lathe::save_act::KEEP, "one", "" ), "a running game does" );
	play::play_stop ( game );
	report.expect ( game.storing.asks.empty ( ), "a game that stops takes its asks with it" );
	os::folder_remove_tree ( folder );

}

void tests::only_frame_systems_take_saves ( check& report ) {

	report.expect ( generator_refuses ( "namespace game { [[lathe::system ( tick )]] void a ( lathe::saves kept ); }", "", "the only one that can save or load" ), "a tick system is refused" );
	report.expect ( generator_refuses ( "namespace game { [[lathe::system ( draw )]] void a ( lathe::saves kept ); }", "", "the only one that can save or load" ), "and so is one that draws" );

}

void tests::storing_tests ( suite& into ) {

	into.add ( "games_keep_and_open_saves_between_ticks", games_keep_and_open_saves_between_ticks );
	into.add ( "games_see_their_saves_newest_first", games_see_their_saves_newest_first );
	into.add ( "saves_that_cannot_be_opened_are_refused_at_once", saves_that_cannot_be_opened_are_refused_at_once );
	into.add ( "nothing_is_saved_while_the_past_is_played_again", nothing_is_saved_while_the_past_is_played_again );
	into.add ( "only_frame_systems_take_saves", only_frame_systems_take_saves );

}