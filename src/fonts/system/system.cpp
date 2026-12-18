#include "fonts/system/system.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"

bool fonts::system_open ( const char* file, stock::list < uint8_t >& bytes, face& out ) {

	stock::text folder;

	if ( os::folder_fonts ( folder ) != os::file_error::NONE )
		return false;

	if ( os::file_load ( stock::path_join ( folder, file ), bytes ) != os::file_error::NONE )
		return false;

	return face_open ( view { bytes.data ( ), bytes.count ( ) }, 0, out );

}

bool fonts::system_text ( stock::list < uint8_t >& bytes, face& out ) {

	return system_open ( SYSTEM_TEXT_FILE, bytes, out ) && face_glyph ( out, 'A' ) != 0;

}

bool fonts::system_code ( stock::list < uint8_t >& bytes, face& out ) {

	return system_open ( SYSTEM_CODE_FILE, bytes, out ) && face_glyph ( out, 'A' ) != 0;

}

bool fonts::system_icons ( stock::list < uint8_t >& bytes, face& out ) {

	if ( system_open ( SYSTEM_ICONS_FILE, bytes, out ) && face_glyph ( out, SYSTEM_ICON_TEST ) != 0 )
		return true;

	bytes.clear ( );

	return system_open ( SYSTEM_ICONS_OLDER_FILE, bytes, out ) && face_glyph ( out, SYSTEM_ICON_TEST ) != 0;

}