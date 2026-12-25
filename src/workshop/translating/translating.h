#pragma once

#include "gui/languages/strings/strings.h"
#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define TRANSLATING_KEY_MOST 128
#define TRANSLATING_ENDING ".strings"

namespace workshop {

	struct language_file {

		stock::text path;
		stock::text problem;
		gui::language_table table;

	};

	struct language_sheet {

		stock::text folder;
		stock::text main;
		uint64_t stamp = 0;
		stock::list < language_file > files;
		stock::list < stock::text > keys;
		stock::text find;
		stock::text sought;
		stock::text picked;
		bool gaps_only = false;

	};

	void translating_register ( action_registry& registry );

	bool translating_folder ( const action_context& at, stock::text& out, stock::text& why );

	uint64_t translating_stamp ( const stock::text& folder );

	void translating_look ( language_sheet& sheet, const stock::text& folder, const stock::text& main );

	void translating_read ( const stock::text& folder, const stock::text& main, language_sheet& out );

	int32_t translating_file ( const language_sheet& sheet, const char* code );

	const gui::language_string* translating_find ( const language_file& file, const stock::text& key );

	int32_t translating_gaps ( const language_sheet& sheet, const language_file& file );

	bool translating_gap ( const language_sheet& sheet, const stock::text& key );

	uint32_t translating_places ( const gui::language_string& one );

	bool translating_differs ( const language_sheet& sheet, const language_file& file, const stock::text& key );

	bool translating_key ( const stock::text& key, stock::text& why );

	int32_t translating_at ( const stock::text& words, const stock::text& key );

	bool translating_store ( action_context& at, const language_file& file, const stock::text& key, const stock::text& line, stock::text& why );

	bool translating_open ( const action_context& at, language_sheet& out, stock::text& why );

	bool translating_fine ( const language_sheet& sheet, stock::text& why );

	stock::text translating_line ( const gui::language_string& one );

	stock::text translating_put ( const stock::text& words, const stock::text& key, const stock::text& line );

	bool translating_set ( action_context& at, const action_values& given, action_result& out );

	bool translating_remove ( action_context& at, const action_values& given, action_result& out );

	bool translating_add ( action_context& at, const action_values& given, action_result& out );

	bool translating_list ( action_context& at, const action_values& given, action_result& out );

}