#include "code/build/inhouse/inhouse.h"
#include "code/build/outside/outside.h"
#include "code/compile/units/units.h"
#include "code/compile/link/linker/linker.h"
#include "code/compile/link/objects/objects.h"
#include "code/compile/link/pdb/database/database.h"
#include "code/compile/link/system/system.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/writer/writer.h"

void code::inhouse_settings ( const build_request& asked, unit_settings& out ) {

	out = unit_settings ( );
	out.folders.push ( asked.sdk );

	for ( const stock::text& folder : asked.includes )
		out.folders.push ( folder );

	if ( asked.libraries && os::system_now ( ) == os::system_kind::WINDOWS )
		system_include_folders ( out.folders );
	else if ( asked.libraries )
		system_linux_include_folders ( os::processor_now ( ), false, out.folders );

	out.defines.push ( stock::text ( "LATHE_MODULE=1" ) );

	for ( const source_define& one : asked.defines )
		out.defines.push ( outside_define_words ( one ) );

	out.system = os::system_now ( );
	out.processor = os::processor_now ( );
	out.optimize = asked.optimize;
	out.debug = asked.debug_info;
	os::folder_current ( out.folder );

}

void code::inhouse_compile_arguments ( const build_request& asked, stock::list < stock::text >& out ) {

	unit_settings settings;

	inhouse_settings ( asked, settings );
	out.clear ( );
	out.push ( stock::writer ( ).add ( "version " ).number ( UNITS_COMPILER_VERSION ).take ( ) );

	for ( const stock::text& folder : settings.folders )
		out.push ( stock::writer ( ).add ( "-I" ).add ( folder ).take ( ) );

	for ( const stock::text& define : settings.defines )
		out.push ( stock::writer ( ).add ( "-D" ).add ( define ).take ( ) );

	out.push ( stock::text ( settings.optimize ? "-O2" : "-O0" ) );

	if ( settings.debug )
		out.push ( stock::text ( "-g" ) );

}

void code::inhouse_link_arguments ( const build_request& asked, const build_result& made, stock::list < stock::text >& out ) {

	out.clear ( );
	out.push ( stock::writer ( ).add ( "version " ).number ( UNITS_COMPILER_VERSION ).take ( ) );
	out.push ( stock::text ( "/dll" ) );

	if ( asked.debug_info )
		out.push ( stock::text ( "/debug" ) );

	out.push ( stock::writer ( ).add ( "/out:" ).add ( made.library ).take ( ) );

	for ( const build_unit& unit : made.units )
		out.push ( unit.object );

	for ( const stock::text& one : asked.links )
		out.push ( one );

}

void code::inhouse_merge ( const problems& from, problems& into ) {

	for ( const problem& one : from.items )
		into.add ( one.level, one.file.get ( ), one.line, one.column, one.message.get ( ) );

}

bool code::inhouse_compile ( const build_request& asked, build_unit& unit, build_result& out ) {

	unit_settings settings;
	coff_object object;
	stock::list < stock::text > files;
	problems said;

	inhouse_settings ( asked, settings );
	os::file_remove ( unit.stamp );

	bool fine = units_compile_file ( unit.source, settings, object, files, said );

	inhouse_merge ( said, out.report );
	unit.compiled = true;
	out.compiled++;

	if ( !fine ) {

		unit.failed = true;

		if ( said.errors == 0 )
			out.report.add ( problem_level::ERROR, unit.source.get ( ), 0, 0, "the Lathe compiler failed without saying why" );

		return false;

	}

	stock::list < uint8_t > bytes;
	stock::writer depends;

	objects_write ( object, bytes );
	units_depends ( unit.object, files, depends );

	if ( os::file_replace ( unit.object, bytes ) != os::file_error::NONE || os::file_replace ( unit.depends, depends.get ( ), depends.size ( ) ) != os::file_error::NONE ) {

		unit.failed = true;
		out.report.add ( problem_level::ERROR, unit.object.get ( ), 0, 0, "cannot write the object file" );

		return false;

	}

	build_stamp_write ( unit.stamp, unit.command );

	return true;

}

bool code::inhouse_link ( const build_request& asked, const build_result& made, problems& report ) {

	link_options options;
	stock::list < stock::text > paths;
	stock::list < uint8_t > image;
	stock::list < uint8_t > notes;
	problems said;

	options.kind = link_kind::DLL;
	options.system = os::system_now ( );
	options.processor = os::processor_now ( );
	options.output = made.library;
	options.default_libraries = false;
	options.debug = asked.debug_info;

	if ( asked.debug_info && options.system == os::system_kind::WINDOWS ) {

		options.notes = &notes;
		options.notes_path = database_path ( made.library );

	}

	for ( const build_unit& unit : made.units )
		paths.push ( unit.object );

	for ( const stock::text& one : asked.links )
		paths.push ( one );

	bool fine = link_files ( paths, options, image, said );

	inhouse_merge ( said, report );

	if ( !fine ) {

		if ( said.errors == 0 )
			report.add ( problem_level::ERROR, made.library.get ( ), 0, 0, "the Lathe linker failed without saying why" );

		return false;

	}

	if ( options.notes && os::file_replace ( options.notes_path, notes ) != os::file_error::NONE ) {

		report.add ( problem_level::ERROR, options.notes_path.get ( ), 0, 0, "cannot write the debug information" );
		return false;

	}

	if ( os::file_replace ( made.library, image ) != os::file_error::NONE ) {

		report.add ( problem_level::ERROR, made.library.get ( ), 0, 0, "cannot write the module" );

		return false;

	}

	return true;

}