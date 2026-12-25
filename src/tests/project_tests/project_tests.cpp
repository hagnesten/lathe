#include "tests/project_tests/project_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/actions/actions.h"
#include "workshop/shell/shell.h"
#include "ship/player/player.h"
#include "ship/bundle/bundle.h"
#include "workshop/starter/starter.h"
#include "workshop/kits/kits.h"
#include "workshop/leaping/leaping.h"
#include "workshop/motoring/motoring.h"
#include "workshop/roaming/roaming.h"
#include "workshop/strolling/strolling.h"
#include "workshop/trailing/trailing.h"
#include "world/cells/cells.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "workshop/hub/hub.h"
#include "os/time/clock/clock.h"
#include "stock/calendar/dates/dates.h"
#include "stock/memory/bytes/bytes.h"
#include "world/scenes/scenes.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/machine/machine.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::project_reads_and_resolves_paths ( check& report ) {

	workshop::project made;
	workshop::project back;
	stock::lines_writer out;
	stock::text why;

	made.name = stock::text ( "Ember" );
	made.scene = stock::text ( "levels/first.scene" );
	made.module = stock::text ( "../module" );
	made.actions = stock::text ( "keys.actions" );
	made.width = 1920;
	made.height = 1080;
	workshop::project_write ( made, out );

	bool read = workshop::project_read ( out.out.get ( ), out.out.size ( ), back, why );

	report.expect ( read, why.get ( ) );
	report.same ( back.name, made.name.get ( ), "a project reads back its name" );
	report.same ( back.scene, made.scene.get ( ), "its first scene" );
	report.same ( back.module, made.module.get ( ), "its game code" );
	report.same ( back.actions, made.actions.get ( ), "its controls" );
	report.expect ( back.width == 1920 && back.height == 1080, "and its window" );

	back.folder = stock::text ( "C:/games/ember/project" );
	report.expect ( workshop::project_path ( back, back.scene ) == "C:/games/ember/project/levels/first.scene", "paths are taken from the project's own folder" );
	report.expect ( workshop::project_path ( back, stock::text ( "D:/shared/sounds" ) ) == "D:/shared/sounds" && workshop::project_path ( back, stock::text ( ) ).empty ( ), "an absolute path stays as it is, and an empty one stays empty" );

	stock::text samples;

	if ( driver_samples ( samples ) )
		report.expect ( workshop::project_open ( stock::path_join ( samples, "ember/project/ember.lathe" ), back, why ) && back.name == "Ember" && os::file_is_folder ( workshop::project_path ( back, back.module ) ) && os::file_exists ( workshop::project_path ( back, back.actions ) ), why.empty ( ) ? "Ember's project opens and names its module folder and action file" : why.get ( ) );

}

void tests::project_texts_are_written_and_read_back ( check& report ) {

	workshop::project made;
	workshop::project back;
	stock::lines_writer out;
	stock::text why;

	for ( const workshop::project_text& one : workshop::project_texts )
		made.*one.value = stock::text ( one.field );

	made.console = stock::text ( "F1" );
	workshop::project_write ( made, out );

	if ( !report.expect ( workshop::project_read ( out.out.get ( ), out.out.size ( ), back, why ), why.get ( ) ) )
		return;

	for ( const workshop::project_text& one : workshop::project_texts )
		report.expect ( back.*one.value == made.*one.value && workshop::project_text_of ( stock::text ( one.field ) ) == &one, one.field );

	report.expect ( !workshop::project_text_of ( stock::text ( "width" ) ), "a number is not one of the texts" );

}

void tests::project_refuses_mistakes ( check& report ) {

	workshop::project back;
	stock::text why;
	const char* game = "lathe game 1\nscene \"a.scene\"\nmodule \"game.dll\"\n";
	const char* nameless = "lathe project 1\nscene \"a.scene\"\nmodule \"m\"\n";
	const char* foldered = "lathe project 1\nname \"a/b\"\nscene \"a.scene\"\nmodule \"m\"\n";
	const char* wide = "lathe project 1\nname \"A\"\nscene \"a.scene\"\nmodule \"m\"\nwindow 99999 10\n";

	report.expect ( !workshop::project_read ( game, stock::length ( game ), back, why ) && why == "line 1: not a Lathe project", "a shipped game is not a project" );
	report.expect ( !workshop::project_read ( nameless, stock::length ( nameless ), back, why ) && why == "a project names its game, its scene and its module", "a project without a name is refused" );
	report.expect ( !workshop::project_read ( foldered, stock::length ( foldered ), back, why ) && why.starts ( "line 2:" ), "a name that would make a folder is refused" );
	report.expect ( !workshop::project_read ( wide, stock::length ( wide ), back, why ) && why.starts ( "line 5:" ), "a window out of range is refused" );
	const char* wrong [ ] = { "language \"\"", "players 0", "players 5", "players many", "compiler gcc", "compiler lathe clang", "window 640", "colour \"red\"", "console \"Banana\"" };

	for ( const char* line : wrong ) {

		stock::writer whole;

		whole.add ( "lathe project 1\nname \"A\"\nscene \"a.scene\"\nmodule \"m\"\n" ).add ( line ).letter ( '\n' );
		report.expect ( !workshop::project_read ( whole.get ( ), whole.size ( ), back, why ) && why.starts ( "line 5: expected name" ), line );

	}

	report.expect ( !workshop::project_open ( stock::text ( "no such folder/none.lathe" ), back, why ) && why.starts ( "cannot read the project" ), "a missing project file is named" );

}

