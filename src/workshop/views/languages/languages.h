#pragma once

#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/shell/shell.h"
#include "workshop/translating/translating.h"

#define LANGUAGES_KEY_WIDTH 200.0f
#define LANGUAGES_CELL_LEAST 150.0f
#define LANGUAGES_CELL_MOST 420.0f
#define LANGUAGES_ADD_WIDTH 180.0f
#define LANGUAGES_ADD_NARROW 128.0f
#define LANGUAGES_EXPORT_WIDTH 96.0f
#define LANGUAGES_BAR_WIDE 860.0f
#define LANGUAGES_SIDE_LEAST 220.0f
#define LANGUAGES_SIDE_MOST 340.0f
#define LANGUAGES_SIDE_SHARE 0.35f
#define LANGUAGES_FORM_WIDTH 64.0f
#define LANGUAGES_COUNTS 201
#define LANGUAGES_AHEAD 4

namespace workshop {

	struct language_entry {

		int32_t key = 0;
		int32_t count = 0;

	};

	void views_languages ( shell& made );

	void views_languages_none ( shell& made, stock::text& wanted );

	void views_languages_bar ( shell& made, float width, stock::text& wanted );

	void views_languages_new ( shell& made, const language_file& main, float width, stock::text& wanted );

	void views_languages_carry ( shell& made );

	void views_languages_header ( shell& made, float cell );

	void views_languages_lines ( shell& made, float cell, stock::text& wanted );

	void views_languages_group ( shell& made, const language_entry& entry );

	void views_languages_line ( shell& made, int32_t at, float cell, stock::text& wanted );

	void views_languages_side ( shell& made, float width, stock::text& wanted );

	void views_languages_words ( shell& made, const language_file& file, const char* form, int32_t index, stock::text& wanted );

	void views_languages_entries ( const language_sheet& sheet, stock::list < language_entry >& out );

	bool views_languages_fits ( const language_sheet& sheet, const stock::text& key );

	int32_t views_languages_prefix ( const stock::text& key );

	bool views_languages_counted ( const language_sheet& sheet, const stock::text& key );

	bool views_languages_speaks ( const language_file& file, int32_t form );

	stock::text views_languages_set ( const language_file& file, const stock::text& key, const stock::text& words, const char* form );

}