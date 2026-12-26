#include "program/proving/proving.h"
#include "program/commands/commands.h"
#include "program/doing/doing.h"
#include "workshop/proving/proving.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/console/console.h"
#include "stock/formats/xml/xml.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

int32_t program::proving_run ( const stock::list < stock::text >& arguments ) {

	stock::writer out;
	const char* only = arguments.count ( ) > 2 && !arguments [ 2 ].starts ( "-" ) ? arguments [ 2 ].get ( ) : "";
	const char* report = option_value ( arguments, "--out" );
	stock::list < play::proof > proofs;
	stock::text why;
	doing_state state;
	int32_t failed = 0;
	int32_t result = 1;

	if ( !option_value ( arguments, "--project" ) ) {

		out.add ( "usage: lathe try [trial] --project <file> [--out results.xml]\n" );
		os::console_write ( out.get ( ), out.size ( ) );

		return 2;

	}

	if ( doing_project ( state, arguments, nullptr, "command line", out ) ) {

		if ( workshop::proving_all ( state.at, stock::text ( only ), proofs, why ) ) {

			for ( const play::proof& one : proofs ) {

				failed += one.fine ? 0 : 1;
				out.add ( one.fine ? "held    " : "failed  " ).add ( one.path ).add ( ", " ).number ( one.ticks ).add ( " ticks in " ).number ( one.took / 1000000 ).add ( " ms" );

				if ( !one.fine )
					out.add ( "\n        " ).add ( one.why );

				out.letter ( '\n' );

			}

			out.number ( proofs.count ( ) - failed ).add ( " of " ).number ( proofs.count ( ) ).add ( proofs.count ( ) == 1 ? " trial held\n" : " trials held\n" );
			result = failed == 0 ? 0 : 1;

			if ( report && !proving_report ( stock::text ( report ), state.opened.name, proofs ) ) {

				out.add ( "cannot write " ).add ( report ).letter ( '\n' );
				result = 1;

			}

		} else {

			out.add ( why ).letter ( '\n' );

		}

	}

	os::console_write ( out.get ( ), out.size ( ) );
	doing_close ( state );

	return result;

}

bool program::proving_report ( const stock::text& path, const stock::text& game, const stock::list < play::proof >& proofs ) {

	stock::xml_writer to;
	stock::list < uint8_t > bytes;
	int32_t failed = 0;
	int64_t took = 0;

	for ( const play::proof& one : proofs ) {

		failed += one.fine ? 0 : 1;
		took += one.took;

	}

	stock::xml_declaration ( to );
	stock::xml_begin ( to, "testsuite" );
	stock::xml_write_attribute ( to, "name", game.get ( ) );
	stock::xml_write_attribute ( to, "tests", stock::writer ( ).number ( proofs.count ( ) ).get ( ) );
	stock::xml_write_attribute ( to, "failures", stock::writer ( ).number ( failed ).get ( ) );
	stock::xml_write_attribute ( to, "time", stock::writer ( ).real ( static_cast < double > ( took ) * 1.0e-9 ).get ( ) );

	for ( const play::proof& one : proofs ) {

		stock::xml_begin ( to, "testcase" );
		stock::xml_write_attribute ( to, "classname", game.get ( ) );
		stock::xml_write_attribute ( to, "name", stock::path_stem ( one.path ).get ( ) );
		stock::xml_write_attribute ( to, "time", stock::writer ( ).real ( static_cast < double > ( one.took ) * 1.0e-9 ).get ( ) );

		if ( !one.fine ) {

			stock::xml_begin ( to, "failure" );
			stock::xml_write_attribute ( to, "message", one.why.get ( ) );
			stock::xml_end ( to );

		}

		stock::xml_end ( to );

	}

	stock::xml_end ( to );
	bytes.add ( reinterpret_cast < const uint8_t* > ( to.out.get ( ) ), to.out.size ( ) );

	stock::text folder = stock::path_parent ( path );

	return ( folder.empty ( ) || os::folder_ready ( folder ) ) && os::file_replace ( path, bytes ) == os::file_error::NONE;

}