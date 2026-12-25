#pragma once

#include "gui/languages/trading/po/po.h"
#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/translating/translating.h"

#define EXCHANGING_BROWSE "languages_"

namespace workshop {

	enum class exchange_kind : int32_t {

		NONE,
		PO,
		XLIFF,
		SHEET

	};

	struct exchange_count {

		int32_t changed = 0;
		int32_t unknown = 0;

	};

	void exchanging_register ( action_registry& registry );

	exchange_kind exchanging_kind ( const stock::text& path );

	stock::text exchanging_place ( const action_context& at, const char* named );

	bool exchanging_export ( action_context& at, const action_values& given, action_result& out );

	bool exchanging_import ( action_context& at, const action_values& given, action_result& out );

	bool exchanging_take ( action_context& at, const language_sheet& sheet, gui::trade_file& from, exchange_count& count, stock::text& why );

	bool exchanging_read ( exchange_kind kind, const stock::text& words, stock::list < gui::trade_file >& out, stock::text& why );

	void exchanging_key ( const language_sheet& sheet, gui::trade_unit& one );

	void exchanging_fill ( const gui::language_string* own, gui::language_string& said );

	bool exchanging_same ( const gui::language_string& a, const gui::language_string& b );

	stock::text exchanging_merge ( const stock::text& words, const gui::language_table& changed );

}