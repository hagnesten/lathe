#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "image/picture/picture.h"
#include "image/blending/blending.h"
#include "image/aseprite/reading/reading.h"

#define SHEET_SIDE_MOST 8192
#define SHEET_GRID_MOST 256
#define SHEET_CLIP_CELLS_MOST 1024
#define SHEET_STEPS_MOST 65536
#define SHEET_LAYER_DEPTH_MOST 64

namespace image {

	struct aseprite_step {

		int32_t frame = 0;
		int32_t duration = 100;

	};

	struct aseprite_cell {

		int32_t frame = 0;
		int32_t x = 0;
		int32_t y = 0;
		int32_t duration = 100;

	};

	struct aseprite_clip {

		stock::text name;
		int32_t first = 0;
		int32_t count = 1;
		float rate = 10.0f;
		bool loop = true;
		bool exact = true;
		int32_t from = 0;
		int32_t to = 0;
		uint8_t direction = ASEPRITE_FORWARD;
		int32_t repeat = 0;

	};

	struct aseprite_sheet {

		picture pixels;
		int32_t columns = 1;
		int32_t rows = 1;
		int32_t cell_width = 0;
		int32_t cell_height = 0;
		stock::list < aseprite_cell > cells;
		stock::list < aseprite_clip > clips;

	};

	struct aseprite_order {

		int32_t layer = 0;
		int32_t key = 0;
		int32_t z = 0;

	};

	blend_mode aseprite_blend ( uint16_t mode );

	bool aseprite_layer_shown ( const aseprite_file& file, int32_t layer );

	int32_t aseprite_layer_named ( const aseprite_file& file, const char* name );

	bool aseprite_cel_picture ( const aseprite_file& file, const aseprite_cel& cel, int32_t layer, picture& out );

	void aseprite_tile_draw ( const aseprite_file& file, const aseprite_tileset& set, uint32_t value, const aseprite_cel& cel, picture& onto, int32_t x, int32_t y );

	void aseprite_draw_layer ( const aseprite_file& file, int32_t layer, int32_t frame, int32_t depth, picture& onto );

	void aseprite_draw_children ( const aseprite_file& file, int32_t group, int32_t frame, int32_t depth, picture& onto );

	bool aseprite_compose ( const aseprite_file& file, int32_t frame, int32_t only, picture& out );

	int32_t aseprite_gcd ( int32_t a, int32_t b );

	void aseprite_steps ( const aseprite_file& file, int32_t from, int32_t to, uint8_t direction, int32_t repeat, stock::list < aseprite_step >& out );

	bool aseprite_steady ( const stock::list < aseprite_step >& steps, int64_t& total );

	bool aseprite_clip_plan ( const aseprite_file& file, aseprite_clip& clip, stock::list < aseprite_cell >& cells );

	bool aseprite_sheet_make ( const aseprite_file& file, int32_t only, aseprite_sheet& out, stock::text& why );

	int32_t aseprite_clip_named ( const aseprite_sheet& sheet, const char* name );

	int32_t aseprite_slice_named ( const aseprite_file& file, const char* name );

	bool aseprite_slice_picture ( const aseprite_file& file, const char* name, int32_t only, picture& out, stock::text& why );

}