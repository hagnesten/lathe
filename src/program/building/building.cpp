#include "program/building/building.h"
#include "program/commands/commands.h"
#include "code/build/driver/driver.h"
#include "stock/strings/writer/writer.h"
#include "os/process/console/console.h"
#include "os/files/files/files.h"

int32_t program::building_run ( const stock::list < stock::text >& arguments ) {

	stock::writer out;
	code::build_request asked;
	const char* name = arguments.count ( ) > 2 ? arguments [ 2 ].get ( ) : nullptr;
	const char* folder = option_value ( arguments, "--out" );
	const char* llvm = option_value ( arguments, "--llvm" );

	for ( int32_t i = 3; i < arguments.count ( ); i++ ) {

		if ( arguments [ i ] == "--out" || arguments [ i ] == "--llvm" || arguments [ i ] == "--compiler" ) {

			i++;

			continue;

		}

		if ( arguments [ i ].starts ( "--" ) )
			continue;

		if ( os::file_is_folder ( arguments [ i ] ) ) {

			code::build_gather_folder ( arguments [ i ], asked );

			continue;

		}

		asked.sources.push ( arguments [ i ] );

	}

	const char* compiler = option_value ( arguments, "--compiler" );

	if ( !name || asked.sources.empty ( ) || ( compiler && !code::build_compiler_named ( compiler, asked.compiler ) ) ) {

		out.add ( "usage: lathe build <module> <files...> [--out <folder>] [--release] [--verbose] [--compiler lathe|clang] [--llvm <folder>]\n" );
		os::console_write ( out.get ( ), out.size ( ) );

		return 2;

	}

	code::toolset tools;
	code::build_result made;

	asked.name = stock::text ( name );
	asked.optimize = option_given ( arguments, "--release" );
	asked.folder = stock::text ( folder ? folder : asked.optimize ? "build/modules/release" : "build/modules/debug" );

	if ( !code::build_sdk_folder ( asked.sdk ) ) {

		out.add ( "the SDK (sdk/lathe/lathe.h) is not beside this program\n" );
		os::console_write ( out.get ( ), out.size ( ) );

		return 1;

	}

	code::tools_find ( code::tool_places_here ( llvm ), tools );

	bool fine = code::build_module ( tools, asked, made );

	if ( option_given ( arguments, "--verbose" ) )
		out.add ( made.log );

	code::problems_write ( made.report, out );

	if ( fine )
		out.add ( made.library ).add ( ": " ).number ( made.compiled ).add ( " compiled, " ).number ( made.reused ).add ( " up to date" ).add ( made.linked ? ", linked\n" : ", nothing to link\n" );

	os::console_write ( out.get ( ), out.size ( ) );

	return fine ? 0 : 1;

}