#pragma once

#include "content/grids/grids.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "world/curves/curves.h"

#define ROWS_NAME_MOST 256

namespace workshop {

	struct rows_sheet {

		stock::text path;
		stock::text seen;
		int64_t stamp = -1;
		int64_t size = -1;
		content::grid file;
		stock::text problem;
		stock::text find;
		stock::text sought;
		stock::text bent_key;
		stock::text bent_column;
		world::curve bent;
		bool bending = false;

	};

	void rows_register ( action_registry& registry );

	void rows_look ( rows_sheet& sheet );

	bool rows_place ( const action_context& at, const action_values& given, stock::text& out, stock::text& why );

	bool rows_read ( const stock::text& path, content::grid& out, stock::text& why );

	bool rows_open_to_change ( const action_context& at, const action_values& given, stock::text& path, content::grid& out, stock::text& why );

	bool rows_store ( action_context& at, const stock::text& path, const content::grid& made, const char* title, stock::text& why );

	content::grid_kind rows_kind ( const content::grid& of, int32_t column, const stock::text& words );

	bool rows_named ( const content::grid& of, const stock::text& column, stock::text& why );

	bool rows_create ( action_context& at, const action_values& given, action_result& out );

	bool rows_open ( action_context& at, const action_values& given, action_result& out );

	bool rows_list ( action_context& at, const action_values& given, action_result& out );

	bool rows_set ( action_context& at, const action_values& given, action_result& out );

	bool rows_add ( action_context& at, const action_values& given, action_result& out );

	bool rows_remove ( action_context& at, const action_values& given, action_result& out );

	bool rows_column_add ( action_context& at, const action_values& given, action_result& out );

	bool rows_column_remove ( action_context& at, const action_values& given, action_result& out );

}