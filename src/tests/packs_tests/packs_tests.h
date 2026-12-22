#pragma once

#include "tests/suite/suite.h"
#include "graphics/canvas/canvas.h"
#include "graphics/packs/packs.h"
#include "image/picture/picture.h"

#define PACKS_TEST_SIDE 128

namespace tests {

	struct packs_case {

		stock::text root;
		graphics::pack_crew crew;
		bool packs = true;
		int32_t frame = 0;
		stock::list < gpu::format > forms;

	};

	void packs_cloth ( image::picture& out, int32_t across, int32_t down );

	bool packs_make ( const stock::list < image::picture >& levels, image::block_kind kind, graphics::pack_care care, graphics::packed_picture& out );

	bool packs_begin ( check& report, packs_case& one );

	bool packs_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool packs_draw ( check& report, gpu::device on, packs_case& one, int32_t frames, stock::list < uint8_t >& pixels );

	stock::text packs_forms ( const packs_case& one, const char* said );

	int32_t packs_apart ( const stock::list < uint8_t >& a, const stock::list < uint8_t >& b, float& mean );

	void packs_look ( check& report, gpu::device on );

	void packs_files_hold_every_size ( check& report );

	void packs_choose_blocks_a_card_reads ( check& report );

	void packs_crew_makes_the_same_files ( check& report );

	void packs_pictures_change_places_when_ready ( check& report );

	void packs_pictures_match_on_the_graphics_card ( check& report );

	void packs_ship_with_the_game ( check& report );

	void packs_keep_the_numbers_of_bumps ( check& report );

	void packs_tests ( suite& into );

}