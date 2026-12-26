#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/json/json.h"
#include "maps/map/map.h"

#define LDTK_STACKED_MOST 24
#define LDTK_LEVELS_MOST 4096
#define LDTK_FAR 1.0e300

namespace maps {

	int32_t ldtk_tileset_uid ( const map_document& document, int64_t uid );

	void ldtk_fields ( const stock::json_document& json, int32_t list, stock::list < map_property >& out );

	bool ldtk_tiles ( const stock::json_document& json, int32_t list, const map_layer& base, int32_t tileset, const map_depth& depth, map_document& out, stock::text& why );

	bool ldtk_backdrop ( const stock::json_document& json, int32_t node, int32_t level, map_document& out, stock::text& why );

	void ldtk_depths ( const stock::json_document& json, int32_t list, map_document& out );

	bool ldtk_entity ( const stock::json_document& json, int32_t node, const map_document& document, map_object& made, stock::text& why );

	bool ldtk_layer ( const stock::json_document& json, int32_t node, int32_t level, map_document& out, stock::text& why );

	bool ldtk_level ( const stock::json_document& json, int32_t node, int32_t index, map_document& out, stock::text& why );

	bool ldtk_level_read ( const char* letters, int32_t size, int32_t index, map_document& out, stock::text& why );

	bool ldtk_levels ( const stock::json_document& json, int32_t list, map_document& out, stock::text& why );

	bool ldtk_read ( const char* letters, int32_t size, map_document& out, stock::text& why );

}