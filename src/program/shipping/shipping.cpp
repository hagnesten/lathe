#include "program/shipping/shipping.h"
#include "program/commands/commands.h"
#include "program/capture/capture.h"
#include "ship/bundle/bundle.h"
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
	ship::ship_request asked;

	if ( !name || !scene || !module || !capture_size ( option_value ( arguments, "--window" ), asked.width, asked.height ) ) {

		out.add ( "usage: lathe ship <name> --scene file --module folder [--actions file] [--out folder] [--window WxH]\n" );
		os::console_write ( out.get ( ), out.size ( ) );

		return 2;

	}

	code::toolset tools;

	if ( !code::tools_find ( code::tool_places_here ( nullptr ), tools ) || !code::build_sdk_folder ( asked.sdk ) || os::program_path ( asked.program ) != os::file_error::NONE ) {

		out.add ( "shipping builds the game code, so it needs clang, lld and the SDK beside this program; lathe doctor shows where they were looked for\n" );
		os::console_write ( out.get ( ), out.size ( ) );

		return 1;

	}

	stock::text root = stock::path_parent ( stock::path_parent ( asked.sdk ) );
	stock::writer objects;

	objects.add ( "build/modules/" ).add ( name ).add ( "-ship" );
	asked.name = stock::text ( name );
	asked.scene = code::build_absolute ( stock::text ( scene ) );
	asked.module = code::build_absolute ( stock::text ( module ) );
	asked.actions = actions ? code::build_absolute ( stock::text ( actions ) ) : stock::text ( );
	asked.out = folder ? code::build_absolute ( stock::text ( folder ) ) : stock::path_join ( root, stock::text ( stock::writer ( ).add ( "build/ship/" ).add ( name ).get ( ) ) );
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

	out.add ( "shipped " ).add ( name ).add ( "; it ran " ).number ( BUNDLE_CHECK_TICKS ).add ( " ticks from the bundle, world hash " ).hex ( result.hash, 16 ).letter ( '\n' );
	os::console_write ( out.get ( ), out.size ( ) );

	return 0;

}