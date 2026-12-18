#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "graphics/canvas/canvas.h"
#include "fonts/file/face/face.h"

#define CAPTURE_WIDTH 1920
#define CAPTURE_HEIGHT 1080
#define CAPTURE_PAGE 64

namespace program {

	struct capture_scene {

		gpu::texture page;
		stock::list < uint8_t > page_pixels;
		const fonts::face* font = nullptr;
		int32_t width = 0;
		int32_t height = 0;

	};

	bool capture_size ( const char* given, int32_t& width, int32_t& height );

	void capture_page_pixels ( stock::list < uint8_t >& out );

	void capture_showcase ( graphics::canvas& paint, gpu::texture page, const fonts::face* font, int32_t width, int32_t height );

	bool capture_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool capture_frame ( gpu::device on, int32_t width, int32_t height, const fonts::face* font, stock::list < uint8_t >& pixels, stock::text& why );

	bool capture_save ( const char* file, int32_t width, int32_t height, const stock::list < uint8_t >& pixels );

	int32_t capture_run ( const stock::list < stock::text >& arguments );

}