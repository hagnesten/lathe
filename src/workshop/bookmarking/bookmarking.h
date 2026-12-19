#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define BOOKMARKS_MOST 10
#define BOOKMARKS_FOLDER ".lathe/bookmarks"

namespace workshop {

	struct view_bookmark {

		bool used = false;
		double x = 0.0;
		double y = 0.0;
		double scale = 48.0;
		double pivot [ 3 ] = { 0.0, 0.0, 0.0 };
		double yaw = 0.6;
		double pitch = 0.45;
		double distance = 12.0;

	};

	struct bookmark_set {

		stock::text scene;
		bool read = false;
		view_bookmark marks [ BOOKMARKS_MOST ];

	};

	stock::text bookmarking_file ( const action_context& at );

	void bookmarking_load ( action_context& at );

	bool bookmarking_save ( const action_context& at, stock::text& why );

	void bookmarking_register ( action_registry& registry );

	bool bookmarking_slot ( action_context& at, const action_values& given, int32_t& slot, action_result& out );

	bool bookmarking_set ( action_context& at, const action_values& given, action_result& out );

	bool bookmarking_go ( action_context& at, const action_values& given, action_result& out );

	bool bookmarking_list ( action_context& at, const action_values& given, action_result& out );

	bool bookmarking_key ( const char* chord, int32_t& slot, bool& setting );

}