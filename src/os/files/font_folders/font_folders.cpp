#include "os/files/font_folders/font_folders.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/environment/environment.h"
#include "stock/formats/xml/xml.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void os::font_folders_add ( stock::list < stock::text >& out, const stock::text& path ) {

	if ( path.empty ( ) )
		return;

	stock::text clean = stock::path_normalize ( path );

	if ( !out.has ( clean ) )
		out.push ( clean );

}

stock::text os::font_config_path ( const stock::text& given, const char* prefix, const stock::text& file, const stock::text& xdg, const font_places& places, bool include ) {

	int32_t from = 0;
	int32_t end = given.size ( );

	while ( from < end && ( given [ from ] == ' ' || given [ from ] == '\t' || given [ from ] == '\n' || given [ from ] == '\r' ) )
		from++;

	while ( end > from && ( given [ end - 1 ] == ' ' || given [ end - 1 ] == '\t' || given [ end - 1 ] == '\n' || given [ end - 1 ] == '\r' ) )
		end--;

	stock::text path = given.part ( from, end - from );

	if ( path.empty ( ) )
		return stock::text ( );

	if ( path [ 0 ] == '~' ) {

		if ( places.home.empty ( ) || ( path.size ( ) > 1 && path [ 1 ] != '/' ) )
			return stock::text ( );

		return path.size ( ) > 2 ? stock::path_join ( places.home, path.part ( 2, path.size ( ) - 2 ) ) : places.home;

	}

	if ( prefix && stock::equal ( prefix, "xdg" ) )
		return xdg.empty ( ) ? stock::text ( ) : stock::path_join ( xdg, path );

	if ( stock::path_is_absolute ( path ) )
		return path;

	bool beside = prefix ? stock::equal ( prefix, "relative" ) : include;

	if ( !beside || file.empty ( ) )
		return stock::text ( );

	return stock::path_join ( stock::path_parent ( file ), path );

}

void os::font_config_read ( const char* letters, int32_t size, const stock::text& file, const font_places& places, stock::list < stock::text >& folders, stock::list < stock::text >& includes ) {

	stock::xml_document document;

	if ( !stock::xml_read ( letters, size, document ) || document.nodes.empty ( ) || !stock::equal ( stock::xml_name_of ( document, 0 ), "fontconfig" ) )
		return;

	for ( int32_t child = document.nodes [ 0 ].first; child != XML_NO_NODE; child = document.nodes [ child ].next ) {

		const char* name = stock::xml_name_of ( document, child );
		bool folder = name && stock::equal ( name, "dir" );
		bool include = name && stock::equal ( name, "include" );

		if ( !folder && !include )
			continue;

		stock::writer inner;

		stock::xml_inner_text ( document, child, inner );

		stock::text path = font_config_path ( stock::text ( inner.get ( ), inner.size ( ) ), stock::xml_attribute_of ( document, child, "prefix" ), file, folder ? places.data_home : places.config_home, places, include );

		if ( path.empty ( ) )
			continue;

		if ( folder )
			font_folders_add ( folders, path );
		else
			includes.push ( stock::path_normalize ( path ) );

	}

}

void os::font_config_walk ( const stock::text& given, const font_places& places, int32_t depth, stock::list < stock::text >& folders, stock::list < stock::text >& seen ) {

	stock::text path = stock::path_normalize ( given );

	if ( depth > FONT_FOLDERS_DEPTH_MOST || path.empty ( ) || seen.has ( path ) )
		return;

	seen.push ( path );

	if ( file_is_folder ( path ) ) {

		stock::list < folder_entry > entries;

		folder_list ( path, entries );

		for ( const folder_entry& one : entries )
			if ( !one.folder && !one.name.empty ( ) && one.name [ 0 ] >= '0' && one.name [ 0 ] <= '9' && one.name.ends ( ".conf" ) )
				font_config_walk ( stock::path_join ( path, one.name ), places, depth + 1, folders, seen );

		return;

	}

	stock::list < uint8_t > bytes;
	stock::list < stock::text > includes;

	if ( file_load ( path, bytes ) != file_error::NONE )
		return;

	font_config_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), path, places, folders, includes );

	for ( const stock::text& one : includes )
		font_config_walk ( one, places, depth + 1, folders, seen );

}

os::font_places os::font_places_here ( ) {

	font_places made;
	stock::text given;

	if ( environment_get ( "HOME", given ) && stock::path_is_absolute ( given ) )
		made.home = given;

	if ( environment_get ( "XDG_DATA_HOME", given ) && stock::path_is_absolute ( given ) )
		made.data_home = given;
	else if ( !made.home.empty ( ) )
		made.data_home = stock::path_join ( made.home, ".local/share" );

	if ( environment_get ( "XDG_CONFIG_HOME", given ) && stock::path_is_absolute ( given ) )
		made.config_home = given;
	else if ( !made.home.empty ( ) )
		made.config_home = stock::path_join ( made.home, ".config" );

	return made;

}

#if defined ( _WIN32 )

void os::font_folders ( stock::list < stock::text >& out ) {

	stock::text found;

	out.clear ( );

	if ( folder_fonts ( found ) == file_error::NONE )
		font_folders_add ( out, found );

	if ( environment_get ( "LOCALAPPDATA", found ) && !found.empty ( ) ) {

		stock::writer forward;

		for ( int32_t i = 0; i < found.size ( ); i++ )
			forward.letter ( found [ i ] == '\\' ? '/' : found [ i ] );

		stock::text user = stock::path_join ( forward.take ( ), "Microsoft/Windows/Fonts" );

		if ( file_is_folder ( user ) )
			font_folders_add ( out, user );

	}

}

#elif defined ( __linux__ )

void os::font_folders ( stock::list < stock::text >& out ) {

	font_places places = font_places_here ( );
	stock::list < stock::text > found;
	stock::list < stock::text > seen;
	stock::text config;

	out.clear ( );

	if ( !environment_get ( "FONTCONFIG_FILE", config ) || !stock::path_is_absolute ( config ) )
		config = stock::text ( FONT_FOLDERS_CONFIG );

	font_config_walk ( config, places, 0, found, seen );
	font_folders_add ( found, stock::text ( "/usr/share/fonts" ) );
	font_folders_add ( found, stock::text ( "/usr/local/share/fonts" ) );

	if ( !places.data_home.empty ( ) )
		font_folders_add ( found, stock::path_join ( places.data_home, "fonts" ) );

	if ( !places.home.empty ( ) )
		font_folders_add ( found, stock::path_join ( places.home, ".fonts" ) );

	for ( const stock::text& one : found )
		if ( file_is_folder ( one ) )
			out.push ( one );

}

#endif