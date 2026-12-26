#include "workshop/shipping/shipping.h"
#include "workshop/browsing/browsing.h"
#include "workshop/patterning/patterning.h"
#include "workshop/querying/querying.h"
#include "world/scenes/scenes.h"
#include "code/build/driver/driver.h"
#include "ship/engine/engine.h"
#include "os/files/folders/folders.h"
#include "os/files/files/files.h"
#include "os/time/clock/clock.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::shipping_register ( action_registry& registry ) {

	actions_row ( registry, {
		.name = "game_ship",
		.title = "Ship game",
		.shape = gui::glyph::SHIP,
		.description = "Builds the open project's game code optimized and writes a folder that runs the game on its own, with the scene as it is now.",
		.menu = "Game/Ship",
		.keywords = "build export package release bundle",
		.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
		.journaled = false,
		.run = shipping_game,
		.arguments = {
			{ .name = "out", .tip = "The folder to ship into; build/ship/<name> beside Lathe when left out" },
			{ .name = "server", .kind = argument_kind::TRUTH, .tip = "true ships a dedicated server instead: a program for a terminal, without the pictures, sounds and fonts, into build/ship/<name>-server", .fallback = "false" },
			{ .name = "since", .tip = "The folder of an earlier ship; the new folder then holds its packs and a patch with what changed" }
		}
	} );

}

void workshop::shipping_note ( ship_report& out, const ship::ship_result& made, const stock::text& folder, double seconds ) {

	int32_t count = out.count + 1;

	out = ship_report ( );
	out.count = count;
	out.made = true;
	out.fine = made.fine;
	out.folder = folder;
	out.problem = made.problem;
	out.problems = made.report;
	out.hash = made.hash;
	out.seconds = seconds;

	for ( const stock::text& file : made.files ) {

		int64_t size = 0;

		if ( out.files.find ( file ) >= 0 || os::file_size ( file, size ) != os::file_error::NONE )
			continue;

		out.files.push ( file );
		out.sizes.push ( size );
		out.total += size;

	}

}

bool workshop::shipping_request ( const project& game, const document& doc, const char* folder, bool server, ship::ship_request& asked, stock::text& why ) {

	asked = ship::ship_request ( );

	if ( !code::build_sdk_folder ( asked.sdk ) || os::program_path ( asked.program ) != os::file_error::NONE ) {

		why = stock::text ( "shipping needs the SDK beside this program" );

		return false;

	}

	stock::text root = stock::path_parent ( stock::path_parent ( asked.sdk ) );
	ship::engine_choice engine = ship::engine_choose ( asked.program, ENGINE_LIGHT );
	stock::lines_writer scene;

	asked.program = engine.program;
	asked.lighter = engine.lighter;
	world::scenes_save ( *doc.in, doc.scene, scene );
	asked.name = game.name;
	asked.scene = project_path ( game, game.scene );
	asked.scene_text = stock::text ( scene.out.get ( ), scene.out.size ( ) );
	asked.module = project_path ( game, game.module );
	asked.actions = project_path ( game, game.actions );
	asked.style = project_path ( game, game.style );
	asked.strings = project_path ( game, game.strings );
	asked.language = game.language;
	asked.mixer = project_path ( game, game.mixer );
	asked.width = game.width;
	asked.height = game.height;
	asked.windowed = game.windowed;
	asked.console = game.console;
	asked.sketches = game.sketches;
	asked.compiler = game.compiler;
	asked.pictures = game.pictures;
	asked.time = game.time;
	asked.rules = game.online;
	asked.server = server;
	asked.layers = game.layers;
	asked.content = browsing_root ( game );
	asked.cache = project_cache ( game );
	asked.checks = game.checks;
	asked.parts = game.parts;
	asked.intros = game.intros;
	asked.tags = game.tags;
	asked.host = game.host;
	asked.out = folder && folder [ 0 ] ? code::build_absolute ( stock::text ( folder ) ) : stock::path_join ( root, stock::text ( stock::writer ( ).add ( "build/ship/" ).add ( game.name ).add ( server ? BUNDLE_SERVER : "" ).get ( ) ) );
	asked.build = stock::path_join ( root, stock::text ( stock::writer ( ).add ( "build/modules/" ).add ( game.name ).add ( "-ship" ).get ( ) ) );

	return true;

}

bool workshop::shipping_game ( action_context& at, const action_values& given, action_result& out ) {

	ship::ship_request asked;
	stock::text why;
	code::toolset tools;

	if ( !shipping_request ( *at.game, *at.doc, given.get ( "out" ), stock::equal ( given.get ( "server" ), "true" ), asked, why ) ) {

		out.message = why;

		return false;

	}

	if ( given.get ( "since" ) && given.get ( "since" ) [ 0 ] )
		asked.since = code::build_absolute ( stock::text ( given.get ( "since" ) ) );

	if ( !code::tools_find ( code::tool_places_here ( nullptr ), tools ) ) {

		out.message = stock::text ( "shipping builds the game code, so it needs clang and lld; lathe doctor shows where they were looked for" );

		return false;

	}

	const stock::text home = patterning_home ( at, at.doc->scene );

	patterning_fresh ( *at.doc, *at.game, true, asked.fresh );

	for ( const world::pattern_file& file : asked.fresh )
		if ( file.name == home )
			asked.scene_text = file.letters;

	ship::ship_result made;
	int64_t began = os::clock_now ( );
	bool fine = ship::ship_make ( asked, tools, made );

	if ( at.shipped ) {

		shipping_note ( *at.shipped, made, asked.out, static_cast < double > ( os::clock_now ( ) - began ) / 1.0e9 );
		at.shipped->lighter = asked.lighter;

	}

	if ( !fine ) {

		stock::writer said;

		said.add ( made.problem );

		if ( !made.report.items.empty ( ) ) {

			said.add ( ": " );
			code::problems_write ( made.report, said );

		}

		out.message = stock::text ( said.get ( ), said.size ( ) );

		return false;

	}

	out.message = stock::text ( stock::writer ( ).add ( "shipped " ).add ( asked.name ).add ( " to " ).add ( querying_relative ( asked.content, asked.out ) ).get ( ) );
	out.value = made.game;

	if ( !asked.lighter.empty ( ) )
		out.message = stock::writer ( ).add ( out.message ).add ( ". " ).add ( asked.lighter ).take ( );

	if ( !made.record_problem.empty ( ) )
		out.message = stock::writer ( ).add ( out.message ).add ( "; its sizes were not kept: " ).add ( made.record_problem ).take ( );

	return true;

}