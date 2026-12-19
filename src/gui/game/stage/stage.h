#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "fonts/file/face/face.h"
#include "gui/nodes/nodes.h"
#include "gui/style/style.h"
#include "gui/skins/skins.h"
#include "gui/game/sheet/sheet.h"
#include "sdk/lathe/lathe.h"

#define STAGE_PRESSES_MOST 32
#define STAGE_CHECK_SHARE 0.625f
#define STAGE_OPEN_LEAST 2
#define STAGE_FACE_FIRST 16u

namespace gui {

	struct stage_font {

		stock::list < uint8_t > bytes;
		fonts::face face;
		bool open = false;
		uint32_t id = 0;

	};

	struct stage {

		context ui;
		theme look = style_game ( );
		theme scaled = style_game ( );
		stage_fit fit;
		sheet styled;
		stage_font fonts [ SHEET_FONTS_MOST ];
		uint32_t fonts_made = 0;
		stock::text sheet_root;
		stock::text sheet_path;
		stock::text sheet_problem;
		int64_t sheet_stamp = 0;
		int64_t sheet_size = -1;
		int64_t sheet_checked = 0;
		int32_t sheet_loads = 0;
		float scale = 1.0f;
		float safe_box [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		int32_t safe_at = NODES_NONE;
		pointer_state pointer;
		keyboard_state keys;
		bool fresh = false;
		bool late = false;
		bool building = false;
		bool disabled = false;
		int32_t last = NODES_NONE;
		stock::list < stock::text > pressed;

	};

	float stage_scale ( const stage_fit& fit, float width, float height );

	theme stage_scaled ( const theme& look, float scale );

	void stage_safe ( const stage_fit& fit, float width, float height, float* out );

	float stage_length ( const stage& on, float value );

	void stage_use_sheet ( stage& on, sheet& from );

	void stage_begin ( stage& on, const fonts::face* font, uint32_t face, float width, float height );

	void stage_end ( stage& on );

	void stage_paint ( const stage& on, graphics::canvas& paint );

	bool stage_add ( stage& on, const lathe::ui_item& item, lathe::ui_result& out );

	const char* stage_kind_class ( lathe::ui_kind kind );

	void stage_dress ( stage& on, int32_t at, int32_t which );

	bool stage_style ( stage& on, const char* name );

	int32_t stage_check ( stage& on, const char* key, const char* words, bool value, int32_t index, bool& clicked );

	int32_t stage_field ( stage& on, const char* key, char* edit, int32_t edit_size, int32_t index, lathe::ui_result& out );

	void stage_set ( stage& on, lathe::ui_property what, const float* values, int32_t count );

	bool stage_press ( stage& on, const char* action );

	void stage_take ( stage& on, stock::list < stock::text >& out );

	void stage_copy_out ( const stock::text& from, char* into, int32_t size );

	bool stage_output_add ( void* given, const lathe::ui_item& item, lathe::ui_result& out );

	void stage_output_set ( void* given, lathe::ui_property what, const float* values, int32_t count );

	bool stage_output_press ( void* given, const char* action );

	bool stage_output_style ( void* given, const char* name );

}