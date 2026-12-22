#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/links/links.h"
#include "content/replacing/replacing.h"
#include "workshop/actions/actions.h"

namespace workshop {

	void linking_register ( action_registry& registry );

	bool linking_read ( action_context& at, content::asset_links& own, content::asset_links*& out, stock::text& why );

	bool linking_beside ( action_context& at, const action_values& given, action_result& out, bool users );

	bool linking_uses ( action_context& at, const action_values& given, action_result& out );

	bool linking_users ( action_context& at, const action_values& given, action_result& out );

	bool linking_replace ( action_context& at, const action_values& given, action_result& out );

	bool linking_replace_scene ( action_context& at, const content::asset_links& links, const content::link_file& one, const content::replace_plan& plan, content::replace_count& count, stock::text& why );

	bool linking_unused ( action_context& at, const action_values& given, action_result& out );

	bool linking_missing ( action_context& at, const action_values& given, action_result& out );

	bool linking_check ( action_context& at, const action_values& given, action_result& out );

	bool linking_held ( action_context& at, const action_values& given, action_result& out );

}