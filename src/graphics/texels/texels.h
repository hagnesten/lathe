#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/vectors/vectors.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"
#include "graphics/meshes/meshes.h"
#include "graphics/sampling/sampling.h"

#define TEXELS_SHEET 2048
#define TEXELS_PALETTES 64
#define TEXELS_INSTANCE_BYTES 112
#define TEXELS_INSTANCE_ROWS 7
#define TEXELS_DRAW_DATA 80
#define TEXELS_PICTURES 2
#define TEXELS_NEAR 0.5f
#define TEXELS_EYE_BEHIND 10000.0f
#define TEXELS_WIDENING_LEAST 0.000001f
#define TEXELS_MARK 1

namespace graphics {

	extern const char* const texel_source;

	enum class texel_part : int32_t {

		COLOR,
		MARKS

	};

	struct texel_look {

		float pixels = 16.0f;
		stock::text palette;
		float outline [ 4 ] = { };

	};

	struct texel_view {

		stock::vector3 right;
		stock::vector3 up;
		stock::vector3 forward;

	};

	struct texel_reach {

		float low [ 3 ] = { };
		float high [ 3 ] = { };

	};

	struct texel_cell {

		int32_t item = 0;
		int32_t palette = -1;
		int32_t x = 0;
		int32_t y = 0;
		int32_t left = 0;
		int32_t bottom = 0;
		int32_t width = 0;
		int32_t height = 0;
		float near = 0.0f;
		float far = 0.0f;

	};

	struct texel_palette {

		stock::text file;
		stock::text problem;
		int32_t count = 0;
		int64_t used = 0;

	};

	struct texel_state {

		bool ready = false;
		stock::text problem;
		gpu::shader vertex;
		gpu::shader pixel;
		gpu::bind_layout layouts [ 4 ];
		sampled_pipeline cards;
		sampled_pipeline marks;
		gpu::texture color;
		gpu::texture depth;
		gpu::texture palette_rows;
		gpu::bind_set pictures;
		stock::list < texel_palette > palettes;
		stock::list < uint8_t > palette_pixels;
		bool palettes_changed = false;
		int64_t clock = 0;
		stock::list < texel_cell > cells;
		stock::list < mesh_item > plain;

	};

	bool texels_begin ( texel_state& state, gpu::device on );

	void texels_end ( texel_state& state, gpu::device on );

	stock::text texels_palette_file ( const stock::text& root, const stock::text& palette );

	bool texels_palette ( const stock::text& root, const stock::text& palette, stock::list < uint32_t >& out, stock::text& why );

	int32_t texels_palette_row ( texel_state& state, const stock::text& root, const stock::text& palette );

	void texels_palette_fill ( texel_state& state, int32_t row );

	int32_t texels_reload ( texel_state& state, const stock::text& path );

	texel_view texels_view ( const float* view_projection );

	bool texels_reach ( const mesh_drawer& drawer, const texel_view& seen, const mesh_item& item, texel_reach& out );

	bool texels_shown ( const float* view_projection, const texel_view& seen, const mesh_item& item, const texel_reach& reach );

	void texels_cells ( texel_state& state, const mesh_drawer& drawer, const float* view_projection, const stock::list < mesh_item >& items, const stock::list < texel_look >& looks );

	void texels_matrix ( const texel_view& seen, const mesh_item& item, float pixels, const texel_cell& cell, float* out );

	void texels_snap ( const float* view_projection, const double* origin, stock::list < mesh_item >& items, const stock::list < texel_look >& looks );

	bool texels_pass ( texel_state& state, mesh_drawer& drawer, gpu::commands list, const float* view_projection, const float* eye, const mesh_light& light, const stock::list < mesh_item >& items, const stock::list < texel_look >& looks );

	bool texels_draw ( texel_state& state, mesh_drawer& drawer, gpu::commands list, texel_part part, const float* view_projection, const float* eye, const mesh_item* items, const texel_look* looks );

}