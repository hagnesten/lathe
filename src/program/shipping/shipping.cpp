#include "program/shipping/shipping.h"
#include "program/commands/commands.h"
#include "program/capture/capture.h"
#include "ship/bundle/bundle.h"
#include "ship/engine/engine.h"
#include "workshop/project/project.h"
#include "workshop/browsing/browsing.h"
#include "code/build/driver/driver.h"
#include "os/files/folders/folders.h"
#include "os/process/console/console.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

int32_t program::shipping_run ( const stock::list < stock::text >& arguments ) {

	stock::writer out;
	const char* name = arguments.count ( ) > 2 && !arguments [ 2 ].starts ( "-" ) ? arguments [ 2 ].get ( ) : nullptr;
	const char* scene = option_value ( arguments, "--scene" );
	const char* module = option_value ( arguments, "--module" );
	const char* actions = option_value ( arguments, "--actions" );
	const char* folder = option_value ( arguments, "--out" );
	const char* path = option_value ( arguments, "--project" );
	const char* since = option_value ( arguments, "--since" );
	workshop::project game;
	stock::text from_project [ 4 ];
	ship::ship_request asked;

	if ( path ) {

		stock::text why;

		if ( !workshop::project_open ( stock::text ( path ), game, why ) ) {

			out.add ( why ).letter ( '\n' );
			os::console_write ( out.get ( ), out.size ( ) );

			return 1;

		}

		from_project [ 0 ] = game.name;
		from_project [ 1 ] = workshop::project_path ( game, game.scene );
		from_project [ 2 ] = workshop::project_path ( game, game.module );
		from_project [ 3 ] = workshop::project_path ( game, game.actions );
		name = name ? name : from_project [ 0 ].get ( );
		scene = scene ? scene : from_project [ 1 ].get ( );
		module = module ? module : from_project [ 2 ].get ( );
		actions = actions ? actions : from_project [ 3 ].empty ( ) ? nullptr : from_project [ 3 ].get ( );
		asked.width = game.width;
		asked.height = game.height;
		asked.windowed = game.windowed;
		asked.console = game.console;
		asked.sketches = game.sketches;
		asked.compiler = game.compiler;
		asked.pictures = game.pictures;
		asked.time = game.time;
		asked.rules = game.online;
		asked.layers = game.layers;
		asked.content = workshop::browsing_root ( game );
		asked.cache = workshop::project_cache ( game );
		asked.style = workshop::project_path ( game, game.style );
		asked.strings = workshop::project_path ( game, game.strings );
		asked.language = game.language;
		asked.mixer = workshop::project_path ( game, game.mixer );
		asked.checks = game.checks;
		asked.parts = game.parts;
		asked.intros = game.intros;
		asked.tags = game.tags;
		asked.host = game.host;

	}

	const char* compiler = option_value ( arguments, "--compiler" );

	if ( !name || !scene || !module || ( option_value ( arguments, "--window" ) && !capture_size ( option_value ( arguments, "--window" ), asked.width, asked.height ) ) || ( compiler && !code::build_compiler_named ( compiler, asked.compiler ) ) ) {

		out.add ( "usage: lathe ship <name> --scene file --module folder [--actions file] [--out folder] [--since folder] [--window WxH] [--server] [--compiler lathe|clang]\n       lathe ship --project file [--out folder] [--since folder] [--server] [--compiler lathe|clang]\n" );
		os::console_write ( out.get ( ), out.size ( ) );

		return 2;

	}

	code::toolset tools;
	bool found = code::tools_find ( code::tool_places_here ( nullptr ), tools ) || asked.compiler == code::build_compiler::LATHE;

	if ( !found || !code::build_sdk_folder ( asked.sdk ) || os::program_path ( asked.program ) != os::file_error::NONE ) {

		out.add ( "shipping builds the game code, so it needs clang, lld and the SDK beside this program; lathe doctor shows where they were looked for\n" );
		os::console_write ( out.get ( ), out.size ( ) );

		return 1;

	}

	stock::text root = stock::path_parent ( stock::path_parent ( asked.sdk ) );
	ship::engine_choice engine = ship::engine_choose ( asked.program, ENGINE_LIGHT );
	stock::writer objects;

	asked.program = engine.program;
	asked.lighter = engine.lighter;
	objects.add ( "build/modules/" ).add ( name ).add ( "-ship" );
	asked.server = option_given ( arguments, "--server" );
	asked.name = stock::text ( name );
	asked.scene = code::build_absolute ( stock::text ( scene ) );
	asked.module = code::build_absolute ( stock::text ( module ) );
	asked.actions = actions ? code::build_absolute ( stock::text ( actions ) ) : stock::text ( );
	asked.out = folder ? code::build_absolute ( stock::text ( folder ) ) : stock::path_join ( root, stock::text ( stock::writer ( ).add ( "build/ship/" ).add ( name ).add ( asked.server ? BUNDLE_SERVER : "" ).get ( ) ) );
	asked.since = since ? code::build_absolute ( stock::text ( since ) ) : stock::text ( );
	asked.build = stock::path_join ( root, stock::text ( objects.get ( ), objects.size ( ) ) );

	ship::ship_result result;

	if ( !ship::ship_make ( asked, tools, result ) ) {

		out.add ( "not shipped: " ).add ( result.problem ).letter ( '\n' );
		code::problems_write ( result.report, out );
		os::console_write ( out.get ( ), out.size ( ) );

		return 1;

	}

	for ( const stock::text& file : result.files )
		out.add ( "  " ).add ( file ).letter ( '\n' );

	if ( !result.apart.empty ( ) )
		out.add ( "the game's code lies beside the program: " ).add ( result.apart ).letter ( '\n' );

	out.add ( "shipped " ).add ( name ).add ( "; it ran " ).number ( BUNDLE_CHECK_TICKS ).add ( " ticks from the bundle, world hash " ).hex ( result.hash, 16 ).letter ( '\n' );

	if ( !asked.lighter.empty ( ) )
		out.add ( asked.lighter ).letter ( '\n' );

	os::console_write ( out.get ( ), out.size ( ) );

	return 0;

}