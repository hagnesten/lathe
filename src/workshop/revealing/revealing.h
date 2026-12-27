#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "workshop/actions/actions.h"
#include "workshop/shell/shell.h"

#define REVEALING_ROWS 17
#define REVEALING_SWATCH 12.0f

namespace workshop {

	struct revealing_row {

		const char* name = nullptr;
		const char* title = nullptr;
		int32_t output = 0;

	};

	extern const revealing_row revealing_rows [ REVEALING_ROWS ];

	void revealing_register ( action_registry& registry );

	bool revealing_pick ( action_context& at, const action_values& given, action_result& out );

	void revealing_view ( int32_t picked, graphics::scene_view& view );

	void revealing_choice ( shell& made );

	stock::text revealing_step_words ( int32_t output, int32_t step );

	bool revealing_keyed ( const shell& made );

	void revealing_key ( shell& made, float x, float y );

}