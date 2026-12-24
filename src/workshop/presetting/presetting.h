#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define PRESETS_FOLDER "presets"
#define PRESETS_EXTENSION ".presets"
#define PRESETS_KIND "presets"

namespace workshop {

	struct preset_record {

		stock::text name;
		stock::text lines;

	};

	struct preset_file {

		stock::text type;
		stock::text fallback;
		stock::list < preset_record > presets;

	};

	struct presetting_state {

		stock::list < preset_file > files;
		stock::text read_for;
		bool stale = true;
		stock::text typed;
		stock::text chosen;
		stock::list < stock::text > folded;

	};

	stock::text presetting_folder ( const action_context& at );

	stock::text presetting_path ( const stock::text& folder, const stock::text& type );

	bool presetting_parse ( const char* letters, int32_t size, preset_file& out );

	stock::text presetting_write ( const preset_file& file );

	bool presetting_load ( const stock::text& folder, const stock::text& type, preset_file& out );

	bool presetting_store ( const stock::text& folder, const preset_file& file, stock::text& why );

	void presetting_list ( const stock::text& folder, stock::list < preset_file >& out );

	int32_t presetting_find ( const preset_file& file, const stock::text& name );

	stock::text presetting_strip ( const stock::text& captured );

	stock::text presetting_place ( const stock::text& lines, uint64_t id );

	bool presetting_put ( document& doc, uint64_t id, const stock::text& type, const stock::text& lines );

	bool presetting_apply_default ( action_context& at, uint64_t id, const char* type );

	void presetting_register ( action_registry& registry );

	bool presetting_ready ( action_context& at, const action_values& given, stock::text& type, stock::text& name, bool named, action_result& out );

	bool presetting_save ( action_context& at, const action_values& given, action_result& out );

	bool presetting_apply ( action_context& at, const action_values& given, action_result& out );

	bool presetting_default ( action_context& at, const action_values& given, action_result& out );

	bool presetting_delete ( action_context& at, const action_values& given, action_result& out );

	bool presetting_presets ( action_context& at, const action_values& given, action_result& out );

}