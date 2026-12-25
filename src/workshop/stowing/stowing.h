#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/project/project.h"

#define STOWING_FOLDER "Starters"
#define STOWING_MOST 32

namespace workshop {

	struct stowed_starter {

		stock::text name;
		stock::text folder;

	};

	void stowing_register ( action_registry& registry );

	bool stowing_run ( action_context& at, const action_values& given, action_result& out );

	void stowing_list ( const stock::text& root, stock::list < stowed_starter >& out );

	bool stowing_save ( const project& from, const stock::text& root, const stock::text& name, stock::text& why );

	bool stowing_make ( const stowed_starter& from, const stock::text& folder, const stock::text& name, stock::text& project_file, stock::text& why );

	bool stowing_free ( const stock::text& home, const stock::text& name, stock::text& why );

	bool stowing_leaves ( const stock::text& name );

	bool stowing_copy ( const stock::text& from, const stock::text& to, stock::text& why );

	bool stowing_name ( const stock::text& folder, const stock::text& before, project& made, const stock::text& name, stock::text& project_file, stock::text& why );

}