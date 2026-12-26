#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "ink/drawing/drawing.h"

#define EFFECTS_BOX_LEAST 2.0f
#define EFFECTS_REACH 3.0f
#define EFFECTS_BLUR_MOST 256.0f
#define EFFECTS_SPREAD_MOST 256
#define EFFECTS_CURVE 256

namespace ink {

	struct paint_layer {

		stock::list < float > pixels;

	};

	struct effect_work {

		stock::list < paint_layer > made;
		paint_layer from;
		paint_layer under;
		stock::list < float > line;
		stock::list < float > spare;
		stock::list < float > weights;
		stock::list < float > sums;

	};

	void effects_run ( const effect& with, float scale_x, float scale_y, int32_t width, int32_t height, paint_layer& into, effect_work& work );

	void effects_take ( const effect_step& step, int32_t which, const paint_layer& source, effect_work& work, paint_layer& out );

	void effects_light ( paint_layer& of, bool inward );

	void effects_step ( const effect_step& step, float scale_x, float scale_y, int32_t width, int32_t height, const paint_layer& source, effect_work& work, paint_layer& out );

	void effects_blur ( float across, float down, int32_t width, int32_t height, effect_work& work, paint_layer& of );

	void effects_blur_lines ( float sigma, int32_t count, int32_t lanes, float* line, float* spare, effect_work& work );

	void effects_box ( int32_t before, int32_t after, int32_t count, int32_t lanes, const float* from, float* to, stock::list < float >& sums );

	void effects_spread ( bool thick, int32_t across, int32_t down, int32_t width, int32_t height, effect_work& work, paint_layer& of );

	void effects_move ( float across, float down, int32_t width, int32_t height, const paint_layer& from, paint_layer& out );

	void effects_colors ( const effect_step& step, paint_layer& of );

	void effects_join ( const effect_step& step, const paint_layer& under, paint_layer& of );

}