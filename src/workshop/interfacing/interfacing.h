#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "graphics/vision/vision.h"
#include "workshop/actions/actions.h"

#define INTERFACING_VISIONS 7

namespace workshop {

	struct vision_look {

		const char* title = "";
		const char* kind = "";
		graphics::vision_kind which = graphics::vision_kind::FULL;
		bool seen = false;

	};

	extern const vision_look interfacing_visions [ INTERFACING_VISIONS ];

	void interfacing_register ( action_registry& registry );

	int32_t interfacing_vision_of ( const graphics::vision_filter& filter );

	bool interfacing_color_vision ( action_context& at, const action_values& given, action_result& out );

	bool interfacing_language ( action_context& at, const action_values& given, action_result& out );

	bool interfacing_text_size ( action_context& at, const action_values& given, action_result& out );

	bool interfacing_captions ( action_context& at, const action_values& given, action_result& out );

}