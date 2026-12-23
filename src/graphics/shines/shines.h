#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"
#include "graphics/paints/paints.h"

#define SHINES_NONE -1
#define SHINES_MOST 64
#define SHINES_FALLS 1u
#define SHINES_SHADES 2u
#define SHINES_PLACE "built-in light.shade"
#define SHINES_REST "built-in rest of light.shade"

namespace graphics {

	extern const char* const shines_place_source;

	extern const char* const shines_fall_source;

	extern const char* const shines_shade_source;

	struct shine_program {

		paint_program read;
		uint32_t has = 0;

	};

	struct shine_code {

		stock::text path;
		stock::list < stock::text > files;
		gpu::shader pixel;
		gpu::pipeline pipeline;
		stock::text problem;

	};

	struct shine_shelf {

		gpu::device on;
		stock::text root;
		gpu::pipeline_desc plain;
		stock::list < shine_code > codes;

	};

	bool shines_read ( void* context, const char* name, const char* from, stock::text& path, stock::text& source );

	uint32_t shines_functions ( const stock::text& source );

	bool shines_compile ( const stock::text& root, const stock::text& code, shine_program& out );

	void shines_fill ( shine_shelf& shelf, shine_code& made );

	int32_t shines_find ( shine_shelf& shelf, const char* path );

	int32_t shines_reload ( shine_shelf& shelf, const stock::text& path );

	gpu::pipeline shines_pipeline ( const shine_shelf& shelf, int32_t code );

	void shines_drop ( shine_shelf& shelf, shine_code& from );

	void shines_end ( shine_shelf& shelf );

}