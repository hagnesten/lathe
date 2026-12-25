#include "content/speaking/speaking.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"

bool content::speaking_look ( spoken_files& files, const stock::text& root, const stock::text& folder, const stock::text& code ) {

	if ( files.root == root && files.folder == folder && files.code == code )
		return false;

	files.root = root;
	files.folder = folder;
	files.code = code;
	speaking_again ( files );

	return true;

}

void content::speaking_again ( spoken_files& files ) {

	int32_t dash = files.code.find ( "-" );

	files.places.clear ( );
	files.version++;

	if ( files.folder.empty ( ) || files.code.empty ( ) )
		return;

	if ( dash > 0 )
		speaking_gather ( files, files.code.part ( 0, dash ) );

	speaking_gather ( files, files.code );

}

void content::speaking_gather ( spoken_files& files, const stock::text& code ) {

	stock::list < os::folder_entry > found;
	stock::text inside = stock::path_normalize ( stock::path_join ( stock::path_join ( files.root, files.folder ), code ) );

	if ( os::folder_walk ( inside, found ) != os::file_error::NONE )
		return;

	for ( const os::folder_entry& entry : found ) {

		if ( entry.folder || files.places.count ( ) >= SPEAKING_FILES_MOST )
			continue;

		stock::text name = stock::path_normalize ( entry.name );

		files.places.set ( name, stock::path_join ( inside, name ) );

	}

}

const stock::text& content::speaking_place ( const spoken_files& files, const stock::text& path ) {

	const stock::text* found = files.places.count ( ) > 0 ? files.places.find ( path ) : nullptr;

	return found ? *found : path;

}