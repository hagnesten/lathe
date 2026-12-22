#pragma once

#include "content/kinds/kinds.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define MAKERS_KINDS 3
#define MAKERS_FILE "programs.lines"
#define MAKERS_BROWSE "maker_"
#define MAKERS_PROGRAMS "*.exe"

namespace workshop {

	struct maker_facts {

		content::asset_kind kind = content::asset_kind::NONE;
		const char* name = nullptr;
		const char* title = nullptr;
		const char* note = nullptr;

	};

	extern const maker_facts makers_facts [ MAKERS_KINDS ];

	void makers_register ( action_registry& registry );

	int32_t makers_of ( content::asset_kind kind );

	int32_t makers_named ( const stock::text& name );

	stock::text makers_said ( const action_context& at, content::asset_kind kind );

	bool makers_edit ( action_context& at, const action_values& given, action_result& out );

	bool makers_set ( action_context& at, const action_values& given, action_result& out );

	bool makers_save ( const action_context& at, stock::text& why );

	int32_t makers_load ( action_context& at );

	bool makers_file ( stock::text& out );

}