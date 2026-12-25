#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define FILING_DELETED ".lathe/deleted"
#define FILING_SIDECAR ".asset"
#define FILING_TRIES 1000

namespace workshop {

	struct file_menu {

		stock::text path;
		stock::text typed_for;
		int32_t typing = 0;
		int32_t sketch = 0;
		bool folder = false;
		bool open = false;
		bool shown = false;
		bool focus = false;
		float x = 0.0f;
		float y = 0.0f;

	};

	void filing_register ( action_registry& registry );

	bool filing_find ( const action_context& at, const char* given, stock::text& path, stock::text& why );

	bool filing_name_fits ( const stock::text& name, stock::text& why );

	bool filing_free ( const stock::text& path, stock::text& why );

	stock::text filing_beside ( const stock::text& path );

	bool filing_move ( const stock::text& from, const stock::text& to, stock::text& why );

	bool filing_copy ( const stock::text& from, const stock::text& to, stock::text& why );

	bool filing_relink ( action_context& at, const stock::text& from, const stock::text& to, stock::text& why );

	bool filing_new ( action_context& at, const action_values& given, action_result& out );

	bool filing_folder ( action_context& at, const action_values& given, action_result& out );

	bool filing_rename ( action_context& at, const action_values& given, action_result& out );

	bool filing_duplicate ( action_context& at, const action_values& given, action_result& out );

	bool filing_delete ( action_context& at, const action_values& given, action_result& out );

	bool filing_restore ( action_context& at, const action_values& given, action_result& out );

}