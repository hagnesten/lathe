#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "fonts/file/face/face.h"
#include "code/loader/host/host.h"
#include "gui/game/stage/stage.h"

#define SCREEN_FACE 1u

namespace code {

	struct live_screen {

		graphics::canvas* paint = nullptr;
		const fonts::face* font = nullptr;
		uint32_t face = SCREEN_FACE;
		gui::stage* stage = nullptr;

	};

	void screen_output ( live_screen& screen, module_output& out );

	graphics::shape screen_convert ( const lathe::shape& one );

	void screen_shape ( void* given, const lathe::shape& one );

	void screen_line ( void* given, float x0, float y0, float x1, float y1, float width, const float* color );

	float screen_text ( void* given, const char* words, float size, float x, float y, lathe::align how, const float* color );

	void screen_push ( void* given, const float* affine );

	void screen_pop ( void* given );

	void screen_clip ( void* given, float x, float y, float width, float height );

	void screen_unclip ( void* given );

	void screen_scene ( void* given, const graphics::scene_view& view, float x, float y, float width, float height );

	void screen_picture ( void* given, const module_picture& one );

	void screen_sheaf ( void* given, const graphics::sprite_sheaf& from, const float* affine, const graphics::sheaf_run* runs, int32_t count );

	bool screen_stencil_open ( void* given );

	int32_t screen_stencil_close ( void* given );

	void screen_cut ( void* given, int32_t stencil, bool outside, float edge );

	void screen_coat ( void* given, const graphics::coat_wish* wish );

	bool screen_coarse_open ( void* given, float x, float y, float step, int32_t across, int32_t down );

	void screen_coarse_close ( void* given );

	void screen_lights ( void* given, const graphics::flat_lighting& lighting, float width, float height );

	void screen_mesh ( void* given, const module_mesh& one );

}