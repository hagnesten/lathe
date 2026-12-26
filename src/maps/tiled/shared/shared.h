#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "maps/map/map.h"

#define TILED_REACH ( 1ll << 30 )

namespace maps {

	struct tiled_chunk {

		int64_t x = 0;
		int64_t y = 0;
		int64_t width = 0;
		int64_t height = 0;

	};

	bool tiled_chunks_fit ( const stock::list < tiled_chunk >& chunks, map_layer& made, stock::text& why );

	void tiled_chunk_put ( const tiled_chunk& chunk, const stock::list < uint32_t >& cells, map_layer& made );

	bool tiled_object_fine ( const map_object& made, stock::text& why );

	bool tiled_tileset_fine ( map_tileset& made, stock::text& why );

	bool tiled_picture_add ( map_tileset& made, map_tile_picture& one, int64_t left, int64_t top, int64_t wide, int64_t high, stock::text& why );

	bool tiled_tile_add ( map_tileset& made, map_tile& one, stock::text& why );

	void tiled_properties_under ( const stock::list < map_property >& from, stock::list < map_property >& into );

	void tiled_object_under ( const map_object& from, map_object& into );

	bool tiled_tileset_room ( const map_document& document, int64_t first, stock::text& why );

	bool tiled_document_fine ( map_document& made, stock::text& why );

}