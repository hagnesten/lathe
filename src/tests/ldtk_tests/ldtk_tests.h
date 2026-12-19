#pragma once

#include "tests/suite/suite.h"
#include "stock/strings/text/text.h"
#include "stock/formats/json/json.h"

#define LDTK_TESTS_MUTATIONS 1500

namespace tests {

	void ldtk_tile ( stock::json_writer& to, int32_t x, int32_t y, int32_t tile, int32_t flips );

	void ldtk_layer_head ( stock::json_writer& to, const char* name, const char* kind, int32_t wide, int32_t high, bool tiled );

	void ldtk_floor ( stock::json_writer& to );

	void ldtk_level_head ( stock::json_writer& to, const char* name, int32_t x, int32_t y, int32_t wide, int32_t high );

	void ldtk_project ( bool external, stock::text& project, stock::text& level );

	stock::text ldtk_swapped ( const stock::text& text, const char* from, const char* to );

	void ldtk_reads_levels_layers_and_entities ( check& report );

	void ldtk_reads_external_levels ( check& report );

	void ldtk_refuses_damaged_projects_with_reasons ( check& report );

	void ldtk_survives_mutated_projects ( check& report );

	void ldtk_editor_makes_levels ( check& report );

	void ldtk_tests ( suite& into );

}