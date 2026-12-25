#pragma once

#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/translating/translating.h"
#include "world/types/types.h"

namespace workshop {

	struct gathered_text {

		stock::text key;
		stock::text path;
		int32_t line = 0;

	};

	void harvesting_register ( action_registry& registry );

	void harvesting_note ( stock::list < gathered_text >& out, const stock::text& key, const stock::text& path, int32_t line );

	void harvesting_code ( const stock::text& path, const stock::text& words, stock::list < gathered_text >& out );

	bool harvesting_marked ( const world::type_registry& types, const stock::text& named );

	void harvesting_scene ( const world::type_registry& types, const stock::text& path, const stock::text& words, stock::list < gathered_text >& out );

	void harvesting_captions ( const stock::text& path, const stock::text& words, stock::list < gathered_text >& out );

	void harvesting_rows ( const world::type_registry& types, const stock::text& root, stock::list < gathered_text >& out );

	void harvesting_walk ( const world::type_registry& types, const stock::text& root, stock::list < gathered_text >& out );

	stock::text harvesting_words ( const stock::text& key );

	bool harvesting_open ( action_context& at, language_sheet& sheet, stock::list < gathered_text >& found, stock::text& why );

	bool harvesting_add ( action_context& at, const action_values& given, action_result& out );

	bool harvesting_unused ( action_context& at, const action_values& given, action_result& out );

}