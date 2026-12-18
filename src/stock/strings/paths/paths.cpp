#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

stock::text stock::path_join ( const text& folder, const text& name ) {

	if ( folder.empty ( ) )
		return name;

	if ( name.empty ( ) )
		return folder;

	writer made;
	int32_t skip = name.starts ( "/" ) ? 1 : 0;

	made.add ( folder );

	if ( !folder.ends ( "/" ) )
		made.letter ( '/' );

	made.add ( name.get ( ) + skip, name.size ( ) - skip );

	return made.take ( );

}

stock::text stock::path_parent ( const text& path ) {

	int32_t cut = path.find_last ( '/' );

	if ( cut < 0 )
		return text ( );

	if ( cut == 0 || path [ cut - 1 ] == ':' || path [ cut - 1 ] == '/' )
		return path.part ( 0, cut + 1 );

	return path.part ( 0, cut );

}

stock::text stock::path_name ( const text& path ) {

	return path.part ( path.find_last ( '/' ) + 1, path.size ( ) );

}