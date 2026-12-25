#include "tests/ship_tests/ship_tests.h"
#include "tests/assets_tests/assets_tests.h"
#include "tests/build_tests/build_tests.h"
#include "os/process/subsystem/subsystem.h"
#include "tests/driver_tests/driver_tests.h"
#include "ship/bundle/bundle.h"
#include "ship/engine/engine.h"
#include "ship/filling/filling.h"
#include "ship/manifest/manifest.h"
#include "ship/stamping/stamping.h"
#include "input/scripted/scripted.h"
#include "program/running/running.h"
#include "workshop/emblem/emblem.h"
#include "world/scenes/scenes.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"
#include "sdk/lathe/lathe.h"
#include "world/resources/resources.h"
#include "play/recording/recording.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/spawn/spawn.h"
#include "os/process/machine/machine.h"
#include "os/time/clock/clock.h"
#include "stock/memory/bytes/bytes.h"
#include "content/packs/mounting/mounting.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::ship_manifests_read_back ( check& report ) {

	ship::game_manifest game;
	ship::game_manifest back;
	stock::lines_writer out;
	stock::text why;

	game.name = stock::text ( "Spark Run" );
	game.scene = stock::text ( "level one.scene" );
	game.module = stock::text ( "game.dll" );
	game.actions = stock::text ( "keys.actions" );
	game.width = 800;
	game.height = 600;
	game.rules.players = 10.0;
	ship::manifest_write ( game, out );

	bool read = ship::manifest_read ( out.out.get ( ), out.out.size ( ), back, why );

	report.expect ( read && back.name == "Spark Run" && back.scene == "level one.scene" && back.module == "game.dll" && back.actions == "keys.actions" && back.width == 800 && back.height == 600 && back.rules.players == 10.0, why.empty ( ) ? "a game reads back as it was written" : why.get ( ) );

	stock::lines_writer bare;

	game.actions = stock::text ( );
	ship::manifest_write ( game, bare );
	report.expect ( stock::text ( bare.out.get ( ), bare.out.size ( ) ).find ( "actions" ) < 0 && ship::manifest_read ( bare.out.get ( ), bare.out.size ( ), back, why ) && back.actions.empty ( ), "a game without an action file has no actions line" );

}

void tests::ship_manifests_refuse_mistakes ( check& report ) {

	ship::game_manifest back;
	stock::text why;
	const char* scene = "lathe scene 1\n";
	const char* newer = "lathe game 2\nscene \"a.scene\"\nmodule \"game.dll\"\n";
	const char* climbing = "lathe game 1\nscene \"../a.scene\"\nmodule \"game.dll\"\n";
	const char* moduleless = "lathe game 1\nscene \"a.scene\"\n";
	const char* tiny = "lathe game 1\nscene \"a.scene\"\nmodule \"game.dll\"\nwindow 8 8\n";
	const char* unknown = "lathe game 1\nscene \"a.scene\"\nmodule \"game.dll\"\nspeed 9\n";

	report.expect ( !ship::manifest_read ( scene, stock::length ( scene ), back, why ) && why == "line 1: not a Lathe game", "a scene is not a game" );
	report.expect ( !ship::manifest_read ( newer, stock::length ( newer ), back, why ) && why == "line 1: a game of another version", "a game of another version is refused" );
	report.expect ( !ship::manifest_read ( climbing, stock::length ( climbing ), back, why ) && why.starts ( "line 2:" ), "files must sit beside the game, never in a folder above it" );
	report.expect ( !ship::manifest_read ( moduleless, stock::length ( moduleless ), back, why ) && why == "a game names its scene and its module", "a game without its module is refused" );
	report.expect ( !ship::manifest_read ( tiny, stock::length ( tiny ), back, why ) && why.starts ( "line 4:" ), "a window too small to use is refused" );
	report.expect ( !ship::manifest_read ( unknown, stock::length ( unknown ), back, why ) && why.starts ( "line 4:" ), "an unknown line is refused" );

}

