#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "graphics/post/post.h"

#define GRADING_ROWS 15
#define GRADING_WHITE 6500.0f
#define GRADING_TINT 0.05f
#define GRADING_TABLE_BYTES_MOST 67108864ll

namespace graphics {

	struct grading_table {

		stock::name path;
		gpu::texture strip;
		int32_t size = 0;
		float least [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float scale [ 3 ] = { 1.0f, 1.0f, 1.0f };
		stock::text problem;

	};

	struct grading_rows {

		gpu::texture rows;
		float sent [ GRADING_ROWS * 4 ] = { };
		bool filled = false;

	};

	inline constexpr float grading_cones [ 3 ] [ 3 ] = { { 0.8951f, 0.2664f, -0.1614f }, { -0.7502f, 1.7135f, 0.0367f }, { 0.0389f, -0.0685f, 1.0296f } };
	inline constexpr float grading_lit_cones [ 3 ] [ 3 ] = { { 0.4227253f, 0.4913453f, 0.0273579f }, { 0.0556998f, 0.9615341f, 0.0231838f }, { 0.0213826f, 0.0876419f, 0.9805081f } };

	stock::vector3 grading_white ( float temperature, float tint );

	void grading_seen ( stock::vector3 white, float* cones );

	bool grading_white_find ( const float* light, float& temperature, float& tint );

	void grading_matrix ( const grading_settings& settings, float* out );

	void grading_rows_write ( const grading_settings& settings, const grading_table* table, float* out );

	bool grading_rows_send ( post_drawer& drawer, gpu::commands list, const grading_settings& settings, const grading_table* table, grading_rows& rows );

	void grading_rows_drop ( post_drawer& drawer, grading_rows& rows );

	void grading_table_load ( post_drawer& drawer, gpu::commands list, const stock::text& file, grading_table& table );

}