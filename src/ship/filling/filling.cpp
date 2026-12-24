#include "ship/filling/filling.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"

bool ship::filling_path ( const char* program, stock::text& out ) {

	stock::text settings;

	if ( os::folder_settings ( program, settings ) != os::file_error::NONE )
		return false;

	out = stock::path_join ( settings, FILLING_FILE );

	return true;

}

bool ship::filling_load ( const stock::text& path, bool fallback ) {

	stock::list < uint8_t > bytes;

	if ( path.empty ( ) || !os::file_exists ( path ) || os::file_load ( path, bytes ) != os::file_error::NONE )
		return fallback;

	stock::text said ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return said == FILLING_FULL || ( fallback && !( said == FILLING_WINDOWED ) );

}

bool ship::filling_keep ( const stock::text& path, bool full ) {

	stock::text said ( full ? FILLING_FULL : FILLING_WINDOWED );

	return path.empty ( ) || ( os::folder_ready ( stock::path_parent ( path ) ) && os::file_replace ( path, said.get ( ), said.size ( ) ) == os::file_error::NONE );

}