void tests::ship_games_start_on_the_full_screen ( check& report ) {

	ship::player_state state;
	ship::game_manifest back;
	stock::lines_writer full;
	stock::lines_writer windowed;
	stock::list < stock::text > none;
	stock::list < stock::text > asked;
	stock::text root;
	stock::text why;
	const char* wrong = "lathe game 1\nscene \"a.scene\"\nmodule \"game.dll\"\nwindow 800 600 tiny\n";

	state.game.scene = stock::text ( "a.scene" );
	state.game.module = stock::text ( "game.dll" );
	ship::manifest_write ( state.game, full );
	report.expect ( ship::manifest_read ( full.out.get ( ), full.out.size ( ), back, why ) && !back.windowed, "a game fills the screen unless it says otherwise" );
	state.game.windowed = true;
	ship::manifest_write ( state.game, windowed );
	report.expect ( ship::manifest_read ( windowed.out.get ( ), windowed.out.size ( ), back, why ) && back.windowed, "and one that starts in a window reads back" );
	report.expect ( !ship::manifest_read ( wrong, stock::length ( wrong ), back, why ) && why.starts ( "line 4:" ), "another word after the size is refused" );

	if ( !report.expect ( os::folder_temp_make ( "lathe-filling", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text choice = stock::path_join ( root, FILLING_FILE );

	report.expect ( !program::running_fills ( state, none, choice ), "the project's window is kept to" );
	state.game.windowed = false;
	report.expect ( program::running_fills ( state, none, choice ), "and so is its full screen" );
	report.expect ( ship::filling_keep ( choice, false ) && !program::running_fills ( state, none, choice ), "a player who chose a window gets it the next time" );
	asked.push ( stock::text ( "Kite.exe" ) );
	asked.push ( stock::text ( "--full-screen" ) );
	report.expect ( program::running_fills ( state, asked, choice ), "an option goes before what was kept" );
	asked [ 1 ] = stock::text ( "--windowed" );
	report.expect ( ship::filling_keep ( choice, true ) && program::running_fills ( state, none, choice ) && !program::running_fills ( state, asked, choice ), "both ways" );
	asked [ 1 ] = stock::text ( "--frames" );
	asked.push ( stock::text ( "3" ) );
	report.expect ( !program::running_fills ( state, asked, choice ), "a run of a few frames never fills the screen" );

	os::event press = os::event_make ( nullptr, os::event_kind::KEY_DOWN );

	press.pressed = os::key::F11;
	report.expect ( program::running_switches ( press ), "F11 switches" );
	press.repeat = true;
	report.expect ( !program::running_switches ( press ), "once for each press" );
	press.repeat = false;
	press.pressed = os::key::ENTER;
	report.expect ( !program::running_switches ( press ), "Enter alone is the game's" );
	press.modifiers = WINDOW_MODIFIER_ALT;
	report.expect ( program::running_switches ( press ), "Alt+Enter switches too" );
	os::folder_remove_tree ( root );

}

double tests::ship_mover_x ( const ship::player_state& state, uint64_t id ) {

	if ( !state.play.in )
		return -1.0;

	world::entity one = world::scenes_find ( *state.play.in, id );
	const uint8_t* cell = one.valid ( ) && world::world_has ( *state.play.in, one, state.play.in->types.position ) ? world::world_read ( *state.play.in, one, state.play.in->types.position ) : nullptr;
	double x = -1.0;

	if ( cell )
		stock::bytes_copy ( &x, cell, 8 );

	return x;

}

void tests::ship_bundles_run_on_their_own ( check& report ) {

	code::toolset tools;
	ship::ship_request asked;
	stock::text root;

	if ( !driver_prepare ( "ship_bundles_run_on_their_own", tools, asked.sdk, root ) )
		return;

	stock::text module = stock::path_join ( root, "module" );

	os::folder_create ( module );
	build_write ( module, "game.h", driver_header ( ) );
	build_write ( module, "game.cpp", driver_code ( false ) );
	build_write ( module, "walking.h", "#pragma once\n#include \"lathe.h\"\nnamespace game {\n[[lathe::system ( frame )]]\nvoid walking ( lathe::controls held );\n}\n" );
	build_write ( module, "walking.cpp", "#include \"walking.h\"\nvoid game::walking ( lathe::controls held ) {\nheld.context_on ( \"car\", false );\n}\n" );
	build_write ( root, "level.scene", "lathe scene 1\n@7 entity\n@7 position.value 0.0 0.0 0.0\n@7 game::mover.speed 4\n@7 game::mover.lane 2\n" );
	build_write ( root, "keys.actions", "lathe actions 1\ncontext car above\naction move stick move\naction gear button 0 context car\nbind move keys \"A\" \"D\" \"W\" \"S\"\nbind gear key \"D\"\n" );
	os::program_path ( asked.program );
	asked.name = stock::text ( "Mover" );
	asked.scene = stock::path_join ( root, "level.scene" );
	asked.module = module;
	asked.actions = stock::path_join ( root, "keys.actions" );
	asked.out = stock::path_join ( root, "Mover" );
	asked.build = stock::path_join ( root, "objects" );

	ship::ship_result made;
	bool shipped = ship::ship_make ( asked, tools, made );

	if ( !report.expect ( shipped, made.problem.get ( ) ) ) {

		stock::writer said;

		code::problems_write ( made.report, said );
		report.expect ( false, said.get ( ) );
		os::folder_remove_tree ( root );

		return;

	}

	bool complete = made.files.count ( ) == 4;

	for ( const stock::text& file : made.files )
		complete = complete && os::file_exists ( file );

	bool windows = os::system_now ( ) == os::system_kind::WINDOWS;
	stock::text player = stock::path_join ( asked.out, stock::writer ( ).add ( "Mover" ).add ( os::program_suffix ( ) ).take ( ) );

	report.expect ( complete && os::file_exists ( player ), "the bundle holds the player, the scene, the action file and the game" );
	report.expect ( made.apart.empty ( ) && !os::file_exists ( stock::path_join ( asked.out, stock::writer ( ).add ( "game" ).add ( os::library_suffix ( ) ).take ( ) ) ), made.apart.empty ( ) ? "and the player holds the game's code" : made.apart.get ( ) );

	if ( windows )
		report.expect ( os::subsystem_of ( player ) == SUBSYSTEM_WINDOWED, "the game is a windowed program, so no console opens beside it" );

	{

		ship::player_state played;
		stock::text why;
		bool opened = ship::player_open ( played, made.game, why );

		report.expect ( opened && played.play.controlled && played.game.name == "Mover", why.empty ( ) ? "the bundle opens with its actions" : why.get ( ) );

		if ( opened ) {

			ship::player_ticks ( played, BUNDLE_CHECK_TICKS, nullptr );

			double x = ship_mover_x ( played, 7 );

			report.expect ( x > 3.999 && x < 4.001, "the module's systems move the scene's entity, four units in a second" );
			report.expect ( ship::player_hash ( played ) == made.hash && made.hash != 0, "and the world ends the same as when it was shipped" );

		}

	}

	if ( windows ) {

		ship::player_state played;
		stock::text why;
		stock::writer backward;

		for ( int32_t i = 0; i < made.game.size ( ); i++ )
			backward.letter ( made.game [ i ] == '/' ? '\\' : made.game [ i ] );

		bool opened = ship::player_open ( played, stock::text ( backward.get ( ), backward.size ( ) ), why );

		report.expect ( opened && ship::player_ticks ( played, 1, nullptr ), why.empty ( ) ? "a game named with backslashes, as Windows writes paths, opens with its module beside it" : why.get ( ) );

	}

	os::spawn_settings settings;
	os::process child;
	stock::writer wanted;

	settings.program = player;
	settings.folder = root;
	settings.arguments.push ( stock::text ( "--check" ) );
	settings.arguments.push ( stock::text ( "60" ) );
	wanted.add ( "Mover: tick 60, world hash " ).hex ( made.hash, 16 );

	bool ran = child.start ( settings ) && child.wait ( BUILD_WAIT ) && child.exit_code ( ) == 0;
	stock::text said = child.output_text ( );

	report.expect ( ran && said.find ( wanted.get ( ) ) >= 0, ran ? said.get ( ) : "the shipped program runs" );
	child.close ( );

	const char* presses = "lathe presses 1\nat 0.5 press key \"D\"\n";
	stock::writer pressed;

	{

		ship::player_state played;
		input::scripted_presses script;
		stock::text why;
		bool fine = ship::player_open ( played, made.game, why ) && input::scripted_read ( presses, stock::length ( presses ), script, why ) && program::running_check ( played, 60, script );
		uint64_t hash = ship::player_hash ( played );

		const input::action_value* moved = fine ? input::actions_value ( played.play.controls, played.play.player, "move" ) : nullptr;

		report.expect ( fine && hash != made.hash, "a key pressed half a second in changes the world the game ends in" );
		report.expect ( moved && moved->x == 1.0f, "and moves the player, since the game's frame system turned off the car, which would take the key" );
		pressed.add ( "Mover: tick 60, world hash " ).hex ( hash, 16 );

	}

	build_write ( root, "right.presses", presses );
	settings.arguments.push ( stock::text ( "--presses" ) );
	settings.arguments.push ( stock::path_join ( root, "right.presses" ) );
	ran = child.start ( settings ) && child.wait ( BUILD_WAIT ) && child.exit_code ( ) == 0;
	said = child.output_text ( );
	report.expect ( ran && said.find ( pressed.get ( ) ) >= 0, ran ? said.get ( ) : "the shipped program plays a presses file" );
	child.close ( );
	os::folder_remove_tree ( root );

}

void tests::ship_makes_a_server_without_pictures_or_sounds ( check& report ) {

	code::toolset tools;
	ship::ship_request asked;
	ship::ship_result made;
	stock::text root;

	if ( !driver_prepare ( "ship_makes_a_server_without_pictures_or_sounds", tools, asked.sdk, root ) )
		return;

	stock::text module = stock::path_join ( root, "module" );

	os::folder_create ( module );
	build_write ( module, "game.h", driver_header ( ) );
	build_write ( module, "game.cpp", driver_code ( false ) );
	build_write ( root, "floor.obj", "v 0 0 0\nv 1 0 0\nv 0 0 1\nf 1 2 3\n" );
	build_write ( root, "hero.png", "not looked at" );
	build_write ( root, "step.wav", "not looked at" );
	build_write ( root, "level.scene", "lathe scene 1\n@7 entity\n@7 position.value 0.0 0.0 0.0\n@7 game::mover.speed 4\n@8 entity\n@8 model_3d.path \"floor.obj\"\n@9 entity\n@9 sprite_2d.picture \"hero.png\"\n@9 sound_3d.clip \"step.wav\"\n" );
	os::program_path ( asked.program );
	asked.name = stock::text ( "Mover" );
	asked.scene = stock::path_join ( root, "level.scene" );
	asked.module = module;
	asked.content = root;
	asked.out = stock::path_join ( root, "server" );
	asked.build = stock::path_join ( root, "objects" );
	asked.server = true;
	asked.time.rate = 128;
	os::folder_ready ( stock::path_join ( root, "levels/yard" ) );
	build_write ( root, "levels/yard/yard.scene", "lathe scene 1\n@9 entity\n@9 sprite_2d.picture \"levels/yard/wall.png\"\n" );
	build_write ( root, "levels/yard/wall.png", "not looked at" );
	build_write ( root, "levels/yard/notes.txt", "not shipped" );

	bool shipped = ship::ship_make ( asked, tools, made );

	if ( report.expect ( shipped, made.problem.get ( ) ) ) {

		stock::text player = stock::path_join ( asked.out, stock::writer ( ).add ( "Mover" ).add ( os::program_suffix ( ) ).take ( ) );
		content::billet pack;
		stock::text why;

		report.expect ( content::billet_open ( ship::player_pack ( asked.out, asked.name, 0 ), nullptr, pack, why ) && content::billet_find ( pack, "floor.obj" ) && !content::billet_find ( pack, "hero.png" ) && !content::billet_find ( pack, "step.wav" ), "the server has the model bodies are made from and neither the picture nor the sound" );
		report.expect ( os::file_exists ( stock::path_join ( asked.out, "levels/yard/yard.scene" ) ) && os::file_exists ( stock::path_join ( asked.out, "levels/yard/wall.png" ) ) && !os::file_exists ( stock::path_join ( asked.out, "levels/yard/notes.txt" ) ), "but all of the levels it can send to players" );

		if ( os::system_now ( ) == os::system_kind::WINDOWS )
			report.expect ( os::subsystem_of ( player ) == SUBSYSTEM_CONSOLE, "and is a program for a terminal" );

		os::spawn_settings settings;
		os::process child;

		settings.program = player;
		settings.folder = root;
		settings.arguments.push ( stock::text ( "--port" ) );
		settings.arguments.push ( stock::text ( "0" ) );
		settings.arguments.push ( stock::text ( "--ticks" ) );
		settings.arguments.push ( stock::text ( "32" ) );
		settings.arguments.push ( stock::text ( "--level" ) );
		settings.arguments.push ( stock::text ( "yard" ) );
		settings.arguments.push ( stock::text ( "--record" ) );
		settings.arguments.push ( stock::path_join ( root, "match.replay" ) );

		bool ran = child.start ( settings ) && child.wait ( BUILD_WAIT ) && child.exit_code ( ) == 0;
		stock::text said = child.output_text ( );

		report.expect ( ran && said.find ( "serving Mover on 127.0.0.1:" ) >= 0 && said.find ( "at 128.00 ticks a second" ) >= 0 && said.find ( ", level yard" ) >= 0 && said.find ( "stopped after 32 ticks" ) >= 0, ran ? said.get ( ) : "it serves the game when it is run" );
		child.close ( );

		world::world_replay tape;

		report.expect ( play::recording_load ( stock::path_join ( root, "match.replay" ), tape, why ) && world::reel_count ( tape.reels [ 0 ] ) == 32 && world::reel_tick ( tape.reels [ 0 ], 31 ) == 32, why.empty ( ) ? "and --record keeps each of its ticks in a file the editor plays" : why.get ( ) );
		ran = child.start ( settings ) && child.wait ( BUILD_WAIT );
		said = child.error_text ( );
		report.expect ( ran && child.exit_code ( ) == 1 && said.find ( "never replaces another" ) >= 0, said.get ( ) );
		child.close ( );
		settings.arguments.clear ( );
		settings.arguments.push ( stock::text ( "--repeat" ) );
		settings.arguments.push ( stock::path_join ( root, "match.replay" ) );
		ran = child.start ( settings ) && child.wait ( BUILD_WAIT );
		said = child.output_text ( );
		report.expect ( ran && child.exit_code ( ) == 0 && said.find ( "came out the same again, all 32 ticks" ) >= 0, said.empty ( ) ? "and --repeat runs that match again" : said.get ( ) );
		child.close ( );

	}

	os::folder_remove_tree ( root );

}

void tests::ship_refuses_what_it_cannot_ship ( check& report ) {

	code::toolset tools;
	ship::ship_request asked;
	ship::ship_result made;
	stock::text root;

	if ( os::folder_temp_make ( "lathe-ship", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	os::program_path ( asked.program );
	asked.name = stock::text ( "Game" );
	asked.scene = stock::path_join ( root, "missing.scene" );
	asked.module = root;
	asked.out = stock::path_join ( root, "out" );
	report.expect ( !ship::ship_make ( asked, tools, made ) && made.problem.starts ( "there is no scene file" ), "a missing scene is named" );

	asked.name = stock::text ( "a/b" );
	report.expect ( !ship::ship_make ( asked, tools, made ) && made.problem.starts ( "a game's name must be a plain file name" ), "a name with a folder in it is refused" );

	asked.name = stock::text ( "Game" );
	build_write ( root, "level.scene", "lathe scene 1\n" );
	asked.scene = stock::path_join ( root, "level.scene" );
	asked.module = stock::path_join ( root, "nowhere" );
	report.expect ( !ship::ship_make ( asked, tools, made ) && made.problem.starts ( "there is no module folder" ), "a missing module folder is named" );
	report.expect ( !os::file_exists ( asked.out ), "and nothing is written" );
	os::folder_remove_tree ( root );

}

void tests::ship_takes_the_full_engine_when_it_matches ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-ship-engine", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	const char* folders [ ] = { "src", "build", "build/release", "build/release/windows", "build/full", "build/full/windows" };

	for ( const char* folder : folders )
		os::folder_create ( stock::path_join ( root, folder ) );

	stock::text light = stock::path_join ( root, "build/release/windows/lathe.exe" );
	stock::text full = stock::path_join ( root, "build/full/windows/lathe.exe" );

	build_write ( root, "src/one.cpp", "one" );
	os::clock_rest ( SHIP_TESTS_APART );
	build_write ( root, "build/release/windows/lathe.exe", "light" );

	ship::engine_choice alone = ship::engine_choose ( light, true );

	report.expect ( alone.program == light && alone.lighter.find ( "there is no Full build" ) >= 0, "without a Full build the engine at hand ships, and says so" );
	report.expect ( ship::engine_choose ( light, false ).lighter.empty ( ), "a fully optimized program ships itself" );
	build_write ( root, "build/full/windows/lathe.exe", "full" );

	ship::engine_choice both = ship::engine_choose ( light, true );

	report.expect ( stock::path_normalize ( both.program ) == stock::path_normalize ( full ) && both.lighter.empty ( ), "a Full build made from the same sources ships" );
	os::clock_rest ( SHIP_TESTS_APART );
	build_write ( root, "src/one.cpp", "two" );
	report.expect ( ship::engine_choose ( light, true ).lighter.empty ( ), "a source changed after both builds changes nothing" );
	os::clock_rest ( SHIP_TESTS_APART );
	build_write ( root, "build/release/windows/lathe.exe", "newer" );

	ship::engine_choice older = ship::engine_choose ( light, true );

	report.expect ( older.program == light && older.lighter.find ( "older than its sources" ) >= 0, "a Full build that lacks a change the running program has stays behind" );
	os::folder_remove_tree ( root );

}

void tests::ship_takes_what_the_game_uses ( check& report ) {

	stock::text root;
	ship::ship_request asked;
	ship::ship_result made;
	const char* folders [ ] = { "module", "tools", "art", "models", "sounds", "music", "machines" };
	const char* plain [ ] = { "art/hero.png", "art/spark.png", "art/old.png", "models/box one.bin", "models/walks.glb", "sounds/coin.wav", "sounds/old.wav", "music/theme.ogg" };
	const char* wanted [ ] = { "art/hero.png", "art/spark.png", "models/box.gltf", "models/box one.bin", "models/box.body", "models/walks.glb", "sounds/coin.wav", "sounds/old.wav", "music/theme.ogg", "machines/hero.machine", "models/fall.ragdoll" };

	if ( !report.expect ( os::folder_temp_make ( "lathe-ship-uses", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	for ( const char* folder : folders )
		os::folder_create ( stock::path_join ( root, folder ) );

	for ( const char* one : plain )
		build_write ( root, one, "bytes" );

	build_write ( root, "module/rules.cpp", "void pick ( ) { play ( \"coin\" ); music ( \"music/theme.ogg\" ); show ( \"art/spark.png\" ); show ( \"art/gone.png\" ); }\n" );
	build_write ( root, "tools/other.cpp", "void other ( ) { play ( \"old\" ); show ( \"art/old.png\" ); }\n" );
	build_write ( root, "models/box.gltf", "{\"buffers\":[{\"uri\":\"box%20one.bin\"}]}" );
	build_write ( root, "models/box.body", "{\"borrow\":[\"models/walks.glb\"]}" );
	build_write ( root, "models/fall.ragdoll", "{}" );
	build_write ( root, "machines/hero.machine", "{}" );
	asked.name = stock::text ( "Uses" );
	asked.content = root;
	asked.module = stock::path_join ( root, "module" );

	stock::text scene ( "lathe scene 1\n@1 entity\n@1 name.value \"Ready... go\"\n@1 sprite_2d.picture \"art/hero.png\"\n@2 entity\n@2 model_3d.path \"models/box.gltf\"\n@2 animator_3d.machine \"machines/hero.machine\"\n@2 ragdoll_3d.description \"models/fall.ragdoll\"\n" );
	bool fine = ship::ship_files ( asked, scene, made );

	report.expect ( fine, made.problem.empty ( ) ? "everything the scene and the code name is found" : made.problem.get ( ) );

	for ( const char* one : wanted )
		report.expect ( made.packed_keys.has ( content::billet_key ( stock::text ( one ) ) ), one );

	report.expect ( made.packed.count ( ) == static_cast < int32_t > ( sizeof ( wanted ) / sizeof ( wanted [ 0 ] ) ), "each once with every sound, and no picture that only code outside the module names" );
	os::folder_remove_tree ( root );

}

void tests::ship_takes_materials_whole ( check& report ) {

	stock::text root;
	const char* folders [ ] = { "module", "materials", "materials/pictures", "pictures", "shaders", "graphs" };
	const char* plain [ ] = { "pictures/dents.png", "pictures/mask.png", "pictures/specks.png", "pictures/wear.png", "pictures/old.png", "materials/pictures/brick.png" };
	const char* wanted [ ] = { "materials/wall.material", "materials/base.material", "materials/moss.material", "pictures/brick.png", "pictures/dents.png", "pictures/mask.png", "pictures/specks.png", "pictures/wear.png", "shaders/damp.shade", "shaders/noise.shade", "graphs/moss.wires", "graphs/half.wires" };

	if ( !report.expect ( os::folder_temp_make ( "lathe-ship-materials", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	for ( const char* folder : folders )
		os::folder_create ( stock::path_join ( root, folder ) );

	for ( const char* one : plain )
		build_write ( root, one, "bytes" );

	report.expect ( assets_png ( stock::path_join ( root, "pictures/brick.png" ), 8, 8, 200 ), "a picture is written" );
	build_write ( root, "materials/wall.material", "lathe material 1\nfrom \"materials/base.material\"\nbumps \"pictures/dents.png\"\nlayer1 \"materials/moss.material\"\nlayers \"pictures/mask.png\"\ncode \"shaders/damp.shade\"\nset speckle_data \"pictures/specks.png\"\n" );
	build_write ( root, "materials/base.material", "lathe material 1\npicture \"pictures/brick.png\"\nrough 0.9\n" );
	build_write ( root, "materials/moss.material", "lathe material 1\ncolor 0.2 0.4 0.1 1.0\ncode \"graphs/moss.wires\"\n" );
	build_write ( root, "materials/old.material", "lathe material 1\npicture \"pictures/old.png\"\n" );
	build_write ( root, "shaders/damp.shade", "import \"shaders/noise.shade\";\n" );
	build_write ( root, "shaders/noise.shade", "float specks ( float2 at ) { return at.x; }\n" );
	build_write ( root, "graphs/moss.wires", "lathe wires 1\n@1 surface 600.0 0.0\n@1 rough from @2\n@2 part 300.0 0.0\n@2 file \"graphs/half.wires\"\n@3 data 0.0 0.0\n@3 name \"wear\"\n@3 picture \"pictures/wear.png\"\n" );
	build_write ( root, "graphs/half.wires", "lathe wires 1\n@1 output 0.0 0.0\n@1 name \"half\"\n@1 value 0.5\n" );

	for ( int32_t coded = 0; coded < 2; coded++ ) {

		ship::ship_request asked;
		ship::ship_result made;
		stock::text scene ( coded ? "lathe scene 1\n@1 entity\n" : "lathe scene 1\n@1 entity\n@1 material_3d.file \"materials/wall.material\"\n" );
		int32_t packed = 0;

		build_write ( root, "module/rules.cpp", coded ? "void paint ( ) { look ( \"materials/wall.material\" ); }\n" : "void paint ( ) { }\n" );
		asked.name = stock::text ( "Walls" );
		asked.content = root;
		asked.module = stock::path_join ( root, "module" );
		asked.pictures = graphics::pack_care::QUICK;

		bool fine = ship::ship_files ( asked, scene, made );

		report.expect ( fine, made.problem.empty ( ) ? ( coded ? "a material only the code names" : "a material the scene names" ) : made.problem.get ( ) );

		for ( const char* one : wanted )
			report.expect ( made.packed_keys.has ( content::billet_key ( stock::text ( one ) ) ), one );


		for ( const content::billet_source& one : made.packed )
			packed += one.path.starts ( PACKS_SHIPPED "/" ) ? 1 : 0;

		report.same ( made.packed.count ( ) - packed, static_cast < int32_t > ( sizeof ( wanted ) / sizeof ( wanted [ 0 ] ) ), "ships with its parent, layer, pictures and code, and nothing else" );
		report.same ( packed, 1, "the one real picture goes in packed too" );

	}

	os::folder_remove_tree ( root );

}

void tests::ship_packs_and_patches ( check& report ) {

	stock::text root;
	stock::text why;
	ship::ship_request asked;
	ship::ship_result first;
	ship::ship_result second;
	ship::ship_result lost;
	stock::list < uint8_t > read;

	if ( !report.expect ( os::folder_temp_make ( "lathe-ship-pack", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text game = stock::path_join ( root, "game" );
	stock::text old = stock::path_join ( root, "1.0" );
	stock::text fresh = stock::path_join ( root, "1.1" );
	stock::text hero = stock::path_join ( fresh, "hero.png" );

	os::folder_create ( game );
	os::folder_create ( old );
	os::folder_create ( fresh );
	os::folder_create ( stock::path_join ( fresh, PLAYER_EXTRA ) );
	build_write ( game, "hero.png", "a hero" );
	build_write ( game, "coin.png", "a coin" );
	asked.name = stock::text ( "Mover" );
	asked.content = game;
	asked.out = old;

	const char* scene = "lathe scene 1\n@1 entity\n@1 sprite_2d.picture \"hero.png\"\n@2 entity\n@2 sprite_2d.picture \"coin.png\"\n";
	stock::text named ( scene );

	report.expect ( ship::ship_files ( asked, named, first ) && ship::ship_pack ( asked, first ) && first.packed.count ( ) == 2 && first.files.count ( ) == 1, first.problem.empty ( ) ? "two pictures go into one pack" : first.problem.get ( ) );
	build_write ( game, "hero.png", "a taller hero" );
	asked.out = fresh;
	asked.since = old;
	report.expect ( ship::ship_files ( asked, named, second ) && ship::ship_pack ( asked, second ) && second.pack.changed == 1 && second.files.count ( ) == 2, second.problem.empty ( ) ? "a ship since the last one holds the old pack and a patch with the one picture that changed" : second.problem.get ( ) );
	report.expect ( ship::player_mount ( fresh, asked.name, why ) && content::mounting_load ( hero, read ) == os::file_error::NONE && read.count ( ) == 13 && content::mounting_exists ( stock::path_join ( fresh, "coin.png" ) ), "the player reads the patched picture and the other from below" );
	content::mounting_drop ( fresh );

	stock::list < content::billet_source > extra;
	content::billet_source more;
	content::billet_report made;

	more.path = stock::text ( "hat.png" );
	more.file = stock::path_join ( game, "coin.png" );
	extra.push ( more );
	content::billet_write ( stock::path_join ( stock::path_join ( fresh, PLAYER_EXTRA ), "hats.billet" ), extra, nullptr, made, why );
	report.expect ( ship::player_mount ( fresh, asked.name, why ) && ship::player_extra ( fresh, why ) && content::mounting_exists ( stock::path_join ( fresh, "hat.png" ) ) && content::mounting_exists ( hero ), "a pack put into the extra folder adds its files" );
	content::mounting_drop ( fresh );

	ship::ship_result whole;

	asked.since = stock::text ( );
	report.expect ( ship::ship_files ( asked, named, whole ) && ship::ship_pack ( asked, whole ) && !os::file_exists ( ship::player_pack ( fresh, asked.name, 1 ) ) && ship::player_mount ( fresh, asked.name, why ), "shipping the whole game there again takes the old patch away" );
	content::mounting_drop ( fresh );
	asked.since = game;
	report.expect ( ship::ship_files ( asked, named, lost ) && !ship::ship_pack ( asked, lost ) && lost.problem.starts ( "there is no pack to patch" ), "a patch needs the pack it is for" );
	os::folder_remove_tree ( root );

}

void tests::ship_stamps_an_icon_into_a_program ( check& report ) {

	stock::text self;
	stock::list < uint8_t > program;
	stock::list < ship::stamp_image > images;
	stock::text why;
	const int32_t sizes [ 3 ] = { 16, 32, 256 };

	if ( os::system_now ( ) != os::system_kind::WINDOWS ) {

		report.skip ( "icons are stamped into Windows programs, and this program is not one" );

		return;

	}

	if ( !report.expect ( os::program_path ( self ) == os::file_error::NONE && os::file_load ( self, program ) == os::file_error::NONE, "the running program can be read" ) )
		return;

	for ( int32_t i = 0; i < 3; i++ ) {

		ship::stamp_image one;

		one.size = sizes [ i ];
		workshop::emblem_pixels ( sizes [ i ], one.pixels );
		images.push ( stock::move ( one ) );

	}

	report.expect ( ( images [ 1 ].pixels [ 0 ] >> 24 ) == 0 && ( images [ 1 ].pixels [ 16 * 32 + 16 ] >> 24 ) == 255 && ( images [ 1 ].pixels [ 16 * 32 + 3 ] & 0xFFu ) > 200, "the mark is clear in its rounded corners, solid inside and white on the gear's teeth" );

	ship::pe_layout before;

	ship::stamping_layout ( program, before );

	uint32_t last = before.table + ( before.sections - 1 ) * STAMPING_SECTION_BYTES;
	bool already = before.sections > 0 && stock::bytes_compare ( program.data ( ) + last, STAMPING_SECTION, 6 ) == 0;
	bool stamped = ship::stamping_icon ( program, images, why );
	ship::pe_layout after;
	stock::list < ship::resource_leaf > leaves;
	int32_t icons = 0;
	int32_t groups = 0;

	report.expect ( stamped && ship::stamping_layout ( program, after ) && after.sections == before.sections + ( already ? 0 : 1 ) && ship::stamping_read ( program, after, leaves ), why.empty ( ) ? "stamping adds one resource section, or replaces its own, that the program's own reader finds" : why.get ( ) );

	for ( const ship::resource_leaf& one : leaves ) {

		icons += one.type == STAMPING_RT_ICON ? 1 : 0;
		groups += one.type == STAMPING_RT_GROUP_ICON ? 1 : 0;

	}

	report.expect ( icons == 3 && groups == 1 && leaves.count ( ) >= 4, "with an icon picture for each size and one group naming them" );

	const ship::resource_leaf* group = nullptr;

	for ( const ship::resource_leaf& one : leaves )
		if ( one.type == STAMPING_RT_GROUP_ICON )
			group = &one;

	report.expect ( group && group->data.count ( ) == 6 + 14 * 3 && group->data [ 6 + 28 ] == 0 && group->data [ 6 ] == 16, "the group lists 16, 32 and 256, with 256 written as 0" );

	int32_t size = program.count ( );

	report.expect ( ship::stamping_icon ( program, images, why ) && ship::stamping_layout ( program, after ) && after.sections == before.sections + ( already ? 0 : 1 ) && program.count ( ) == size, "stamping again replaces its own section instead of adding one" );

	stock::list < uint8_t > junk;

	junk.fill ( 512, 7 );
	report.expect ( !ship::stamping_icon ( junk, images, why ) && why.find ( "not a 64-bit Windows program" ) >= 0, "a file that is not a program is refused" );

}

void tests::ship_places_patterns_as_it_runs ( check& report ) {

	code::toolset tools;
	ship::ship_request asked;
	stock::text root;

	if ( !driver_prepare ( "ship_places_patterns_as_it_runs", tools, asked.sdk, root ) )
		return;

	stock::text module = stock::path_join ( root, "module" );
	const char* code =
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( tick )]]\n"
		"void drop ( const lathe::tick& now, lathe::commands make ) {\n"
		"\tif ( now.number == 3 ) {\n"
		"\t\tmake.place ( \"patterns/crate.pattern\", lathe::vector3d { 5.0, 1.0, 2.0 } );\n"
		"\t\tmake.place ( \"patterns/crate.pattern\", lathe::vector3d { 8.0, 1.0, 2.0 }, lathe::quaternion { 0.0f, 1.0f, 0.0f, 0.0f } );\n"
		"\t\tmake.place ( \"patterns/crate.pattern\" );\n"
		"\t\tmake.place ( \"patterns/barrel.pattern\" );\n"
		"\t}\n"
		"}\n"
		"}\n";

	os::folder_create ( module );
	os::folder_create ( stock::path_join ( root, "patterns" ) );
	build_write ( module, "game.h", driver_header ( ) );
	build_write ( module, "game.cpp", code );
	build_write ( root, "patterns/crate.pattern", "lathe scene 1\n@7 entity\n@7 position.value 1.0 0.0 0.0\n@7 rotation.value 0 0 0 1\n@8 entity\n@8 position.value 0.0 1.0 0.0\n@8 parent.entity @7\n@8 parent.order 0\n" );
	build_write ( root, "level.scene", "lathe scene 1\n@7 entity\n@7 position.value 0.0 0.0 0.0\n" );
	os::program_path ( asked.program );
	asked.name = stock::text ( "Drops" );
	asked.scene = stock::path_join ( root, "level.scene" );
	asked.module = module;
	asked.content = root;
	asked.out = stock::path_join ( root, "Drops" );
	asked.build = stock::path_join ( root, "objects" );

	ship::ship_result made;

	if ( !report.expect ( ship::ship_make ( asked, tools, made ), made.problem.get ( ) ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	{

		ship::player_state played;
		stock::text why;

		if ( report.expect ( ship::player_open ( played, made.game, why ), why.empty ( ) ? "the shipped game opens" : why.get ( ) ) ) {

			ship::player_ticks ( played, BUNDLE_CHECK_TICKS, nullptr );

			const world::world& in = *played.play.in;
			bool found [ 3 ] = { };
			int32_t children = 0;

			for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

				world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );
				lathe::position at;
				lathe::rotation turned;

				if ( !one.valid ( ) || !world::world_has ( in, one, in.types.position ) )
					continue;

				children += world::hierarchy_parent ( in, one ).valid ( );
				world::cells_read ( in, one, in.types.position, at );
				world::cells_read ( in, one, in.types.rotation, turned );
				found [ 0 ] = found [ 0 ] || at.value.x == 5.0;
				found [ 1 ] = found [ 1 ] || ( at.value.x == 8.0 && turned.value.y == 1.0f );
				found [ 2 ] = found [ 2 ] || at.value.x == 1.0;

			}

			report.expect ( world::world_count ( in ) == 7 && children == 3, "game code places whole patterns from the pack, and an unknown one makes nothing" );
			report.expect ( found [ 0 ] && found [ 1 ] && found [ 2 ], "at a place, turned, or where the pattern itself stands" );
			report.expect ( ship::player_hash ( played ) == made.hash, "and the world ends the same as when it was shipped" );

		}

	}

	os::folder_remove_tree ( root );

}

void tests::ship_opens_other_scenes ( check& report ) {

	code::toolset tools;
	ship::ship_request asked;
	stock::text root;

	if ( !driver_prepare ( "ship_opens_other_scenes", tools, asked.sdk, root ) )
		return;

	stock::text module = stock::path_join ( root, "module" );
	const char* code =
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( tick )]]\n"
		"void travel ( const lathe::tick& now, lathe::commands make ) {\n"
		"\tif ( now.number == 3 && !make.open_scene ( \"scenes/attic.scene\" ) && make.open_scene ( \"scenes/cave.scene\" ) )\n"
		"\t\tmake.create < lathe::position > ( );\n"
		"}\n"
		"}\n";

	os::folder_create ( module );
	os::folder_create ( stock::path_join ( root, "scenes" ) );
	build_write ( module, "game.h", driver_header ( ) );
	build_write ( module, "game.cpp", code );
	build_write ( root, "scenes/cave.scene", "lathe scene 1\n@21 entity\n@21 position.value 7.0 0.0 0.0\n" );
	build_write ( root, "level.scene", "lathe scene 1\n@7 entity\n@7 position.value 5.0 0.0 0.0\n@7 stays\n@8 entity\n@8 position.value 6.0 0.0 0.0\n" );
	os::program_path ( asked.program );
	asked.name = stock::text ( "Travels" );
	asked.scene = stock::path_join ( root, "level.scene" );
	asked.module = module;
	asked.content = root;
	asked.out = stock::path_join ( root, "Travels" );
	asked.build = stock::path_join ( root, "objects" );

	ship::ship_result made;

	if ( report.expect ( ship::ship_make ( asked, tools, made ), made.problem.get ( ) ) ) {

		ship::player_state played;
		stock::text why;

		if ( report.expect ( ship::player_open ( played, made.game, why ), why.empty ( ) ? "the shipped game opens" : why.get ( ) ) ) {

			ship::player_ticks ( played, BUNDLE_CHECK_TICKS, nullptr );

			const world::world& in = *played.play.in;

			report.expect ( world::scenes_find ( in, 7 ).valid ( ) && !world::scenes_find ( in, 8 ).valid ( ) && world::scenes_find ( in, 21 ).valid ( ), "game code opens another scene from the pack, and what stays comes along" );
			report.expect ( world::world_count ( in ) == 3, "what the system makes after it belongs to the new scene, and a scene that is not there opens nothing" );
			report.expect ( ship::player_hash ( played ) == made.hash, "and the world ends the same as when it was shipped" );

		}

	}

	os::folder_remove_tree ( root );

}

void tests::ship_games_save_and_go_on ( check& report ) {

	code::toolset tools;
	ship::ship_request asked;
	stock::text root;

	if ( !driver_prepare ( "ship_games_save_and_go_on", tools, asked.sdk, root ) )
		return;

	stock::text module = stock::path_join ( root, "module" );
	const char* code =
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( tick )]]\n"
		"void drift ( lathe::query < lathe::position > all ) {\n"
		"\tfor ( auto [ at ] : all )\n"
		"\t\tat.value.x += 0.1;\n"
		"}\n"
		"[[lathe::system ( frame )]]\n"
		"void menu ( const lathe::tick& now, lathe::saves kept ) {\n"
		"\tif ( now.number == 10 && !kept.has ( \"one\" ) )\n"
		"\t\tkept.keep ( \"one\", \"Ten\" );\n"
		"\tif ( now.number == 30 && kept.count ( ) == 1 && kept.look ( 0 ).tick > 0 )\n"
		"\t\tkept.open ( \"one\" );\n"
		"}\n"
		"}\n";

	os::folder_create ( module );
	build_write ( module, "game.h", driver_header ( ) );
	build_write ( module, "game.cpp", code );
	build_write ( root, "level.scene", "lathe scene 1\n@7 entity\n@7 position.value 5.0 0.0 0.0\n" );
	os::program_path ( asked.program );
	asked.name = stock::text ( "Drifts" );
	asked.scene = stock::path_join ( root, "level.scene" );
	asked.module = module;
	asked.content = root;
	asked.out = stock::path_join ( root, "Drifts" );
	asked.build = stock::path_join ( root, "objects" );

	ship::ship_result made;

	if ( report.expect ( ship::ship_make ( asked, tools, made ), made.problem.get ( ) ) ) {

		ship::player_state played;
		stock::text why;
		uint64_t twelve = 0;

		if ( report.expect ( ship::player_open ( played, made.game, why ), why.empty ( ) ? "the shipped game opens" : why.get ( ) ) ) {

			report.expect ( played.play.storing.folder.empty ( ), "a game opened without a player has no place for saves" );
			played.play.storing.folder = stock::path_join ( root, "saves" );
			played.play.storing.game = played.game.name;

			for ( int32_t i = 0; i < 30; i++ ) {

				ship::player_ticks ( played, 1, nullptr );
				world::schedule_run_phase ( played.play.plan, *played.play.in, world::phase::FRAME, nullptr );

				if ( played.play.ticks == 12 )
					twelve = ship::player_hash ( played );

			}

			report.expect ( played.play.ticks == 30 && os::file_exists ( play::slots_file ( played.play.storing.folder, "one" ) ), "its own code saves at tick 10" );
			ship::player_ticks ( played, 1, nullptr );
			report.expect ( played.play.ticks == 11, "and goes back to the save at tick 30" );
			ship::player_ticks ( played, 1, nullptr );
			report.expect ( twelve != 0 && ship::player_hash ( played ) == twelve, "the ticks after it are the same as the first time" );

		}

	}

	os::folder_remove_tree ( root );

}
void tests::ship_tests ( suite& into ) {

	into.add ( "ship_games_save_and_go_on", ship_games_save_and_go_on );
	into.add ( "ship_stamps_an_icon_into_a_program", ship_stamps_an_icon_into_a_program );
	into.add ( "ship_manifests_read_back", ship_manifests_read_back );
	into.add ( "ship_manifests_refuse_mistakes", ship_manifests_refuse_mistakes );
	into.add ( "ship_games_start_on_the_full_screen", ship_games_start_on_the_full_screen );
	into.add ( "ship_bundles_run_on_their_own", ship_bundles_run_on_their_own );
	into.add ( "ship_makes_a_server_without_pictures_or_sounds", ship_makes_a_server_without_pictures_or_sounds );
	into.add ( "ship_takes_the_full_engine_when_it_matches", ship_takes_the_full_engine_when_it_matches );
	into.add ( "ship_takes_what_the_game_uses", ship_takes_what_the_game_uses );
	into.add ( "ship_takes_materials_whole", ship_takes_materials_whole );
	into.add ( "ship_places_patterns_as_it_runs", ship_places_patterns_as_it_runs );
	into.add ( "ship_opens_other_scenes", ship_opens_other_scenes );
	into.add ( "ship_packs_and_patches", ship_packs_and_patches );
	into.add ( "ship_refuses_what_it_cannot_ship", ship_refuses_what_it_cannot_ship );

}