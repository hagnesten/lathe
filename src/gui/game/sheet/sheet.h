#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/lines/lines.h"
#include "gui/style/style.h"
#include "gui/skins/skins.h"

#define SHEET_VERSION 1
#define SHEET_FONTS_MOST 8
#define SHEET_SIZE_MOST 4096.0f
#define SHEET_SCREEN_MOST 16384.0f
#define SHEET_LINE_MOST 64.0f
#define SHEET_TONES 14
#define SHEET_SIZES 6

namespace gui {

	struct stage_fit {

		float reference_width = 0.0f;
		float reference_height = 0.0f;
		float match = 0.5f;
		float safe = 0.0f;
		float insets [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

	};

	struct sheet_steer {

		bool wrap = false;
		stock::text navigate = stock::text ( "ui_move" );
		stock::text confirm = stock::text ( "ui_confirm" );
		stock::text back = stock::text ( "ui_back" );
		stock::text blocks = stock::text ( "game" );
		stock::text menu = stock::text ( "ui_menu" );
		stock::text prompts;
		float push = 0.5f;
		float delay = 0.4f;
		float every = 0.12f;
		float step = 0.1f;

	};

	struct sheet_font {

		stock::text name;
		stock::text path;

	};

	struct sheet {

		theme look = style_game ( );
		stage_fit fit;
		sheet_steer steer;
		stock::list < sheet_font > fonts;
		stock::list < skin > skins;

	};

	bool sheet_read ( const char* letters, int32_t size, sheet& out, stock::text& why );

	bool sheet_line ( const stock::lines_document& document, int32_t line, sheet& out, int32_t& current, stock::text& problem );

	bool sheet_fit_line ( const stock::lines_document& document, int32_t line, stage_fit& out, bool& known, stock::text& problem );

	bool sheet_font_line ( const stock::lines_document& document, int32_t line, sheet& out, bool& known, stock::text& problem );

	bool sheet_look_line ( const stock::lines_document& document, int32_t line, theme& out, bool& known, stock::text& problem );

	bool sheet_class_open ( const stock::lines_document& document, int32_t line, sheet& out, int32_t& current, stock::text& problem );

	bool sheet_class_line ( const stock::lines_document& document, int32_t line, sheet& out, skin& into, stock::text& problem );

	bool sheet_steer_line ( const stock::lines_document& document, int32_t line, sheet_steer& out, bool& known, stock::text& problem );

	bool sheet_color ( const stock::lines_document& document, int32_t line, int32_t from, skin_color& out, int32_t& used, stock::text& problem );

	bool sheet_number ( const stock::lines_document& document, int32_t line, int32_t index, float least, float most, float& out, stock::text& problem );

	const char* sheet_word ( const stock::lines_document& document, int32_t line, int32_t index );

	int32_t sheet_tone ( const char* name );

	int32_t sheet_size ( const char* name );

	float* sheet_size_slot ( theme& look, int32_t which );

	int32_t sheet_state ( const char* name );

	int32_t sheet_color_slot ( const char* name );

	int32_t sheet_font_find ( const sheet& from, const char* name );

}