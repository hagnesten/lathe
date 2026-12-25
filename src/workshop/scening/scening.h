#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/journal/journal.h"

namespace workshop {

	void scening_register ( action_registry& registry );

	bool scening_add ( action_context& at, const action_values& given, action_result& out );

	bool scening_remove ( action_context& at, const action_values& given, action_result& out );

	bool scening_use ( action_context& at, const action_values& given, action_result& out );

	bool scening_list ( action_context& at, const action_values& given, action_result& out );

	bool scening_ready ( const document& doc, stock::text& why );

	stock::text scening_path ( const action_context& at, const char* given );

	uint32_t scening_find ( const document& doc, const stock::text& path );

	stock::text scening_name ( const document& doc, uint32_t scene );

	bool scening_open ( document& doc, const stock::text& path, stock::text& why );

	bool scening_save ( document& doc, stock::text& why );

	bool scening_write ( document& doc, scene_beside& one, stock::text& why );

	bool scening_close ( document& doc, uint32_t scene, stock::text& why );

	void scening_forget ( document& doc, uint32_t scene );

}