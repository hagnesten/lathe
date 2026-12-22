#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "maps/map/map.h"

namespace maps {

	bool loading_known ( const stock::text& path );

	bool loading_is_tileset ( const stock::text& path );

	bool loading_bytes ( const stock::text& path, stock::list < uint8_t >& out, stock::text& why );

	stock::text loading_near ( const stock::text& from, const stock::text& written );

	bool loading_parse ( const stock::text& path, const stock::list < uint8_t >& bytes, map_document& out, stock::text& why );

	bool loading_tileset ( const stock::text& map, map_tileset& set, stock::text& why );

	void loading_pictures ( const stock::text& from, map_tileset& set );

	void loading_set_files ( const map_tileset& set, stock::list < stock::text >& out );

	bool map_load ( const stock::text& path, map_document& out, stock::text& why );

	void loading_add ( stock::list < stock::text >& out, const stock::text& relative );

	void loading_side_files ( const stock::text& path, stock::list < stock::text >& out );

}