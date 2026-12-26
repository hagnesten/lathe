#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "graphics/vision/vision.h"
#include "fonts/file/face/face.h"
#include "fonts/text/spares/spares.h"
#include "gui/nodes/nodes.h"
#include "gui/style/style.h"
#include "gui/skins/skins.h"
#include "gui/game/sheet/sheet.h"
#include "gui/languages/strings/strings.h"
#include "input/remapping/remapping.h"
#include "sdk/lathe/lathe.h"

#define STAGE_PRESSES_MOST 32
#define STAGE_CHECK_SHARE 0.625f
#define STAGE_OPEN_LEAST 2
#define STAGE_FACE_FIRST 16u
#define STAGE_SCREENS_MOST 16
#define STAGE_WORDS_LEAST 0.5f
#define STAGE_WORDS_MOST 3.0f

namespace gui {

	struct stage_steer {

		int32_t dx = 0;
		int32_t dy = 0;
		int32_t order = 0;
		bool confirm = false;
		bool back = false;
		bool menu = false;

	};

	struct stage_font {

		stock::list < uint8_t > bytes;
		fonts::face face;
		bool open = false;
		uint32_t id = 0;

	};

	struct stage_trace {

		int32_t node = NODES_NONE;
		int32_t depth = 0;
		lathe::ui_kind kind = lathe::ui_kind::LABEL;
		stock::text key;
		stock::text words;
		stock::text path;

	};

	struct stage_grip {

		uint64_t widget = 0;
		float x = 0.0f;
		float y = 0.0f;

	};

	struct stage_touchable {

		int32_t node = NODES_NONE;
		lathe::ui_kind kind = lathe::ui_kind::THUMB_BUTTON;
		int32_t action = 0;

	};

	enum class stage_wish_kind : int32_t {

		PRESS,
		FOCUS,
		SLIDE,
		WRITE

	};

	struct stage_wish {

		stage_wish_kind kind = stage_wish_kind::PRESS;
		uint64_t id = 0;
		float amount = 0.0f;
		stock::text words;

	};

	struct stage_long {

		int32_t list = NODES_NONE;
		int32_t inner = NODES_NONE;
		int32_t rows = 0;
		int32_t last = 0;
		float height = 1.0f;

	};

	struct stage_float {

		int32_t node = NODES_NONE;
		bool under = false;

	};

	struct stage_held {

		uint64_t id = 0;
		stock::text group;
		int32_t value = 0;
		float x = 0.0f;
		float y = 0.0f;
		bool moving = false;
		bool steered = false;
		bool dropping = false;
		bool taken = false;
		uint64_t frame = 0;

	};

	struct stage_picture {

		stock::text path;
		bool found = false;

	};

	struct stage_menu {

		uint64_t id = 0;
		stock::text key;
		uint64_t before = 0;
		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		bool seen = false;
		bool taken = false;
		bool closing = false;
		uint64_t pressed = 0;
		double pressed_at = 0.0;
		float pressed_x = 0.0f;
		float pressed_y = 0.0f;

	};

	struct stage_link {

		int32_t node = NODES_NONE;
		stock::text name;
		stock::text words;

	};

