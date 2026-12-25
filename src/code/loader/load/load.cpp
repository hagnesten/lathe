#include "code/loader/load/load.h"
#include "code/errands/errands.h"
#include "content/asking/asking.h"
#include "content/teaching/teaching.h"
#include "os/files/files/files.h"
#include "os/process/library/library.h"
#include "os/process/machine/machine.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

code::loaded_module::~loaded_module ( ) {

	load_release ( *this );

}

bool code::load_module ( const stock::text& built, int32_t serial, loaded_module& out, stock::text& why ) {

	load_release ( out );

	stock::text copy;
	bool copied = false;

	for ( int32_t attempt = 0; attempt < LOAD_ATTEMPTS && !copied; attempt++ ) {

		copy = load_copy_name ( built, serial, attempt );

		if ( os::file_exists ( copy ) )
			os::file_remove ( copy );

		copied = !os::file_exists ( copy ) && os::file_copy ( built, copy, false ) == os::file_error::NONE;

	}

	if ( !copied ) {

		why = stock::text ( stock::writer ( ).add ( "cannot copy " ).add ( built ).add ( " to load it" ).get ( ) );

		return false;

	}

	if ( !load_entry ( built, copy, out, why ) ) {

		os::file_remove ( copy );

		return false;

	}

	out.copy = copy;
	out.serial = serial;

	return true;

}

bool code::load_in_place ( const stock::text& built, loaded_module& out, stock::text& why ) {

	load_release ( out );

	return load_entry ( built, built, out, why );

}

bool code::load_entry ( const stock::text& built, const stock::text& opened, loaded_module& out, stock::text& why ) {

	void* library = os::library_open ( load_backslashes ( opened ).get ( ) );

	if ( !library ) {

		why = stock::text ( stock::writer ( ).add ( "the system could not load " ).add ( opened ).get ( ) );

		return false;

	}

	module_entry entry = reinterpret_cast < module_entry > ( os::library_find ( library, LOAD_ENTRY ) );

	if ( !entry ) {

		os::library_close ( library );
		why = stock::text ( stock::writer ( ).add ( built ).add ( " has no " LOAD_ENTRY "; build it with lathe build so its registration is generated" ).get ( ) );

		return false;

	}

	out.built = built;
	out.library = library;
	out.entry = entry;

	return true;

}

void code::load_release ( loaded_module& module ) {

	content::teaching_drop ( reinterpret_cast < const void* > ( module.entry ) );
	content::asking_drop ( reinterpret_cast < const void* > ( module.entry ) );
	errands_drop ( reinterpret_cast < const void* > ( module.entry ) );

	if ( module.library )
		os::library_close ( module.library );

	if ( !module.copy.empty ( ) )
		os::file_remove ( module.copy );

	module.library = nullptr;
	module.entry = nullptr;
	module.copy = stock::text ( );

}

stock::text code::load_copy_name ( const stock::text& built, int32_t serial, int32_t attempt ) {

	stock::writer name;

	name.add ( stock::path_stem ( built ) ).add ( ".loaded-" ).number ( serial );

	if ( attempt > 0 )
		name.letter ( '-' ).number ( attempt );

	name.add ( os::library_suffix ( ) );

	return stock::path_join ( stock::path_parent ( built ), stock::text ( name.get ( ), name.size ( ) ) );

}

stock::text code::load_backslashes ( const stock::text& path ) {

	stock::writer out;

	for ( int32_t i = 0; i < path.size ( ); i++ )
		out.letter ( path [ i ] == '/' ? '\\' : path [ i ] );

	return stock::text ( out.get ( ), out.size ( ) );

}