#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/json/json.h"
#include "maps/map/map.h"

namespace maps {

	const char* tmj_text ( const stock::json_document& json, int32_t node, const char* name );

	double tmj_real ( const stock::json_document& json, int32_t node, const char* name, double fallback );

	int64_t tmj_whole ( const stock::json_document& json, int32_t node, const char* name, int64_t fallback, int64_t least, int64_t most );

	bool tmj_truth ( const stock::json_document& json, int32_t node, const char* name, bool fallback );

	stock::text tmj_value ( const stock::json_document& json, int32_t node );

	void tmj_properties ( const stock::json_document& json, int32_t node, stock::list < map_property >& out );

	bool tmj_tiles ( const stock::json_document& json, int32_t node, map_tileset& out, stock::text& why );

	bool tmj_tileset ( const stock::json_document& json, int32_t node, map_tileset& out, stock::text& why );

	bool tmj_cells ( const stock::json_document& json, int32_t layer, int32_t node, int64_t count, stock::list < uint32_t >& out, stock::text& why );

	bool tmj_tile_layer ( const stock::json_document& json, int32_t node, map_layer& made, stock::text& why );

	bool tmj_object ( const stock::json_document& json, int32_t node, map_object& out, stock::text& why );

	bool tmj_points ( const stock::json_document& json, int32_t node, stock::list < map_point >& out );

	bool tmj_layers ( const stock::json_document& json, int32_t list, int32_t parent, int32_t depth, map_document& out, stock::text& why );

	bool tmj_read ( const char* letters, int32_t size, map_document& out, stock::text& why );

	bool tj_read ( const char* letters, int32_t size, map_object& out, map_tileset& set, stock::text& why );

	bool tsj_read ( const char* letters, int32_t size, map_tileset& out, stock::text& why );

}