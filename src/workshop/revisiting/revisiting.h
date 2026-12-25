#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/shelving/shelving.h"
#include "workshop/versioning/versioning.h"

#define REVISITING_NEWEST "HEAD"
#define REVISITING_LISTED 50

namespace workshop {

	void revisiting_register ( action_registry& registry );

	bool revisiting_version_fine ( const stock::text& version, stock::text& why );

	stock::text revisiting_file ( const action_context& at, const char* given );

	bool revisiting_open ( action_context& at, const stock::text& file, changes_state& git, stock::text& inside, action_result& out );

	bool revisiting_read ( action_context& at, const stock::text& file, const stock::text& version, stock::text& letters, action_result& out );

	void revisiting_parse ( const stock::text& said, stock::list < scene_version >& out );

	bool revisiting_list ( action_context& at, const stock::text& file, stock::list < scene_version >& found, action_result& out );

	bool revisiting_compare ( action_context& at, const action_values& given, action_result& out );

	bool revisiting_versions ( action_context& at, const action_values& given, action_result& out );

	bool revisiting_restore ( action_context& at, const action_values& given, action_result& out );

}