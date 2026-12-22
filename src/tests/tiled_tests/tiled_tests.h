#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/xml/xml.h"
#include "stock/formats/json/json.h"
#include "maps/map/map.h"

#define TILED_TESTS_MUTATIONS 1500

namespace tests {

	void tiled_sample ( maps::map_document& out, bool infinite );

	stock::text tiled_cells_text ( const stock::list < uint32_t >& cells, int64_t from, int32_t wide, int32_t high, int32_t stride, const char* encoding, const char* compression );

	void tiled_xml_properties ( stock::xml_writer& to, const stock::list < maps::map_property >& given );

	void tiled_xml_tileset ( stock::xml_writer& to, const maps::map_tileset& set, bool head );

	void tiled_xml_data ( stock::xml_writer& to, const maps::map_layer& layer, const char* encoding, const char* compression, bool chunks );

	void tiled_xml_layers ( stock::xml_writer& to, const maps::map_document& map, int32_t parent, const char* encoding, const char* compression, bool chunks );

	stock::text tiled_tmx ( const maps::map_document& map, const char* encoding, const char* compression, bool chunks );

	stock::text tiled_tsx ( const maps::map_tileset& set );

	void tiled_json_properties ( stock::json_writer& to, const stock::list < maps::map_property >& given );

	void tiled_json_tileset ( stock::json_writer& to, const maps::map_tileset& set );

	void tiled_json_layers ( stock::json_writer& to, const maps::map_document& map, int32_t parent, const char* encoding, const char* compression, bool chunks );

	stock::text tiled_tmj ( const maps::map_document& map, const char* encoding, const char* compression, bool chunks );

	bool tiled_same ( const maps::map_document& a, const maps::map_document& b, stock::text& why );

	void tiled_reads_tmx_in_every_encoding ( check& report );

	void tiled_reads_tmj_in_every_encoding ( check& report );

	void tiled_reads_infinite_maps_by_chunks ( check& report );

	void tiled_loads_external_tilesets_and_side_files ( check& report );

	void tiled_refuses_damaged_maps_with_reasons ( check& report );

	void tiled_survives_mutated_maps ( check& report );

	void tiled_cells_flip_and_keep_their_flips ( check& report );

	void tiled_editor_makes_tile_maps_and_objects ( check& report );

	void tiled_lays_out_tiles_with_their_own_pictures ( check& report );

	void tiled_tests ( suite& into );

}