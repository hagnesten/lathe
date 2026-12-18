#include "program/shading/shading.h"
#include "program/commands/commands.h"
#include "shade/program/program.h"
#include "stock/strings/writer/writer.h"
#include "os/files/files/files.h"
#include "os/process/console/console.h"

bool program::shading_import ( void* context, const char* name, const char* from, stock::text& path, stock::text& source ) {

	( void ) context;

	stock::text parent ( from );
	int32_t slash = parent.find_last ( '/' );
	int32_t back = parent.find_last ( '\\' );
	int32_t cut = slash > back ? slash : back;
	stock::writer joined;
	stock::list < uint8_t > bytes;

	if ( cut >= 0 )
		joined.add ( parent.get ( ), cut + 1 );

	joined.add ( name );
	path = stock::text ( joined.get ( ) );

	if ( os::file_load ( path, bytes ) != os::file_error::NONE )
		return false;

	source = stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return true;

}

int32_t program::shading_run ( const stock::list < stock::text >& arguments ) {

	stock::writer out;
	const char* file = arguments.count ( ) > 2 ? arguments [ 2 ].get ( ) : nullptr;
	const char* entry = option_value ( arguments, "--entry" );
	const char* save = option_value ( arguments, "--out" );
	stock::list < uint8_t > bytes;

	if ( !file || !entry ) {

		out.add ( "usage: lathe shade <file> --entry <name> [--out <file>]\n" );
		os::console_write ( out.get ( ), out.size ( ) );

		return 2;

	}

	if ( os::file_load ( stock::text ( file ), bytes ) != os::file_error::NONE ) {

		out.add ( "cannot read " ).add ( file ).add ( "\n" );
		os::console_write ( out.get ( ), out.size ( ) );

		return 1;

	}

	shade::request asked;
	shade::result made;

	asked.file = file;
	asked.source = reinterpret_cast < const char* > ( bytes.data ( ) );
	asked.source_size = bytes.count ( );
	asked.entry = entry;
	asked.reader = shading_import;

	bool fine = shade::compile ( asked, made );

	for ( const shade::error& each : made.errors )
		out.add ( each.file ).letter ( ':' ).number ( each.line ).letter ( ':' ).number ( each.column ).add ( ": " ).add ( each.message ).letter ( '\n' );

	if ( fine ) {

		const shade::reflection& seen = made.reflect;

		out.add ( shade::stage_name ( seen.of ) ).add ( " " ).add ( seen.entry ).add ( ", " ).number ( made.words.count ( ) ).add ( " words\n" );

		auto value_line = [ & ] ( const char* head, const shade::stage_value& each ) {

			out.add ( head ).add ( each.name );

			if ( each.built != shade::built_in::NONE )
				out.add ( "  " ).add ( shade::built_in_name ( each.built ) );
			else
				out.add ( "  location " ).number ( each.location );

			out.letter ( '\n' );

		};

		for ( const shade::stage_value& each : seen.inputs )
			value_line ( "  in  ", each );

		for ( const shade::stage_value& each : seen.outputs )
			value_line ( "  out ", each );

		for ( const shade::resource& each : seen.resources )
			out.add ( "  " ).add ( shade::resource_kind_name ( each.kind ) ).letter ( ' ' ).add ( each.name ).add ( "  set " ).number ( each.set ).add ( " binding " ).number ( each.binding ).add ( each.used ? "" : "  unused" ).letter ( '\n' );

		if ( save && os::file_save ( stock::text ( save ), made.words.data ( ), made.words.count ( ) * 4 ) != os::file_error::NONE ) {

			out.add ( "cannot write " ).add ( save ).letter ( '\n' );
			fine = false;

		}

	}

	os::console_write ( out.get ( ), out.size ( ) );

	return fine ? 0 : 1;

}