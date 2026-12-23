#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/device/device.h"
#include "graphics/sprites/sprites.h"
#include "fonts/raster/atlas/atlas.h"
#include "fonts/text/layout/layout.h"

namespace graphics {

	struct glyph_drawer {

		gpu::device on;
		sprite_drawer sprites;
		fonts::glyph_atlas atlas;
		stock::list < gpu::texture > pages;
		int32_t missing = 0;
		stock::text problem;

	};

	bool glyphs_begin ( glyph_drawer& drawer, gpu::device on, gpu::format target );

	void glyphs_end ( glyph_drawer& drawer );

	bool glyphs_page ( glyph_drawer& drawer, int32_t page );

	bool glyphs_add ( glyph_drawer& drawer, const fonts::face& font, uint32_t face_id, float size, const fonts::text_layout& layout, float x, float y, const float* color, int32_t layer );

	bool glyphs_upload ( glyph_drawer& drawer, gpu::commands list );

	bool glyphs_draw ( glyph_drawer& drawer, gpu::commands list, const float* camera );

	bool glyphs_prepare ( glyph_drawer& drawer );

	bool glyphs_draw_span ( glyph_drawer& drawer, gpu::commands list, const float* camera, int32_t first, int32_t count, const stencil_cut* cut = nullptr );

	void glyphs_clear ( glyph_drawer& drawer );

}