void tests::project_ships_from_the_editor ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;

	if ( !driver_prepare ( "project_ships_from_the_editor", tools, sdk, root ) )
		return;

	stock::text module = stock::path_join ( root, "module" );
	workshop::project opened;
	stock::text why;

	os::folder_create ( module );
	build_write ( module, "game.h", driver_header ( ) );
	build_write ( module, "game.cpp", driver_code ( false ) );
	build_write ( root, "bench.lathe", "lathe project 1\nname \"Bench\"\nscene \"bench.scene\"\nmodule \"module\"\nwindow 640 360\n" );

	if ( !report.expect ( workshop::project_open ( stock::path_join ( root, "bench.lathe" ), opened, why ), why.get ( ) ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	uint64_t one = 0;
	stock::text shipped;

	{

		journal_bench bench;
		workshop::action_registry registry;
		workshop::action_context at;
		workshop::shell made;
		stock::list < uint8_t > bytes;
		fonts::face font;

		journal_bench_start ( bench );
		workshop::actions_builtin ( registry );
		at.doc = &bench.doc;
		fonts::pixel_font_open ( bytes, font );
		one = workshop::journal_create ( bench.doc );
		workshop::journal_set ( bench.doc, one, "position.value", "3 0 0" );

		workshop::action_result refused = workshop::actions_command ( registry, at, "game_ship" );

		report.expect ( !refused.fine && refused.message == "this needs an open project; start the editor with --project", "shipping without a project says what is missing" );

		workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
		shell_frame_at ( made, nullptr, false );
		report.expect ( shell_node ( made, gui::node_kind::BUTTON, "Ship" ) == nullptr, "and the editor offers no Ship button then" );

		at.game = &opened;
		shell_frame_at ( made, nullptr, false );
		shell_click ( made, gui::node_kind::BUTTON, "Ship" );
		report.expect ( made.status.starts ( "shipped Bench to " ), made.status.get ( ) );
		shipped = stock::path_join ( stock::path_join ( stock::path_parent ( stock::path_parent ( sdk ) ), "build/ship/Bench" ), "Bench.game" );
		shell_frame_at ( made, nullptr, false );

		int64_t counted = 0;

		for ( int64_t size : made.shipped.sizes )
			counted += size;

		stock::writer seen;

		seen.add ( made.shipped.folder ).letter ( ' ' ).number ( made.shipped.files.count ( ) ).letter ( ' ' ).add ( stock::path_parent ( shipped ) );
	report.expect ( made.shipped.made && made.shipped.fine && made.shipped.folder == stock::path_parent ( shipped ), seen.get ( ) );
	report.expect ( made.shipped.files.count ( ) == 3 && made.shipped.total == counted && made.shipped.total > 0, "the report counts the three files and their size" );
	report.expect ( made.shipped.seconds > 0.0 && made.shipped.hash != 0, "and says how long it took and what the check run came to" );
		report.expect ( workshop::dock_is_shown ( made.layout, static_cast < int32_t > ( workshop::dock_view::SHIP ) ) && shell_node ( made, gui::node_kind::TEXT, stock::writer ( ).add ( "Bench" ).add ( os::program_suffix ( ) ).take ( ).get ( ) ) && shell_node ( made, gui::node_kind::TEXT, "Shipped" ) && shell_node ( made, gui::node_kind::TEXT, "Total" ), "the Ship button shows the Ship view with the report" );
		report.expect ( made.weighed.places.count ( ) == 1 && made.weighed.now.steps.count ( ) == 5 && made.weighed.now.total == made.shipped.total, "and what it holds" );

		made.ship_folder = stock::path_join ( root, "view" );
		shell_frame_at ( made, nullptr, false );

		gui::node own;

		for ( const gui::node& one : made.ui.nodes )
			if ( one.kind == gui::node_kind::BUTTON && one.words == "Ship" )
				own = one;

		shell_frame_at ( made, &own, false );
		shell_frame_at ( made, &own, true );
		shell_frame_at ( made, &own, false );
		report.expect ( made.shipped.fine && made.shipped.folder == made.ship_folder && os::file_exists ( stock::path_join ( made.ship_folder, "Bench.game" ) ), "the view's own Ship ships to the folder written in it" );

		gui::node first;
		gui::node second;
		gui::node third;

		for ( const gui::node& each : made.ui.nodes )
			if ( each.kind == gui::node_kind::BUTTON && each.words == "Browse..." )
				( first.words.empty ( ) ? first : second.words.empty ( ) ? second : third ) = each;

		shell_frame_at ( made, &second, false );
		shell_frame_at ( made, &second, true );
		shell_frame_at ( made, &second, false );
		report.expect ( made.ship_browse_asked == workshop::ship_browse::SINCE, "the field for an earlier ship has a Browse button" );
		shell_frame_at ( made, &first, false );
		shell_frame_at ( made, &first, true );
		shell_frame_at ( made, &first, false );
		report.expect ( made.ship_browse_asked == workshop::ship_browse::FOLDER, "and so does the folder" );
		shell_frame_at ( made, &third, false );
		shell_frame_at ( made, &third, true );
		shell_frame_at ( made, &third, false );
		report.expect ( made.ship_browse_asked == workshop::ship_browse::PART, "and a new part" );
		made.ship_since = made.ship_folder;
		made.ship_folder = stock::path_join ( root, "patched" );
		shell_frame_at ( made, &own, false );
		shell_frame_at ( made, &own, true );
		shell_frame_at ( made, &own, false );
		report.expect ( !made.shipped.fine && made.status.starts ( "there is no pack to patch in " ) && made.status.ends ( "view" ), made.status.get ( ) );

		workshop::action_result to_folder = workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "game_ship out=\"" ).add ( stock::path_join ( root, "out" ) ).add ( "\"" ).get ( ) ).get ( ) );

		report.expect ( to_folder.fine && to_folder.value == stock::path_join ( stock::path_join ( root, "out" ), "Bench.game" ) && bench.doc.at == 2, "an out folder can be given, and shipping is not a step of the scene" );

	}

	{

		ship::player_state played;
		stock::text problem;
		bool started = ship::player_open ( played, stock::path_join ( stock::path_join ( root, "out" ), "Bench.game" ), problem ) && ship::player_ticks ( played, 1, nullptr );

		report.expect ( started && played.game.width == 640 && world::scenes_find ( *played.play.in, one ).valid ( ), problem.empty ( ) ? "the shipped game holds the scene as the editor had it, with the project's window" : problem.get ( ) );

	}

	stock::text objects = stock::path_join ( stock::path_parent ( stock::path_parent ( sdk ) ), "build/modules/Bench-ship" );

	if ( os::file_exists ( shipped ) )
		os::folder_remove_tree ( stock::path_parent ( shipped ) );

	if ( os::file_is_folder ( objects ) )
		os::folder_remove_tree ( objects );

	os::folder_remove_tree ( root );

}

