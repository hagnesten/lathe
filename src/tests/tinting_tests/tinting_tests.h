#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "models/model/model.h"
#include "stock/containers/list/list.h"

#define TINTING_FRAMES 6
#define TINTING_COUNT 3

namespace tests {

	void tinting_square ( float left, float right, models::model& out );

	void tinting_hues ( models::model& of, const float* left, const float* right );

	bool tinting_save ( const materials_case& one, const char* name, const models::model& from );

	bool tinting_files ( const materials_case& one, models::model& from );

	bool tinting_arm ( const materials_case& one );

	void tinting_thing ( materials_case& one, int32_t at, const char* file, float across, float down, float away );

	bool tinting_draw ( check& report, gpu::device on, materials_case& one, int32_t at, stock::list < uint8_t > ( &pixels ) [ TINTING_COUNT ], int32_t frames );

	void tinting_same ( check& report, const char* what, const stock::list < uint8_t > ( &pixels ) [ TINTING_COUNT ] );

	void tinting_multiplies_the_color_of_a_model ( check& report );

	void tinting_runs_smoothly_between_points ( check& report );

	void tinting_cuts_holes_and_their_shadows ( check& report );

	void tinting_stays_on_a_model_bent_by_bones ( check& report );

	void tinting_shows_in_traced_mirrors ( check& report );

	void tinting_colors_light_thrown_in_mirrors ( check& report );

	void tinting_reaches_the_code_of_a_material ( check& report );

	void tinting_shows_in_stills ( check& report );

	void tinting_shows_in_tiles ( check& report );

	void tinting_matches_on_the_graphics_card ( check& report );

	void tinting_tests ( suite& into );

}