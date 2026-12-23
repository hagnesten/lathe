#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

int32_t stock::path_root ( const text& path ) {

	int32_t size = path.size ( );
	const char* letters = path.get ( );

	if ( size >= 2 && letters [ 0 ] == '/' && letters [ 1 ] == '/' ) {

		int32_t at = 2;

		while ( at < size && letters [ at ] != '/' )
			at++;

		if ( at < size )
			at++;

		while ( at < size && letters [ at ] != '/' )
			at++;

		return at;

	}

	if ( size >= 1 && letters [ 0 ] == '/' )
		return 1;

	int32_t at = 0;

	while ( at < size ) {

		char letter = letters [ at ];
		bool plain = ( letter >= 'a' && letter <= 'z' ) || ( letter >= 'A' && letter <= 'Z' ) || ( letter >= '0' && letter <= '9' ) || letter == '_' || letter == '-';

		if ( !plain )
			break;

		at++;

	}

	if ( at == 0 || at >= size || letters [ at ] != ':' )
		return 0;

	return at + 1 < size && letters [ at + 1 ] == '/' ? at + 2 : at + 1;

}

bool stock::path_root_same ( const text& a, int32_t a_size, const text& b, int32_t b_size ) {

	if ( a_size != b_size )
		return false;

	for ( int32_t i = 0; i < a_size; i++ )
		if ( lower ( a [ i ] ) != lower ( b [ i ] ) )
			return false;

	return true;

}

void stock::path_split ( const text& path, int32_t from, list < text >& out ) {

	int32_t size = path.size ( );
	int32_t at = from;

	out.clear ( );

	while ( at < size ) {

		int32_t end = at;

		while ( end < size && path [ end ] != '/' )
			end++;

		if ( end > at )
			out.push ( path.part ( at, end - at ) );

		at = end + 1;

	}

}

bool stock::path_is_absolute ( const text& path ) {

	int32_t root = path_root ( path );

	return root > 0 && ( path [ root - 1 ] == '/' || path.starts ( "//" ) );

}

stock::text stock::path_join ( const text& folder, const text& name ) {

	if ( name.empty ( ) )
		return folder;

	if ( folder.empty ( ) || path_root ( name ) > 0 )
		return name;

	writer made;

	made.add ( folder );

	if ( !folder.ends ( "/" ) )
		made.letter ( '/' );

	made.add ( name );

	return made.take ( );

}

stock::text stock::path_parent ( const text& path ) {

	int32_t root = path_root ( path );
	int32_t end = path.size ( );

	while ( end > root && path [ end - 1 ] == '/' )
		end--;

	int32_t cut = end - 1;

	while ( cut >= root && path [ cut ] != '/' )
		cut--;

	if ( cut < root )
		return path.part ( 0, root );

	while ( cut > root && path [ cut - 1 ] == '/' )
		cut--;

	return path.part ( 0, cut );

}

stock::text stock::path_name ( const text& path ) {

	int32_t root = path_root ( path );
	int32_t end = path.size ( );

	while ( end > root && path [ end - 1 ] == '/' )
		end--;

	int32_t from = end;

	while ( from > root && path [ from - 1 ] != '/' )
		from--;

	return path.part ( from, end - from );

}

stock::text stock::path_stem ( const text& path ) {

	text name = path_name ( path );
	int32_t dot = name.find_last ( '.' );

	if ( dot <= 0 || dot == name.size ( ) - 1 )
		return name;

	return name.part ( 0, dot );

}

stock::text stock::path_extension ( const text& path ) {

	text name = path_name ( path );
	int32_t dot = name.find_last ( '.' );

	if ( dot <= 0 || dot == name.size ( ) - 1 )
		return text ( );

	return name.part ( dot + 1, name.size ( ) );

}

stock::text stock::path_normalize ( const text& path ) {

	if ( path.empty ( ) )
		return text ( );

	text slashed = path;
	list < text > parts;
	list < text > kept;
	writer made;

	for ( int32_t i = 0; i < slashed.size ( ); i++ )
		if ( slashed.letters [ i ] == '\\' )
			slashed.letters [ i ] = '/';

	int32_t root = path_root ( slashed );

	path_split ( slashed, root, parts );

	for ( text& part : parts ) {

		if ( part == "." )
			continue;

		if ( part == ".." ) {

			if ( !kept.empty ( ) && kept.back ( ) != ".." )
				kept.pop ( );
			else if ( root == 0 )
				kept.push ( part );

			continue;

		}

		kept.push ( stock::move ( part ) );

	}

	made.add ( slashed.get ( ), root );

	if ( root > 0 && slashed.starts ( "//" ) && !kept.empty ( ) )
		made.letter ( '/' );

	for ( int32_t i = 0; i < kept.count ( ); i++ ) {

		if ( i > 0 )
			made.letter ( '/' );

		made.add ( kept [ i ] );

	}

	if ( made.empty ( ) )
		made.letter ( '.' );

	return made.take ( );

}

bool stock::path_relative_to ( const text& path, const text& base, text& out ) {

	text from = path_normalize ( path );
	text against = path_normalize ( base );
	int32_t from_root = path_root ( from );
	int32_t against_root = path_root ( against );
	list < text > from_parts;
	list < text > against_parts;
	writer made;

	out = text ( );

	if ( from.empty ( ) || against.empty ( ) || !path_root_same ( from, from_root, against, against_root ) )
		return false;

	path_split ( from, from_root, from_parts );
	path_split ( against, against_root, against_parts );

	if ( !from_parts.empty ( ) && from_parts [ 0 ] == "." )
		from_parts.remove ( 0 );

	if ( !against_parts.empty ( ) && against_parts [ 0 ] == "." )
		against_parts.remove ( 0 );

	int32_t common = 0;

	while ( common < from_parts.count ( ) && common < against_parts.count ( ) && from_parts [ common ] == against_parts [ common ] )
		common++;

	for ( int32_t i = common; i < against_parts.count ( ); i++ ) {

		if ( against_parts [ i ] == ".." )
			return false;

		made.add ( made.empty ( ) ? ".." : "/.." );

	}

	for ( int32_t i = common; i < from_parts.count ( ); i++ ) {

		if ( !made.empty ( ) )
			made.letter ( '/' );

		made.add ( from_parts [ i ] );

	}

	if ( made.empty ( ) )
		made.letter ( '.' );

	out = made.take ( );

	return true;

}

bool stock::path_within ( const text& path, const text& folder, text& out ) {

	return path_relative_to ( path, folder, out ) && out != ".." && !out.starts ( "../" );

}

bool stock::path_holds ( const text& folder, const text& path ) {

	text base = path_normalize ( folder );
	text checked = path_normalize ( path );

	if ( checked == base )
		return true;

	return checked.size ( ) > base.size ( ) && checked.starts ( base.get ( ) ) && ( base.ends ( "/" ) || checked [ base.size ( ) ] == '/' );

}

stock::text stock::path_under ( const text& folder, const text& named ) {

	return path_normalize ( folder.empty ( ) || path_is_absolute ( named ) ? named : path_join ( folder, named ) );

}