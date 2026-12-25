#include "code/reflect/gather/gather.h"
#include "code/reflect/declarations/declarations.h"
#include "os/files/files/files.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"

bool code::gather_module ( const char* module_name, const stock::list < stock::text >& paths, model& out, problems& report, const stock::list < source_define >* defines ) {

	stock::list < declared_unit* > units;
	stock::list < model_source > sources;
	stock::list < known_macro > known;
	source_options options;
	uint64_t stamp = 0;
	bool fine = true;

	source_known ( defines, known, options );

	for ( const stock::text& path : paths ) {

		stock::list < uint8_t > bytes;
		stock::text name = gather_forward_slashes ( path );

		if ( os::file_load ( path, bytes ) != os::file_error::NONE ) {

			report.add ( problem_level::ERROR, name.get ( ), 0, 0, "cannot read this file" );
			fine = false;

			continue;

		}

		stamp = stock::hash_bytes ( bytes.data ( ), bytes.count ( ), stamp );

		source_file file;
		declared_unit* unit = stock::create < declared_unit > ( );

		units.push ( unit );
		source_read ( name.get ( ), reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), file, report, &options );
		fine = declare_read ( file, *unit, report ) && fine;
		sources.push ( model_source { name, unit, gather_is_header ( name ) } );

	}

	fine = fine && model_build ( module_name, sources, out, report );
	out.stamp = stamp;

	for ( declared_unit* unit : units )
		stock::destroy ( unit );

	return fine;

}

bool code::gather_is_header ( const stock::text& path ) {

	return path.ends ( ".h" ) || path.ends ( ".hpp" ) || path.ends ( ".hh" ) || path.ends ( ".hxx" );

}

stock::text code::gather_forward_slashes ( const stock::text& path ) {

	stock::writer out;

	for ( int32_t i = 0; i < path.size ( ); i++ )
		out.letter ( path [ i ] == '\\' ? '/' : path [ i ] );

	return stock::text ( out.get ( ), out.size ( ) );

}