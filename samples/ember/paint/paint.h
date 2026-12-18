#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "fonts/file/face/face.h"
#include "samples/ember/arena/arena.h"

#define PAINT_FACE 1

namespace ember {

	enum class paint_align : int32_t {

		LEFT,
		CENTER,
		RIGHT

	};

	struct paint_view {

		int32_t width = 0;
		int32_t height = 0;
		float scale = 1.0f;
		float left = 0.0f;
		float top = 0.0f;
		float text = 16.0f;

	};

	paint_view paint_fit ( int32_t width, int32_t height );

	float paint_text_size ( const paint_view& view, float wanted );

	float paint_words ( graphics::canvas& paint, const fonts::face& font, const char* words, float size, float x, float y, paint_align align, const float* color );

	void paint_glow ( graphics::canvas& paint, float x, float y, float radius, const float* inner, const float* outer );

	void paint_arena ( graphics::canvas& paint, const arena& state, float blend, const paint_view& view );

	void paint_hud ( graphics::canvas& paint, const fonts::face& font, const arena& state, const paint_view& view );

	void paint_shade ( graphics::canvas& paint, const paint_view& view, float amount );

}