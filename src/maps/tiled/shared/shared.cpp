#include "maps/tiled/shared/shared.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/writer/writer.h"

bool maps::tiled_chunks_fit ( const stock::list < tiled_chunk >& chunks, map_layer& made, stock::text& why ) {

	int64_t left = TILED_REACH;
	int64_t top = TILED_REACH;
	int64_t right = -TILED_REACH;
	int64_t bottom = -TILED_REACH;

	for ( const tiled_chunk& one : chunks ) {

		if ( !map_cells_fit ( one.width, one.height, why ) )
			return false;

		if ( one.x < -TILED_REACH || one.y < -TILED_REACH || one.x > TILED_REACH || one.y > TILED_REACH )
			return map_fail ( "a chunk of an infinite layer is out of range", why );

		left = stock::min ( left, one.x );
		top = stock::min ( top, one.y );
		right = stock::max ( right, one.x + one.width );
		bottom = stock::max ( bottom, one.y + one.height );

	}

	if ( chunks.empty ( ) ) {

		left = right = 0;
		top = bottom = 0;

	}

	if ( !map_cells_fit ( right - left, bottom - top, why ) )
		return false;

	made.x = static_cast < int32_t > ( left );
	made.y = static_cast < int32_t > ( top );
	made.width = static_cast < int32_t > ( right - left );
	made.height = static_cast < int32_t > ( bottom - top );
	made.cells.fill ( made.width * made.height, 0 );

	return true;

}

void maps::tiled_chunk_put ( const tiled_chunk& chunk, const stock::list < uint32_t >& cells, map_layer& made ) {

	int64_t start = ( chunk.y - made.y ) * made.width + chunk.x - made.x;

	for ( int64_t row = 0; row < chunk.height; row++ )
		for ( int64_t column = 0; column < chunk.width; column++ )
			made.cells [ static_cast < int32_t > ( start + row * made.width + column ) ] = cells [ static_cast < int32_t > ( row * chunk.width + column ) ];

}

bool maps::tiled_object_fine ( const map_object& made, stock::text& why ) {

	if ( made.x == made.x && made.y == made.y && made.width >= 0.0 && made.height >= 0.0 )
		return true;

	why = stock::writer ( ).add ( "object " ).number ( made.id ).add ( " has a place or size that is not a number" ).take ( );

	return false;

}

bool maps::tiled_tileset_fine ( map_tileset& made, stock::text& why ) {

	if ( !made.collection && ( made.tile_width <= 0 || made.tile_height <= 0 ) ) {

		why = stock::writer ( ).add ( "tileset " ).add ( made.name ).add ( " has no tile size" ).take ( );

		return false;

	}

	stock::sort_stable ( made.pictures, [ ] ( const map_tile_picture& a, const map_tile_picture& b ) { return a.id < b.id; } );
	map_tileset_grid ( made );

	return true;

}

bool maps::tiled_picture_add ( map_tileset& made, map_tile_picture& one, int64_t wide, int64_t high, stock::text& why ) {

	if ( made.pictures.count ( ) >= MAP_PICTURES_MOST )
		return map_most ( "a tileset has", MAP_PICTURES_MOST, "pictures", why );

	one.cut = ( wide > 0 && wide != one.width ) || ( high > 0 && high != one.height );
	made.pictures.push ( stock::move ( one ) );

	return true;

}

bool maps::tiled_tileset_room ( const map_document& document, int64_t first, stock::text& why ) {

	if ( document.tilesets.count ( ) >= MAP_TILESETS_MOST )
		return map_most ( "the map has", MAP_TILESETS_MOST, "tilesets", why );

	if ( first < 1 || first > MAP_GID_MASK )
		return map_fail ( "a tileset's first gid is not a number from 1", why );

	return true;

}

bool maps::tiled_document_fine ( map_document& made, stock::text& why ) {

	map_level level;

	if ( !( made.orientation == "orthogonal" ) && !( made.orientation == "isometric" ) && !( made.orientation == "hexagonal" ) ) {

		why = stock::writer ( ).add ( "the map is " ).add ( made.orientation ).add ( "; Lathe reads orthogonal, isometric and hexagonal maps" ).take ( );

		return false;

	}

	if ( made.tile_width <= 0 || made.tile_height <= 0 )
		return map_fail ( "the map has no tile size", why );

	int64_t width = static_cast < int64_t > ( made.width ) * made.tile_width;
	int64_t height = static_cast < int64_t > ( made.height ) * made.tile_height;

	if ( width > TILED_REACH || height > TILED_REACH )
		return map_fail ( "the map is larger than a billion pixels a side", why );

	level.width = static_cast < int32_t > ( width );
	level.height = static_cast < int32_t > ( height );
	made.levels.push ( level );

	return true;

}