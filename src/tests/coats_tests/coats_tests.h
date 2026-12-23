#pragma once

#include "tests/suite/suite.h"
#include "tests/lineup_tests/lineup_tests.h"
#include "graphics/canvas/canvas.h"

namespace tests {

	struct coats_change {

		lineup_bench* bench = nullptr;
		const char* file = nullptr;
		const char* words = nullptr;
		int32_t frame = 0;
		int32_t heard = 0;

	};

	void coats_wear ( lineup_bench& bench, world::entity one, const char* path, const lathe::vector4& own );

	bool coats_write ( const lineup_bench& bench, const char* name, const char* words );

	bool coats_draw ( lineup_bench& bench, gpu::device on, stock::list < uint8_t >& pixels );

	int32_t coats_differ ( const stock::list < uint8_t >& a, const stock::list < uint8_t >& b, int32_t slack );

	int32_t coats_channel ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y, int32_t channel );

	bool coats_change_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void coats_plain_material_looks_as_without ( check& report );

	void coats_code_paints_sprites_and_shapes ( check& report );

	void coats_numbers_belong_to_one_entity ( check& report );

	void coats_code_knows_the_place ( check& report );

	void coats_knobs_and_pictures_reach_the_code ( check& report );

	void coats_follow_a_changed_file ( check& report );

	void coats_mistake_keeps_the_last_code ( check& report );

	void coats_are_cut_by_stencils ( check& report );

	void coats_draw_in_a_coarse_view ( check& report );

	void coats_material_chooses_the_picture ( check& report );

	void coats_add_light ( check& report );

	void coats_tests ( suite& into );

}