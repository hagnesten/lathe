#include "program/reflecting/reflecting.h"
#include "program/commands/commands.h"
#include "code/reflect/gather/gather.h"
#include "code/reflect/emit/emit.h"
#include "stock/strings/writer/writer.h"
#include "os/files/files/files.h"
#include "os/process/console/console.h"

int32_t program::reflecting_run ( const stock::list < stock::text >& arguments ) {

	stock::writer out;
	stock::list < stock::text > paths;
	const char* name = arguments.count ( ) > 2 ? arguments [ 2 ].get ( ) : nullptr;
	const char* save = option_value ( arguments, "--out" );

	for ( int32_t i = 3; i < arguments.count ( ); i++ ) {

		if ( arguments [ i ] == "--out" ) {

			i++;

			continue;

		}

		paths.push ( arguments [ i ] );

	}

	if ( !name || paths.empty ( ) ) {

		out.add ( "usage: lathe reflect <module> <files...> [--out <file.cpp>]\n" );
		os::console_write ( out.get ( ), out.size ( ) );

		return 2;

	}

	code::model made;
	code::problems report;
	bool fine = code::gather_module ( name, paths, made, report );

	code::problems_write ( report, out );

	if ( fine ) {

		const char* roles [ 6 ] = { "component", "tag", "resource", "event", "value", "row" };
		const char* phases [ 8 ] = { "input", "before_tick", "tick", "after_tick", "frame", "draw", "before_swap", "after_swap" };
		int32_t types = 0;

		for ( const code::model_type& one : made.types )
			types += one.builtin ? 0 : 1;

		out.add ( name ).add ( ": " ).number ( types ).add ( types == 1 ? " type, " : " types, " ).number ( made.systems.count ( ) ).add ( made.systems.count ( ) == 1 ? " system\n" : " systems\n" );

		for ( const code::model_type& one : made.types ) {

			if ( one.builtin )
				continue;

			out.add ( "  " ).add ( roles [ static_cast < int32_t > ( one.role ) % 6 ] ).letter ( ' ' ).add ( one.register_name );

			if ( !one.fields.empty ( ) )
				out.add ( "  " ).number ( one.fields.count ( ) ).add ( one.fields.count ( ) == 1 ? " field" : " fields" );

			out.letter ( '\n' );

		}

		for ( const code::model_system& one : made.systems )
			out.add ( "  system " ).add ( one.function.get ( ) + 2 ).add ( "  " ).add ( phases [ static_cast < int32_t > ( one.when ) % 8 ] ).letter ( '\n' );

	}

	if ( fine && save ) {

		stock::writer generated;

		code::emit_module ( made, generated );

		if ( os::file_save ( stock::text ( save ), generated.get ( ), generated.size ( ) ) != os::file_error::NONE ) {

			out.add ( "cannot write " ).add ( save ).letter ( '\n' );
			fine = false;

		}

	}

	os::console_write ( out.get ( ), out.size ( ) );

	return fine ? 0 : 1;

}