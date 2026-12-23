#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gui/game/stage/stage.h"
#include "workshop/actions/actions.h"

#define LOOKING_FACES 8192u
#define LOOKING_CHANNELS 4
#define LOOKING_ZOOM_LEAST 0.02f
#define LOOKING_ZOOM_MOST 64.0f
#define LOOKING_SAMPLE "The quick brown fox jumps over the lazy dog 0123456789"

namespace workshop {

	struct looking_sheet {

		stock::text path;
		stock::text full;
		stock::text problem;
		stock::text sample = stock::text ( LOOKING_SAMPLE );
		gui::stage_font font;
		uint32_t faces = 0;
		int64_t stamp = -1;
		int64_t size = -1;
		int32_t width = 0;
		int32_t height = 0;
		int32_t channel = 0;
		float zoom = 0.0f;
		float moved [ 2 ] = { 0.0f, 0.0f };
		float grab [ 2 ] = { 0.0f, 0.0f };
		bool letters = false;
		bool grabbed = false;

	};

	void looking_register ( action_registry& registry );

	bool looking_takes ( const stock::text& path );

	void looking_clear ( looking_sheet& sheet );

	void looking_look ( looking_sheet& sheet, const project* game );

	stock::text looking_facts ( const looking_sheet& sheet );

	bool looking_show ( action_context& at, const action_values& given, action_result& out );

}