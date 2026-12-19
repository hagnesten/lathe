#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "fonts/file/face/face.h"
#include "gui/nodes/nodes.h"
#include "gui/style/style.h"
#include "sdk/lathe/lathe.h"

#define STAGE_PRESSES_MOST 32
#define STAGE_CHECK_SHARE 0.625f
#define STAGE_OPEN_LEAST 2

namespace gui {

	struct stage_fit {

		float reference_width = 0.0f;
		float reference_height = 0.0f;
		float match = 0.5f;
		float safe = 0.0f;
		float insets [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

	};

	struct stage {

		context ui;
		theme look = style_game ( );
		theme scaled = style_game ( );
		stage_fit fit;
		float scale = 1.0f;
		float safe_box [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		int32_t safe_at = NODES_NONE;
		pointer_state pointer;
		keyboard_state keys;
		bool fresh = false;
		bool late = false;
		bool building = false;
		int32_t last = NODES_NONE;
		stock::list < stock::text > pressed;

	};

	float stage_scale ( const stage_fit& fit, float width, float height );

	theme stage_scaled ( const theme& look, float scale );

	void stage_safe ( const stage_fit& fit, float width, float height, float* out );

	float stage_length ( const stage& on, float value );

	void stage_begin ( stage& on, const fonts::face* font, uint32_t face, float width, float height );

	void stage_end ( stage& on );

	void stage_paint ( const stage& on, graphics::canvas& paint );

	bool stage_add ( stage& on, const lathe::ui_item& item, lathe::ui_result& out );

	int32_t stage_check ( stage& on, const char* key, const char* words, bool value, int32_t index, bool& clicked );

	int32_t stage_field ( stage& on, const char* key, char* edit, int32_t edit_size, int32_t index, lathe::ui_result& out );

	void stage_set ( stage& on, lathe::ui_property what, const float* values, int32_t count );

	bool stage_press ( stage& on, const char* action );

	void stage_take ( stage& on, stock::list < stock::text >& out );

	void stage_copy_out ( const stock::text& from, char* into, int32_t size );

	bool stage_output_add ( void* given, const lathe::ui_item& item, lathe::ui_result& out );

	void stage_output_set ( void* given, lathe::ui_property what, const float* values, int32_t count );

	bool stage_output_press ( void* given, const char* action );

}