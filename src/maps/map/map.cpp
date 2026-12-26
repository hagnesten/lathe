#include "maps/map/map.h"
#include "stock/strings/writer/writer.h"

bool maps::map_fail ( const char* what, stock::text& why ) {

	why = stock::text ( what ? what : "the map is damaged" );

	return false;

}

bool maps::map_most ( const char* what, int64_t most, const char* things, stock::text& why ) {

	why = stock::writer ( ).add ( what ).add ( " more than " ).number ( most ).letter ( ' ' ).add ( things ).take ( );

	return false;

}

int32_t maps::map_tileset_of ( const map_document& document, uint32_t gid ) {

	int64_t id = gid & MAP_GID_MASK;
	int32_t found = -1;

	if ( id == 0 )
		return -1;

	for ( int32_t i = 0; i < document.tilesets.count ( ); i++ )
		if ( document.tilesets [ i ].first <= id && ( found < 0 || document.tilesets [ i ].first > document.tilesets [ found ].first ) )
			found = i;

	return found;

}

const maps::map_tile_picture* maps::map_tile_picture_of ( const map_document& document, int32_t set, uint32_t gid ) {

	int64_t id = static_cast < int64_t > ( gid & MAP_GID_MASK ) - document.tilesets [ set ].first;

	const stock::list < map_tile_picture >& pictures = document.tilesets [ set ].pictures;
	int32_t low = 0;
	int32_t high = pictures.count ( );

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;

		if ( pictures [ middle ].id < id )
			low = middle + 1;
		else
			high = middle;

	}

	return low < pictures.count ( ) && pictures [ low ].id == id ? &pictures [ low ] : nullptr;

}

const maps::map_tile* maps::map_tile_of ( const map_document& document, uint32_t gid ) {

	int32_t set = map_tileset_of ( document, gid );

	if ( set < 0 )
		return nullptr;

	int64_t id = static_cast < int64_t > ( gid & MAP_GID_MASK ) - document.tilesets [ set ].first;

	const stock::list < map_tile >& tiles = document.tilesets [ set ].tiles;
	int32_t low = 0;
	int32_t high = tiles.count ( );

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;

		if ( tiles [ middle ].id < id )
			low = middle + 1;
		else
			high = middle;

	}

	return low < tiles.count ( ) && tiles [ low ].id == id ? &tiles [ low ] : nullptr;

}

bool maps::map_cells_fit ( int64_t width, int64_t height, stock::text& why ) {

	if ( width < 0 || height < 0 || width > MAP_SIDE_MOST || height > MAP_SIDE_MOST || width * height > MAP_CELLS_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "a layer is " ).number ( width ).letter ( 'x' ).number ( height ).add ( " cells; Lathe takes layers up to " ).number ( MAP_SIDE_MOST ).add ( " cells a side" ).get ( ) );

		return false;

	}

	return true;

}

void maps::map_tileset_grid ( map_tileset& set ) {

	if ( set.tile_width <= 0 || set.tile_height <= 0 || set.collection )
		return;

	if ( set.columns <= 0 && set.image_width > 0 )
		set.columns = ( set.image_width - 2 * set.margin + set.spacing ) / ( set.tile_width + set.spacing );

	if ( set.count <= 0 && set.columns > 0 && set.image_height > 0 )
		set.count = set.columns * ( ( set.image_height - 2 * set.margin + set.spacing ) / ( set.tile_height + set.spacing ) );

}

const char* maps::map_shape_name ( map_shape shape ) {

	const char* names [ 7 ] = { "rectangle", "ellipse", "point", "polygon", "polyline", "tile", "text" };
	int32_t at = static_cast < int32_t > ( shape );

	return at >= 0 && at < 7 ? names [ at ] : "rectangle";

}

void maps::map_property_add ( stock::list < map_property >& into, const char* name, const char* kind, const char* value ) {

	map_property made;

	made.name = stock::text ( name ? name : "" );
	made.kind = stock::text ( kind && kind [ 0 ] ? kind : "string" );
	made.value = stock::text ( value ? value : "" );
	into.push ( made );

}

const maps::map_property* maps::map_property_find ( const stock::list < map_property >& from, const char* name ) {

	for ( const map_property& one : from )
		if ( name && one.name == name )
			return &one;

	return nullptr;

}