	struct stage {
		context ui;
		theme look = style_game ( );
		theme scaled = style_game ( );
		stage_fit fit;
		float device_insets [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		sheet styled;
		stage_font fonts [ SHEET_FONTS_MOST ];
		fonts::spare_fonts spares;
		fonts::face plain;
		uint32_t fonts_made = 0;
		uint32_t face_first = STAGE_FACE_FIRST;
		stock::text sheet_root;
		stock::text sheet_path;
		stock::text sheet_problem;
		int64_t sheet_stamp = 0;
		int64_t sheet_size = -1;
		stock::list < stock::text > font_paths;
		uint64_t font_stamp = 0;
		int64_t sheet_checked = 0;
		int32_t sheet_loads = 0;
		float scale = 1.0f;
		float words = 1.0f;
		float words_next = 1.0f;
		float safe_box [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		int32_t safe_at = NODES_NONE;
		pointer_state pointer;
		keyboard_state keys;
		bool fresh = false;
		bool late = false;
		bool right_fresh = false;
		bool right_late = false;
		bool building = false;
		bool disabled = false;
		int32_t last = NODES_NONE;
		stock::list < stock::text > pressed;
		stage_steer steer;
		uint64_t steered = 0;
		bool steering = false;
		bool backed = false;
		float pointer_was [ 2 ] = { -1.0f, -1.0f };
		bool down_was = false;
		stock::list < stock::text > screens;
		stock::list < uint64_t > steered_below;
		int32_t top_at = NODES_NONE;
		int32_t repeat_dx = 0;
		int32_t repeat_dy = 0;
		double repeat_at = 0.0;
		language_set languages;
		stock::list < stock::text > said;
		stock::text strings_root;
		stock::text strings_folder;
		stock::text strings_language;
		stock::text strings_problem;
		uint64_t strings_stamp = 0;
		int64_t strings_checked = 0;
		bool traced = true;
		stock::list < stage_trace > traces;
		stock::list < int32_t > trace_open;
		input::remap_desk* desk = nullptr;
		bool catching = false;
		stock::list < stage_touchable > touchables;
		stock::list < stage_grip > grips;
		graphics::vision_filter vision;
		lathe::ui_captions captions = lathe::ui_captions::SPEECH;
		stock::list < stock::text > captioned;
		stage_wish wish;
		stock::list < stage_long > lengthy;
		stock::list < stage_float > floats;
		stock::list < stage_picture > prompted;
		stage_held held;
		uint64_t tip_id = 0;
		double tip_since = 0.0;
		bool tip_seen = false;
		stock::text link;
		stock::text plain_words;
		stock::list < stage_link > links;
		stage_menu menu;
		int32_t menu_at = NODES_NONE;
		bool right_was = false;
		bool swallowed = false;

	};

	float stage_scale ( const stage_fit& fit, float width, float height );

	theme stage_scaled ( const theme& look, float scale, float words = 1.0f );

	void stage_safe ( const stage_fit& fit, float width, float height, float* out );

	float stage_length ( const stage& on, float value );

	void stage_use_sheet ( stage& on, sheet& from );

	void stage_spares ( stage& on );

	const fonts::face* stage_plain ( stage& on, const fonts::face* font );

	void stage_begin ( stage& on, const fonts::face* font, uint32_t face, float width, float height );

	void stage_end ( stage& on );

	void stage_paint ( const stage& on, graphics::canvas& paint );

	bool stage_add ( stage& on, const lathe::ui_item& item, lathe::ui_result& out );

	bool stage_close ( stage& on );

	int32_t stage_make ( stage& on, const lathe::ui_item& item, const char* key, bool& clicked, lathe::ui_result& out );

	const char* stage_kind_class ( lathe::ui_kind kind );

	void stage_dress_item ( stage& on, lathe::ui_kind kind, int32_t at );

	void stage_note ( stage& on, const lathe::ui_item& item, const char* key, int32_t at );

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

	void stage_navigate ( stage& on );

	bool stage_live ( const stage& on );

	bool stage_steers ( lathe::ui_kind kind );

	void stage_steered ( stage& on, const lathe::ui_item& item, int32_t at, bool& clicked, lathe::ui_result& out );

	void stage_wished ( stage& on, const lathe::ui_item& item, int32_t at, bool& clicked, lathe::ui_result& out );

	bool stage_screen_open ( const stage& on, const char* name );

	void stage_pop ( stage& on );

	int32_t stage_stack ( stage& on, lathe::ui_verb verb, const char* name );

	int32_t stage_output_stack ( void* given, lathe::ui_verb verb, const char* name );

	const char* stage_say ( stage& on, const char* key, const lathe::ui_argument* given, int32_t given_count, bool counted, int64_t amount );

	const char* stage_language ( stage& on, const char* wanted );

	const char* stage_output_say ( void* given, const char* key, const lathe::ui_argument* arguments, int32_t given_count, bool counted, int64_t amount );

	const char* stage_output_language ( void* given, const char* wanted );

	const char* stage_case ( stage& on, const char* words, bool capitals );

	int32_t stage_order ( stage& on, const char* a, const char* b );

	const char* stage_output_case ( void* given, const char* words, bool capitals );

	int32_t stage_output_order ( void* given, const char* a, const char* b );

}