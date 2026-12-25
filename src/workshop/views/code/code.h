#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"
#include "workshop/spanning/spanning.h"
#include "graphics/canvas/canvas.h"

#define CODE_TEXT 13.0f
#define CODE_LINE 19.0f
#define CODE_FACE 4u
#define CODE_TABS 30.0f
#define CODE_MARGIN 8.0f
#define CODE_PROBLEM_ROWS 5
#define CODE_POPUP_WIDTH 380.0f
#define CODE_POPUP_ROW 22.0f
#define CODE_WHEEL_LINES 3.0f
#define CODE_FIND_WIDTH 260.0f
#define CODE_CARET 1.5f
#define CODE_POPUP_SHOWN 8
#define CODE_POPUP_ICON 14.0f
#define CODE_CALIPER "Caliper"
#define CODE_CALIPER_KEYS "Tab inserts   Esc closes"
#define CODE_CHECK_PAUSE 600000000ll

namespace workshop {

	struct code_sheet {

		const fonts::face* font = nullptr;
		uint32_t face = 0;
		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;
		float gutter = 0.0f;
		float left = 0.0f;
		float advance = 0.0f;
		float line = 0.0f;
		float letter_height = 0.0f;
		float lift = 0.0f;
		int32_t first = 0;
		int32_t last = 0;

	};

	struct code_hands {

		float y = 0.0f;
		float left = 0.0f;
		float advance = 0.0f;
		float line = 0.0f;
		bool over = false;

	};

	struct suggestion_mark {

		code_tone tone = code_tone::PLAIN;
		gui::glyph shape = gui::glyph::BLANK;

	};

	void views_code ( shell& made );

	void views_code_tabs ( shell& made );

	bool views_code_tab ( shell& made, int32_t index );

	void views_code_problems ( shell& made, bool compact );

	void views_code_find ( shell& made );

	void views_code_editor ( shell& made, float x, float y, float width, float height, uint64_t id );

	bool views_code_press_popup ( shell& made, text_document& doc );

	void views_code_press ( shell& made, text_document& doc, const code_hands& at, bool started, uint64_t id );

	void views_code_share_selection ( shell& made, const text_document& doc );

	int32_t views_code_problem_under ( const shell& made, const text_document& doc, const code_hands& at );

	void views_code_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_code_draw_lines ( const shell& made, const text_document& doc, const code_sheet& on, graphics::canvas& paint );

	void views_code_draw_problems ( const shell& made, const text_document& doc, const code_sheet& on, graphics::canvas& paint );

	void views_code_draw_numbers ( const shell& made, const text_document& doc, const code_sheet& on, graphics::canvas& paint );

	void views_code_draw_suggestions ( shell& made, text_document& doc, const code_sheet& on, graphics::canvas& paint );

	void views_code_draw_hint ( const shell& made, const code_sheet& on, graphics::canvas& paint );

	suggestion_mark views_code_mark ( const suggestion& one );

	void views_code_keys ( shell& made, text_document& doc, float height );

	bool views_code_command ( shell& made, text_document& doc, const stock::text& chord, float height );

	bool views_code_control ( shell& made, text_document& doc, const stock::text& key, bool shift );

	bool views_code_travel ( shell& made, text_document& doc, const stock::text& key, bool control, bool shift, int32_t page );

	void views_code_typed ( shell& made, text_document& doc, const stock::text& typed );

	void views_code_metrics ( const shell& made, float& advance, float& line );

	const fonts::face* views_code_font ( const shell& made, uint32_t& face_id );

	float views_code_gutter ( const shell& made, const text_document& doc );

	text_spot views_code_spot ( const shell& made, const text_document& doc, float left, float top, float px, float py );

	void views_code_span ( const shell& made, const stock::text& line, float advance, line_span& out );

	void views_code_reveal ( shell& made, text_document& doc, float width, float height );

	void views_code_suggest ( shell& made, text_document& doc, bool forced );

	void views_code_accept ( shell& made, text_document& doc );

	void views_code_index ( shell& made );

	int32_t views_code_open ( shell& made, const stock::text& path, int32_t line );

	bool views_code_save ( shell& made, int32_t index );

	void views_code_close ( shell& made, int32_t index );

	void views_code_drop ( shell& made, int32_t index );

	void views_code_check ( shell& made );

	void views_code_keep ( shell& made, int64_t now );

	void views_code_recovered ( shell& made );

	void views_code_merge ( shell& made, const stock::text& path, const code::problems& live );

	void views_code_colors ( shell& made );

	bool views_code_same_file ( const stock::text& a, const stock::text& b );

	void views_code_text ( graphics::canvas& paint, const fonts::face& font, uint32_t face_id, float text, const char* letters, int32_t size, float x, float y, const float* color );

	void views_code_squiggle ( graphics::canvas& paint, float x0, float x1, float y, const float* color );

	void views_code_copy ( shell& made, text_document& doc, bool cut );

	void views_code_paste ( shell& made, text_document& doc );

	void views_code_middle ( shell& made, text_document& doc );

	void views_code_popup_box ( const shell& made, const text_document& doc, float* box );

	void views_code_caliper ( const shell& made, graphics::canvas& paint, const float* box );

	int32_t views_code_popup_rows ( const shell& made );

	void views_code_popup_follow ( shell& made );

	stock::text views_code_spaces ( const stock::text& line, int32_t from, int32_t to, int32_t visual );

}