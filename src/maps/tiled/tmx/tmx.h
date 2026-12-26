#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/xml/xml.h"
#include "maps/map/map.h"

namespace maps {

	const char* tmx_text ( const stock::xml_document& xml, int32_t node, const char* name );

	double tmx_real ( const stock::xml_document& xml, int32_t node, const char* name, double fallback );

	int64_t tmx_whole ( const stock::xml_document& xml, int32_t node, const char* name, int64_t fallback );

	bool tmx_number ( const char* letters, double& out );

	bool tmx_color ( const char* letters, float* rgba );

	void tmx_properties ( const stock::xml_document& xml, int32_t node, const char* prefix, int32_t depth, stock::list < map_property >& out );

	bool tmx_points ( const char* letters, stock::list < map_point >& out );

	bool tmx_tiles ( const stock::xml_document& xml, int32_t node, map_tileset& out, stock::text& why );

	bool tmx_tileset ( const stock::xml_document& xml, int32_t node, map_tileset& out, stock::text& why );

	bool tmx_cells ( const stock::xml_document& xml, int32_t node, int64_t count, stock::list < uint32_t >& out, stock::text& why );

	bool tmx_tile_layer ( const stock::xml_document& xml, int32_t node, map_layer& made, stock::text& why );

	bool tmx_object ( const stock::xml_document& xml, int32_t node, map_object& out, stock::text& why );

	void tmx_layer_common ( const stock::xml_document& xml, int32_t node, map_layer& made );

	bool tmx_layers ( const stock::xml_document& xml, int32_t node, int32_t parent, int32_t depth, map_document& out, stock::text& why );

	bool tmx_read ( const char* letters, int32_t size, map_document& out, stock::text& why );

	bool tx_read ( const char* letters, int32_t size, map_object& out, map_tileset& set, stock::text& why );

	bool tsx_read ( const char* letters, int32_t size, map_tileset& out, stock::text& why );

}