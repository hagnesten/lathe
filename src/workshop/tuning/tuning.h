#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/settings/defaults/defaults.h"
#include "content/settings/ruling/ruling.h"
#include "workshop/actions/actions.h"
#include "workshop/presetting/presetting.h"

#define TUNING_PRESETS "import."
#define TUNING_REFRESH 60
#define TUNING_OTHERS_MOST 6

namespace workshop {

	struct tuning_state {

		stock::text path;
		stock::text read_for;
		uint64_t over = 0;
		int32_t read_at = 0;
		bool folder = false;
		bool moves = false;
		stock::list < content::settled_setting > settled;
		stock::list < content::folder_default > defaults;
		stock::list < content::import_rule > rules;
		stock::text rules_why;
		stock::text ruling;
		stock::text browse;
		preset_file presets;
		bool unused = false;
		stock::list < stock::text > users;
		stock::list < stock::text > uses;
		stock::list < stock::text > missing;
		stock::list < content::asset_setting > notes;
		stock::text noting;
		stock::text typed;
		stock::text lost;
		stock::text sought;
		stock::list < stock::text > others;

	};

	void tuning_register ( action_registry& registry );

	bool tuning_whole ( const stock::text& path );

	content::asset_kind tuning_kind ( const stock::text& path, const char* given );

	bool tuning_places ( const action_context& at, const action_values& given, stock::list < stock::text >& out, stock::text& why );

	bool tuning_write ( action_context& at, const stock::text& place, const stock::list < content::folder_default >& values, stock::text& why );

	bool tuning_activity ( action_context& at, const action_values& given, action_result& out );

	bool tuning_cache ( action_context& at, const action_values& given, action_result& out );

	bool tuning_word ( action_context& at, const action_values& given, action_result& out );

	bool tuning_list ( action_context& at, const action_values& given, action_result& out );

	bool tuning_set ( action_context& at, const action_values& given, action_result& out );

	bool tuning_preset_load ( const action_context& at, const action_values& given, content::asset_kind kind, preset_file& file, action_result& out );

	bool tuning_preset_save ( action_context& at, const action_values& given, action_result& out );

	bool tuning_preset_apply ( action_context& at, const action_values& given, action_result& out );

	bool tuning_preset_delete ( action_context& at, const action_values& given, action_result& out );

	void tuning_read ( const action_context& at, tuning_state& state );

	void tuning_seek ( const action_context& at, tuning_state& state );

	void tuning_links ( const action_context& at, tuning_state& state );

	void tuning_notes ( tuning_state& state );

}