void tests::project_starter_ships_and_plays ( check& report ) {

	code::toolset tools;
	ship::ship_request asked;
	stock::text root;
	stock::text path;
	stock::text why;

	if ( !driver_prepare ( "project_starter_ships_and_plays", tools, asked.sdk, root ) )
		return;

	report.expect ( !workshop::starter_make ( root, stock::text ( "a/b" ), path, why ) && why == "a project's name must be a plain file name", "a name with a folder in it is refused" );

	stock::text folder = stock::path_join ( root, "made here" );

	if ( !report.expect ( workshop::starter_make ( folder, stock::text ( "Kite" ), path, why ), why.get ( ) ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	report.expect ( !workshop::starter_make ( folder, stock::text ( "Kite" ), path, why ) && why.find ( "is already there" ) >= 0, "a project is never made over one that is there" );

	workshop::project game;

	report.expect ( workshop::project_open ( path, game, why ) && game.name == "Kite" && os::file_exists ( workshop::project_path ( game, game.actions ) ), why.empty ( ) ? "the starter is a project with its scene, code and action file" : why.get ( ) );

	os::program_path ( asked.program );
	asked.name = game.name;
	asked.scene = workshop::project_path ( game, game.scene );
	asked.module = workshop::project_path ( game, game.module );
	asked.actions = workshop::project_path ( game, game.actions );
	asked.out = stock::path_join ( root, "Kite" );
	asked.build = stock::path_join ( root, "objects" );

	ship::ship_result made;

	if ( !report.expect ( ship::ship_make ( asked, tools, made ), made.problem.get ( ) ) ) {

		stock::writer said;

		code::problems_write ( made.report, said );
		report.expect ( false, said.get ( ) );
		os::folder_remove_tree ( root );

		return;

	}

	{

		ship::player_state played;

		if ( report.expect ( ship::player_open ( played, made.game, why ), why.get ( ) ) ) {

			play::play_hold_action ( played.play, "move", 60, 1.0f, 0.0f, why );
			ship::player_ticks ( played, 61, nullptr );

			report.close ( project_starter_place ( played, 3, 0 ), 5.0, 0.1, "the starter builds, ships, and its player moves five units a second" );

		}

	}

	os::folder_remove_tree ( root );

}

bool tests::project_starter_open ( check& report, const workshop::starter_kit& kit, const char* test, stock::text& root, ship::player_state& played ) {

	code::toolset tools;
	ship::ship_request asked;
	ship::ship_result made;
	workshop::project game;
	stock::text path;
	stock::text why;

	if ( !driver_prepare ( test, tools, asked.sdk, root ) )
		return false;

	bool fine = report.expect ( workshop::starter_make ( root, stock::text ( "Start" ), path, why, &kit ) && workshop::project_open ( path, game, why ), why.empty ( ) ? "the starter is a project that opens" : why.get ( ) );

	if ( fine ) {

		os::program_path ( asked.program );
		asked.name = game.name;
		asked.scene = workshop::project_path ( game, game.scene );
		asked.module = workshop::project_path ( game, game.module );
		asked.actions = workshop::project_path ( game, game.actions );
		asked.out = stock::path_join ( root, "shipped" );
		asked.build = stock::path_join ( root, "objects" );

		if ( !ship::ship_make ( asked, tools, made ) ) {

			stock::writer said;

			said.add ( made.problem ).letter ( '\n' );
			code::problems_write ( made.report, said );
			fine = report.expect ( false, said.get ( ) );

		}

	}

	fine = fine && report.expect ( ship::player_open ( played, made.game, why ), why.empty ( ) ? "and ships as a game that opens" : why.get ( ) );

	if ( !fine )
		os::folder_remove_tree ( root );

	return fine;

}

double tests::project_starter_place ( const ship::player_state& played, uint64_t key, int32_t axis ) {

	const world::world& in = *played.play.in;
	world::entity one = world::scenes_find ( in, key );
	const uint8_t* cell = one.valid ( ) ? world::world_read ( in, one, world::world_has ( in, one, in.types.position_2d ) ? in.types.position_2d : in.types.position ) : nullptr;
	double found = -1000.0;

	if ( cell )
		stock::bytes_copy ( &found, cell + axis * 8, 8 );

	return found;

}

void tests::project_first_person_starter_walks_and_crouches ( check& report ) {

	stock::text root;
	stock::text why;

	{

		ship::player_state played;

		if ( !project_starter_open ( report, workshop::strolling_kit, "project_first_person_starter_walks_and_crouches", root, played ) )
			return;

		ship::player_ticks ( played, 10, nullptr );
		report.close ( project_starter_place ( played, 3, 1 ), 0.0, 0.01, "the player stands on the ground" );
		report.close ( project_starter_place ( played, 4, 1 ), 1.65, 0.001, "with its eyes at their height" );

		double began = project_starter_place ( played, 3, 2 );

		play::play_hold_action ( played.play, "move", 30, 0.0f, -1.0f, why );
		ship::player_ticks ( played, 30, nullptr );

		double walked = began - project_starter_place ( played, 3, 2 );

		report.expect ( walked > 1.9 && walked < 2.3, "half a second forward at 4.5 m/s goes about two meters" );
		ship::player_ticks ( played, 30, nullptr );
		began = project_starter_place ( played, 3, 2 );
		play::play_hold_action ( played.play, "move", 30, 0.0f, -1.0f, why );
		play::play_hold_action ( played.play, "sprint", 30, 1.0f, 0.0f, why );
		ship::player_ticks ( played, 30, nullptr );

		double ran = began - project_starter_place ( played, 3, 2 );

		report.expect ( ran > walked * 1.4, "and a sprint goes further in the same time" );
		play::play_hold_action ( played.play, "crouch", 60, 1.0f, 0.0f, why );
		ship::player_ticks ( played, 60, nullptr );
		report.close ( project_starter_place ( played, 4, 1 ), 1.05, 0.02, "crouching brings the eyes down" );
		ship::player_ticks ( played, 60, nullptr );
		report.close ( project_starter_place ( played, 4, 1 ), 1.65, 0.02, "and standing up brings them back" );
		play::play_hold_action ( played.play, "jump", 1, 1.0f, 0.0f, why );

		double highest = 0.0;

		for ( int32_t i = 0; i < 60; i++ ) {

			ship::player_ticks ( played, 1, nullptr );
			highest = stock::max ( highest, project_starter_place ( played, 3, 1 ) );

		}

		report.close ( highest, 1.0, 0.05, "a jump rises a meter" );
		report.close ( project_starter_place ( played, 3, 1 ), 0.0, 0.01, "and lands" );

	}

	os::folder_remove_tree ( root );

}

void tests::project_third_person_starter_keeps_its_camera_clear ( check& report ) {

	stock::text root;
	stock::text why;

	{

		ship::player_state played;

		if ( !project_starter_open ( report, workshop::trailing_kit, "project_third_person_starter_keeps_its_camera_clear", root, played ) )
			return;

		ship::player_ticks ( played, 30, nullptr );
		report.close ( project_starter_place ( played, 8, 2 ), 4.5, 0.01, "with nothing behind the player the camera stays at its full distance" );
		play::play_hold_action ( played.play, "move", 90, 1.0f, 0.0f, why );
		ship::player_ticks ( played, 90, nullptr );

		double across = project_starter_place ( played, 3, 0 );
		world::entity body = world::scenes_find ( *played.play.in, 4 );
		lathe::rotation turn;

		world::cells_read ( *played.play.in, body, played.play.in->types.rotation, turn );

		stock::vector3 facing = stock::rotate ( stock::quaternion { turn.value.x, turn.value.y, turn.value.z, turn.value.w }, stock::vector3 { 0.0f, 0.0f, -1.0f } );

		report.expect ( across > 3.5 && across < 4.6, "the player walks right until the wall stops it" );
		report.expect ( facing.x > 0.98f, "and its body faces the way it walks" );
		play::play_hold_action ( played.play, "look", 94, -1.0f, 0.0f, why );
		ship::player_ticks ( played, 94, nullptr );
		ship::player_ticks ( played, 30, nullptr );

		double pulled = project_starter_place ( played, 8, 2 );

		report.expect ( pulled > 0.05 && pulled < 1.5, stock::writer ( ).add ( "looking away from the wall brings the camera in front of it; it is " ).real ( pulled ).add ( " m away, turned by " ).real ( played.play.player.aim.x ).get ( ) );
		play::play_hold_action ( played.play, "look", 94, 1.0f, 0.0f, why );
		ship::player_ticks ( played, 94, nullptr );
		ship::player_ticks ( played, 120, nullptr );
		report.close ( project_starter_place ( played, 8, 2 ), 4.5, 0.05, "and it moves back out once there is room" );

	}

	os::folder_remove_tree ( root );

}

void tests::project_platformer_starter_jumps_higher_when_held ( check& report ) {

	stock::text root;
	stock::text why;

	{

		ship::player_state played;

		if ( !project_starter_open ( report, workshop::leaping_kit, "project_platformer_starter_jumps_higher_when_held", root, played ) )
			return;

		ship::player_ticks ( played, 10, nullptr );
		report.close ( project_starter_place ( played, 2, 1 ), 0.0, 0.01, "the player stands on the ground" );

		double highest [ 2 ] = { 0.0, 0.0 };

		for ( int32_t tried = 0; tried < 2; tried++ ) {

			play::play_hold_action ( played.play, "jump", tried == 0 ? 4 : 60, 1.0f, 0.0f, why );

			for ( int32_t i = 0; i < 120; i++ ) {

				ship::player_ticks ( played, 1, nullptr );
				highest [ tried ] = stock::max ( highest [ tried ], project_starter_place ( played, 2, 1 ) );

			}

			report.close ( project_starter_place ( played, 2, 1 ), 0.0, 0.01, "it lands again" );

		}

		report.close ( highest [ 1 ], 2.8, 0.1, "a held jump rises to its full height" );
		report.expect ( highest [ 0 ] > 0.3 && highest [ 0 ] < highest [ 1 ] * 0.7, stock::writer ( ).add ( "a tap makes a short hop; it rises " ).real ( highest [ 0 ] ).add ( " m" ).get ( ) );
		play::play_hold_action ( played.play, "crouch", 30, 1.0f, 0.0f, why );
		ship::player_ticks ( played, 30, nullptr );
		report.close ( project_starter_place ( played, 3, 1 ), 0.6, 0.01, "crouching makes the body lower" );
		ship::player_ticks ( played, 30, nullptr );
		report.close ( project_starter_place ( played, 3, 1 ), 0.9, 0.01, "and standing up brings it back" );
		play::play_hold_action ( played.play, "move", 60, 1.0f, 0.0f, why );
		ship::player_ticks ( played, 60, nullptr );

		double across = project_starter_place ( played, 2, 0 );

		report.expect ( across > 5.4 && across < 6.2, "a second to the right at 6 m/s goes about six meters" );
		ship::player_ticks ( played, 120, nullptr );
		report.close ( project_starter_place ( played, 1, 0 ), across, 1.0, "and the camera follows" );

	}

	os::folder_remove_tree ( root );

}

void tests::project_top_down_starter_stays_in_its_room ( check& report ) {

	stock::text root;
	stock::text why;

	{

		ship::player_state played;

		if ( !project_starter_open ( report, workshop::roaming_kit, "project_top_down_starter_stays_in_its_room", root, played ) )
			return;

		play::play_hold_action ( played.play, "move", 60, 0.0f, 1.0f, why );
		ship::player_ticks ( played, 120, nullptr );
		report.close ( project_starter_place ( played, 3, 1 ), -5.0, 0.1, "a second down goes five meters, and it stops when the key is let go" );
		play::play_hold_action ( played.play, "move", 120, 0.0f, 1.0f, why );
		ship::player_ticks ( played, 120, nullptr );
		report.close ( project_starter_place ( played, 3, 1 ), -6.5, 0.05, "the wall holds it" );
		play::play_hold_action ( played.play, "move", 240, 1.0f, 0.0f, why );
		ship::player_ticks ( played, 240, nullptr );
		report.close ( project_starter_place ( played, 3, 0 ), 11.5, 0.05, "it slides along one wall to the next" );
		ship::player_ticks ( played, 120, nullptr );
		report.close ( project_starter_place ( played, 1, 0 ), 11.0, 1.0, "and the camera follows" );

	}

	{

		ship::player_state played;

		os::folder_remove_tree ( root );

		if ( !project_starter_open ( report, workshop::roaming_kit, "project_top_down_starter_stays_in_its_room", root, played ) )
			return;

		play::play_hold_action ( played.play, "move", 30, 0.0f, -1.0f, why );
		ship::player_ticks ( played, 30, nullptr );
		play::play_hold_action ( played.play, "move", 60, 1.0f, 0.0f, why );
		ship::player_ticks ( played, 60, nullptr );
		report.expect ( project_starter_place ( played, 10, 0 ) > 4.5, "a crate in the way is pushed along" );

		double left = project_starter_place ( played, 10, 0 );

		ship::player_ticks ( played, 120, nullptr );

		double rested = project_starter_place ( played, 10, 0 );

		ship::player_ticks ( played, 60, nullptr );
		report.close ( project_starter_place ( played, 10, 0 ), rested, 0.01, stock::writer ( ).add ( "and comes to rest; it was let go at " ).real ( left ).get ( ) );

	}

	os::folder_remove_tree ( root );

}

void tests::project_driving_starter_drives_and_steers ( check& report ) {

	stock::text root;
	stock::text why;

	{

		ship::player_state played;

		if ( !project_starter_open ( report, workshop::motoring_kit, "project_driving_starter_drives_and_steers", root, played ) )
			return;

		ship::player_ticks ( played, 60, nullptr );
		report.close ( project_starter_place ( played, 3, 1 ), 0.6, 0.05, "the car stands on its springs" );
		report.close ( project_starter_place ( played, 3, 2 ), 30.0, 0.05, "and does not roll away" );

		for ( uint64_t tire = 9; tire <= 15; tire += 2 )
			report.expect ( world::world_has ( *played.play.in, world::scenes_find ( *played.play.in, tire ), played.play.in->types.position ), "every tire has a place, so it is drawn" );

		play::play_hold_action ( played.play, "move", 90, 0.0f, -1.0f, why );
		ship::player_ticks ( played, 90, nullptr );

		double along = project_starter_place ( played, 3, 2 );

		report.expect ( along < 27.0, stock::writer ( ).add ( "a second and a half of forward takes it ahead; it is at " ).real ( along ).get ( ) );
		report.close ( project_starter_place ( played, 16, 2 ), along, 0.6, "and the camera's arm goes with it" );
		play::play_hold_action ( played.play, "brake", 300, 1.0f, 0.0f, why );
		ship::player_ticks ( played, 270, nullptr );

		double stopped = project_starter_place ( played, 3, 2 );

		ship::player_ticks ( played, 30, nullptr );
		report.close ( project_starter_place ( played, 3, 2 ), stopped, 0.05, "the brake stops it" );
		play::play_hold_action ( played.play, "move", 90, 0.7f, 0.7f, why );
		ship::player_ticks ( played, 90, nullptr );
		report.expect ( project_starter_place ( played, 3, 2 ) > stopped + 1.0, "pulling back reverses it" );

		world::entity car = world::scenes_find ( *played.play.in, 3 );
		lathe::rotation turn = { };
		lathe::rotation over = { { 0.0f, 0.0f, 1.0f, 0.0f } };

		world::cells_read ( *played.play.in, car, played.play.in->types.rotation, turn );
		report.expect ( turn.value.y > 0.05f || turn.value.y < -0.05f, "and steering turns it" );
		world::cells_write ( *played.play.in, car, played.play.in->types.rotation, over );
		ship::player_ticks ( played, 60, nullptr );
		play::play_hold_action ( played.play, "upright", 1, 1.0f, 0.0f, why );
		ship::player_ticks ( played, 120, nullptr );
		world::cells_read ( *played.play.in, car, played.play.in->types.rotation, turn );

		stock::vector3 up = stock::rotate ( stock::quaternion { turn.value.x, turn.value.y, turn.value.z, turn.value.w }, stock::vector3 { 0.0f, 1.0f, 0.0f } );

		report.expect ( up.y > 0.98f, stock::writer ( ).add ( "a car on its roof is set upright; its top points " ).real ( up.y ).get ( ) );

	}

	os::folder_remove_tree ( root );

}

void tests::project_kits_are_found_by_name ( check& report ) {

	for ( int32_t i = 0; i < KITS_COUNT; i++ ) {

		const workshop::starter_kit& kit = workshop::kits_at ( i );

		report.expect ( workshop::kits_find ( stock::text ( kit.key ) ) == &kit, stock::writer ( ).add ( kit.key ).add ( " is found by its name" ).get ( ) );

	}

	report.expect ( !workshop::kits_find ( stock::text ( "racing" ) ), "a starter nobody made is not found" );
	report.expect ( workshop::kits_keys ( ) == "first_person, third_person, driving, platformer, top_down", "and the names are listed in order" );

}

void tests::project_hub_finds_and_remembers ( check& report ) {

	stock::text root;
	stock::text path;
	stock::text why;

	if ( os::folder_temp_make ( "lathe-hub", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	stock::text folder = stock::path_join ( root, "one/project" );
	stock::text recent = stock::path_join ( root, "settings/recent.lines" );
	stock::text one = stock::path_join ( folder, "one.lathe" );

	os::folder_create ( stock::path_join ( root, "one" ) );
	os::folder_create ( folder );
	build_write ( folder, "one.lathe", "lathe project 1\nname \"One\"\nscene \"one.scene\"\nmodule \"../module\"\n" );
	workshop::starter_make ( stock::path_join ( root, "mine" ), stock::text ( "Mine" ), path, why );

	stock::list < workshop::hub_entry > found;

	workshop::hub_find ( recent, found );
	report.expect ( found.empty ( ), "with nothing opened yet the list is empty" );

	report.expect ( workshop::hub_remember_at ( recent, one, 1000 ) && workshop::hub_remember_at ( recent, path, 2000 ), "opening a project remembers it" );
	workshop::hub_find ( recent, found );
	report.expect ( found.count ( ) == 2 && found [ 0 ].name == "Mine" && found [ 1 ].name == "One", "the newest first" );
	report.expect ( found.count ( ) == 2 && found [ 0 ].place == stock::path_parent ( stock::path_parent ( path ) ) && found [ 0 ].opened == 2000 && found [ 1 ].opened == 1000, "shown by the folder that holds the game, with when it was opened" );

	workshop::hub_remember_at ( recent, one, 3000 );
	workshop::hub_remember_at ( recent, path, 4000 );

	stock::list < workshop::hub_recent > remembered;

	workshop::hub_read_recent ( recent, remembered );
	report.expect ( remembered.count ( ) == 2 && remembered [ 0 ].path == path && remembered [ 0 ].opened == 4000, "each project once, the newest first" );

	report.expect ( workshop::hub_pin ( recent, one, true ), "a project can be pinned" );
	workshop::hub_remember_at ( recent, path, 5000 );
	workshop::hub_find ( recent, found );
	report.expect ( found.count ( ) == 2 && found [ 0 ].name == "One" && found [ 0 ].pinned && !found [ 1 ].pinned, "and stays at the top while others are opened" );
	workshop::hub_remember_at ( recent, one, 6000 );
	workshop::hub_read_recent ( recent, remembered );
	report.expect ( remembered.count ( ) == 2 && remembered [ 0 ].pinned && remembered [ 0 ].opened == 6000, "opening it again keeps the pin" );
	report.expect ( !workshop::hub_pin ( recent, stock::path_join ( root, "nowhere.lathe" ), true ), "only a listed project can be pinned" );

	report.expect ( workshop::hub_pin ( recent, one, false ) && workshop::hub_forget ( recent, one ), "a project can be unpinned and taken off the list" );
	workshop::hub_find ( recent, found );
	report.expect ( found.count ( ) == 1 && found [ 0 ].name == "Mine", "leaving the others" );
	report.expect ( !workshop::hub_forget ( recent, one ), "taking it off twice does nothing" );

	workshop::hub_pin ( recent, path, true );

	for ( int32_t i = 0; i < HUB_RECENT_MOST + 10; i++ )
		workshop::hub_remember_at ( recent, stock::text ( stock::writer ( ).add ( "gone " ).number ( i ).get ( ) ), 10000 + i );

	workshop::hub_read_recent ( recent, remembered );
	report.expect ( remembered.count ( ) == HUB_RECENT_MOST + 1, "it keeps the newest thirty and every pinned one" );

	workshop::hub_find ( recent, found );
	report.expect ( found.count ( ) == 1 && found [ 0 ].name == "Mine" && found [ 0 ].pinned, "projects that are gone are left out" );

	build_write ( stock::path_join ( root, "settings" ), "recent.lines", "lathe recent 1\nproject\nproject \"old.lathe\"\nfolder \"x\"\n" );
	workshop::hub_read_recent ( recent, remembered );
	report.expect ( remembered.count ( ) == 1 && remembered [ 0 ].path == "old.lathe" && remembered [ 0 ].opened == 0 && !remembered [ 0 ].pinned, "a line without a time reads as never, and broken lines are skipped" );

	workshop::hub_entry kite;

	kite.name = stock::text ( "Kite" );
	kite.path = stock::text ( "C:/games/kite/project/kite.lathe" );
	report.expect ( workshop::hub_matches ( kite, stock::text ( "kI" ) ) && workshop::hub_matches ( kite, stock::text ( "games/k" ) ) && workshop::hub_matches ( kite, stock::text ( ) ) && !workshop::hub_matches ( kite, stock::text ( "glean" ) ), "search matches the name or path, ignoring case" );

	int64_t today = stock::dates_days ( 2026, 12, 18 ) * DATES_DAY_SECONDS * DATES_SECOND;
	int64_t now = today + 15ll * 3600ll * DATES_SECOND;

	report.expect ( workshop::hub_group ( now - DATES_SECOND, now, false ) == 1 && workshop::hub_group ( today, now, false ) == 1, "today" );
	report.expect ( workshop::hub_group ( today - 1, now, false ) == 2 && workshop::hub_group ( today - HUB_DAY, now, false ) == 2, "yesterday" );
	report.expect ( workshop::hub_group ( today - 3 * HUB_DAY, now, false ) == 3 && workshop::hub_group ( today - 20 * HUB_DAY, now, false ) == 4 && workshop::hub_group ( today - 90 * HUB_DAY, now, false ) == 5, "this week, this month and older" );
	report.expect ( workshop::hub_group ( now, now, true ) == 0 && workshop::hub_group ( 0, now, false ) == 5, "pinned first, never opened last" );
	report.expect ( stock::text ( workshop::hub_group_name ( 0 ) ) == "Pinned" && stock::text ( workshop::hub_group_name ( 2 ) ) == "Yesterday" && stock::text ( workshop::hub_group_name ( 9 ) ) == "Older", "groups have names" );
	os::folder_remove_tree ( root );

}

void tests::project_zone_write ( stock::list < uint8_t >& out, char version, int32_t wide ) {

	int64_t stamps [ 2 ] = { 1000, 2000 };
	int32_t offsets [ 2 ] = { -18000, -14400 };
	uint8_t counts [ 6 ] = { 0, 0, 0, 2, 2, 8 };
	const char* letters = "EST\0EDT";

	out.push ( 'T' );
	out.push ( 'Z' );
	out.push ( 'i' );
	out.push ( 'f' );
	out.push ( static_cast < uint8_t > ( version ) );

	for ( int32_t i = 0; i < 15; i++ )
		out.push ( 0 );

	for ( uint8_t count : counts ) {

		out.push ( 0 );
		out.push ( 0 );
		out.push ( 0 );
		out.push ( count );

	}

	for ( int64_t stamp : stamps )
		for ( int32_t b = wide - 1; b >= 0; b-- )
			out.push ( static_cast < uint8_t > ( stamp >> ( b * 8 ) ) );

	out.push ( 1 );
	out.push ( 0 );

	for ( int32_t t = 0; t < 2; t++ ) {

		uint32_t value = static_cast < uint32_t > ( offsets [ t ] );

		for ( int32_t b = 3; b >= 0; b-- )
			out.push ( static_cast < uint8_t > ( value >> ( b * 8 ) ) );

		out.push ( static_cast < uint8_t > ( t ) );
		out.push ( static_cast < uint8_t > ( t * 4 ) );

	}

	for ( int32_t i = 0; i < 8; i++ )
		out.push ( static_cast < uint8_t > ( letters [ i ] ) );

}

void tests::project_reads_time_zones ( check& report ) {

	stock::list < uint8_t > first;
	stock::list < uint8_t > second;

	project_zone_write ( first, 0, 4 );
	report.expect ( os::clock_zone_offset ( first.data ( ), first.count ( ), 500 ) == -18000, "before any change the standard offset holds" );
	report.expect ( os::clock_zone_offset ( first.data ( ), first.count ( ), 1500 ) == -14400, "after a change its offset holds" );
	report.expect ( os::clock_zone_offset ( first.data ( ), first.count ( ), 2500 ) == -18000, "until the next one" );

	project_zone_write ( second, '2', 4 );

	int32_t split = second.count ( );

	project_zone_write ( second, '2', 8 );
	report.expect ( split > 0 && second [ split ] == 'T', "the 64-bit part follows the 32-bit one" );
	report.expect ( os::clock_zone_offset ( second.data ( ), second.count ( ), 1500 ) == -14400 && os::clock_zone_offset ( second.data ( ), second.count ( ), 2500 ) == -18000, "version 2 files are read from their 64-bit part" );

	second.cut ( second.count ( ) - 3 );
	report.expect ( os::clock_zone_offset ( second.data ( ), second.count ( ), 1500 ) == 0, "a cut file gives no offset" );
	report.expect ( os::clock_zone_offset ( first.data ( ), 10, 1500 ) == 0 && os::clock_zone_offset ( nullptr, 0, 1500 ) == 0, "and so does a broken or missing one" );

	int64_t here = os::calendar_offset ( );

	report.expect ( here > -15ll * 3600ll * DATES_SECOND && here < 15ll * 3600ll * DATES_SECOND, "this machine's offset is within a day" );

}

void tests::project_tests ( suite& into ) {

	into.add ( "project_reads_and_resolves_paths", project_reads_and_resolves_paths );
	into.add ( "project_texts_are_written_and_read_back", project_texts_are_written_and_read_back );
	into.add ( "project_refuses_mistakes", project_refuses_mistakes );
	into.add ( "project_ships_from_the_editor", project_ships_from_the_editor );
	into.add ( "project_starter_ships_and_plays", project_starter_ships_and_plays );
	into.add ( "project_first_person_starter_walks_and_crouches", project_first_person_starter_walks_and_crouches );
	into.add ( "project_third_person_starter_keeps_its_camera_clear", project_third_person_starter_keeps_its_camera_clear );
	into.add ( "project_platformer_starter_jumps_higher_when_held", project_platformer_starter_jumps_higher_when_held );
	into.add ( "project_top_down_starter_stays_in_its_room", project_top_down_starter_stays_in_its_room );
	into.add ( "project_driving_starter_drives_and_steers", project_driving_starter_drives_and_steers );
	into.add ( "project_kits_are_found_by_name", project_kits_are_found_by_name );
	into.add ( "project_hub_finds_and_remembers", project_hub_finds_and_remembers );
	into.add ( "project_reads_time_zones", project_reads_time_zones );

}