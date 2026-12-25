#pragma once

#include "tests/suite/suite.h"
#include "gpu/device/device.h"
#include "fonts/file/face/face.h"

#define TEXT_SCENE_SIZE 64

namespace tests {

	bool text_bar_font ( stock::list < uint8_t >& bytes, fonts::face& font );

	bool text_scene_draw ( gpu::device on, const fonts::face& font, uint8_t* pixels );

	void lookup_finds_what_it_keeps ( check& report );

	void layout_places_glyphs_with_kerning_and_lines ( check& report );

	void layout_runs_right_to_left ( check& report );

	void atlas_packs_each_glyph_once ( check& report );

	void glyphs_draw_text_on_the_reference ( check& report );

	void glyphs_match_vulkan ( check& report );

	void pixel_font_lands_on_whole_pixels ( check& report );

	void text_tests ( suite& into );

}