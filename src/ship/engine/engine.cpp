#include "ship/engine/engine.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

ship::engine_choice ship::engine_choose ( const stock::text& running, bool light ) {

	engine_choice out;

	out.program = running;

	if ( !light )
		return out;

	stock::text system = stock::path_parent ( running );
	stock::text builds = stock::path_parent ( stock::path_parent ( system ) );
	stock::text full = stock::path_join ( stock::path_join ( stock::path_join ( builds, ENGINE_FULL ), stock::path_name ( system ) ), stock::path_name ( running ) );
	int64_t full_made = 0;
	int64_t running_made = 0;
	const char* why = nullptr;

	if ( os::file_modified ( full, full_made ) != os::file_error::NONE || os::file_modified ( running, running_made ) != os::file_error::NONE )
		why = "there is no Full build of Lathe";
	else if ( engine_outdated ( stock::path_parent ( builds ), full_made, running_made ) )
		why = "the Full build of Lathe is older than its sources";

	if ( why )
		out.lighter = stock::writer ( ).add ( "This game has the lighter engine, because " ).add ( why ).add ( "; build the Full configuration and ship again for the fully optimized one" ).take ( );
	else
		out.program = full;

	return out;

}

bool ship::engine_outdated ( const stock::text& root, int64_t made, int64_t running ) {

	const char* folders [ 4 ] = { "src", "sdk", "kits", "servers" };

	for ( const char* folder : folders ) {

		stock::list < os::folder_entry > entries;

		if ( os::folder_walk ( stock::path_join ( root, folder ), entries ) != os::file_error::NONE )
			continue;

		for ( const os::folder_entry& one : entries )
			if ( ( one.name.ends ( ".cpp" ) || one.name.ends ( ".h" ) ) && one.modified > made && one.modified <= running )
				return true;

	}

	return false;

}