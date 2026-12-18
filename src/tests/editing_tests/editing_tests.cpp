#include "tests/editing_tests/editing_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "workshop/shell/shell.h"
#include "workshop/starter/starter.h"
#include "world/scenes/scenes.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

double tests::editing_x ( const play::play_state& play, uint64_t id ) {

	if ( !play.in )
		return -1.0;

	world::entity one = world::scenes_find ( *play.in, id );
	double x = -1.0;

	if ( one.valid ( ) && world::world_has ( *play.in, one, play.in->types.position ) )
		stock::bytes_copy ( &x, world::world_read ( *play.in, one, play.in->types.position ), 8 );

	return x;

}

void tests::editing_swaps_new_code_while_playing ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;

	if ( !driver_prepare ( "editing_swaps_new_code_while_playing", tools, sdk, root ) )
		return;

	stock::text module = stock::path_join ( root, "module" );
	stock::text scene = stock::path_join ( root, "level.scene" );
	stock::text objects = stock::path_join ( stock::path_parent ( stock::path_parent ( sdk ) ), "build/modules/editing-test" );

	os::folder_create ( module );
	build_write ( module, "game.h", driver_header ( ) );
	build_write ( module, "game.cpp", driver_code ( false ) );
	build_write ( root, "level.scene", "lathe scene 1\n@9 entity\n@9 position.value 0.0 0.0 0.0\n@9 game::mover.speed 4\n" );

	{

		program::doing_state state;
		stock::writer out;
		stock::list < uint8_t > bytes;
		fonts::face font;
		workshop::shell* made = stock::create < workshop::shell > ( stock::memory_tag::TESTS );
		code::live_watch watch;

		if ( !report.expect ( program::doing_open ( state, scene.get ( ), module.get ( ), "editor", out, "editing-test" ), out.get ( ) ) ) {

			stock::destroy ( made );
			program::doing_close ( state );
			os::folder_remove_tree ( root );

			return;

		}

		fonts::pixel_font_open ( bytes, font );
		workshop::shell_start ( *made, state.at.doc, state.registry, state.at, &font, true );
		code::live_entries ( *state.live, LIVE_NONE, nullptr, made->modules );
		made->authoring_host = &state.live->host;
		made->authoring_plan = &state.plan;
		workshop::shell_act ( *made, "play_start" );
		workshop::shell_play_ticks ( *made, 30 );

		double before = editing_x ( made->play, 9 );

		report.expect ( made->play.playing && before > 1.999 && before < 2.001, "the scene plays with its module's code" );
		report.expect ( program::editing_watch ( state, watch ), "the editor watches the module's folder" );
		build_write ( module, "game.cpp", driver_code ( true ) );

		for ( int32_t i = 0; i < 300 && !made->status.starts ( "built in" ) && !made->status.starts ( "the change did not build" ); i++ ) {

			program::editing_swap ( state, *made, watch );

			if ( !made->status.starts ( "built in" ) )
				os::clock_rest ( 50000000ll );

		}

		report.expect ( made->status.starts ( "built in" ) && made->status.find ( "the game plays on" ) >= 0, made->status.get ( ) );
		report.expect ( made->play.playing && made->play.ticks == 30 && editing_x ( made->play, 9 ) == before, "the game is still at tick 30 with the entity where it was" );

		workshop::shell_play_ticks ( *made, 30 );

		double after = editing_x ( made->play, 9 );

		report.expect ( after > 5.999 && after < 6.001, "and the next ticks run the changed rule, twice as fast" );
		report.expect ( made->problems.errors == 0, "a build that worked leaves no errors in the Code tab" );

		build_write ( module, "game.cpp", "#include \"game.h\"\nnamespace game {\nvoid broken ( ) { return 1; }\n}\n" );

		for ( int32_t i = 0; i < 300 && !made->status.starts ( "the change did not build" ); i++ ) {

			program::editing_swap ( state, *made, watch );

			if ( !made->status.starts ( "the change did not build" ) )
				os::clock_rest ( 50000000ll );

		}

		bool listed = made->problems.errors > 0 && made->problem_picked == 0 && made->problems.items [ 0 ].file.find ( "game.cpp" ) >= 0 && made->problems.items [ 0 ].line == 3;

		report.expect ( made->status.starts ( "the change did not build" ) && listed && made->play.playing && editing_x ( made->play, 9 ) == after, listed ? made->status.get ( ) : "a change that does not build lists its problems in the Code tab, with the game still playing the old code" );
		code::watch_stop ( watch );
		workshop::shell_play ( *made, false );
		stock::destroy ( made );
		program::doing_close ( state );

	}

	if ( os::file_is_folder ( objects ) )
		os::folder_remove_tree ( objects );

	os::folder_remove_tree ( root );

}

void tests::editing_opens_a_project_from_the_start_page ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;
	stock::text path;
	stock::text why;

	if ( !driver_prepare ( "editing_opens_a_project_from_the_start_page", tools, sdk, root ) )
		return;

	stock::text objects = stock::path_join ( stock::path_parent ( stock::path_parent ( sdk ) ), "build/modules/StartPageTest" );

	if ( !report.expect ( workshop::starter_make ( root, stock::text ( "StartPageTest" ), path, why ), why.get ( ) ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	{

		program::doing_state state;
		stock::list < uint8_t > bytes;
		fonts::face font;
		workshop::shell* made = stock::create < workshop::shell > ( stock::memory_tag::TESTS );

		fonts::pixel_font_open ( bytes, font );
		workshop::shell_start ( *made, nullptr, state.registry, state.at, &font, true );
		made->hub = true;
		made->hub_choice = stock::text ( "nowhere/none.project" );
		report.expect ( !program::editing_open_choice ( state, *made ) && made->hub && made->status.starts ( "cannot read the project" ), "a project that cannot be read leaves the start page up and says why" );

		made->hub_choice = path;

		bool opened = program::editing_open_choice ( state, *made );

		report.expect ( opened && !made->hub && made->doc && made->at->game && made->at->game->name == "StartPageTest" && made->modules.count ( ) == 1 && made->play.controlled && made->status == "opened StartPageTest", made->status.get ( ) );

		if ( opened ) {

			workshop::shell_act ( *made, "play_start" );
			report.expect ( made->play.playing && world::scenes_find ( *made->play.in, 3 ).valid ( ), "and its game plays at once" );
			workshop::shell_play ( *made, false );

		}

		stock::destroy ( made );
		program::doing_close ( state );

	}

	if ( os::file_is_folder ( objects ) )
		os::folder_remove_tree ( objects );

	os::folder_remove_tree ( root );

}

void tests::editing_tests ( suite& into ) {

	into.add ( "editing_swaps_new_code_while_playing", editing_swaps_new_code_while_playing );
	into.add ( "editing_opens_a_project_from_the_start_page", editing_opens_a_project_from_the_start_page );

}