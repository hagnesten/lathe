#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "workshop/actions/actions.h"
#include "workshop/comparing/comparing.h"

#define SHELVING_FOLDER ".lathe/states"
#define SHELVING_EXTENSION ".scene"
#define SHELVING_KIND "scene"
#define SHELVING_NAME_MOST 64

namespace workshop {

	struct shelved_state {

		stock::text name;
		int64_t modified = 0;

	};

	struct scene_version {

		stock::text commit;
		stock::text day;
		stock::text message;

	};

	struct shelving_state {

		stock::text compared;
		bool version = false;
		stock::text version_file;
		stock::list < compared_entity > version_base;
		stock::list < scene_version > versions;
		stock::text versions_for;
		int32_t compared_at = -1;
		int32_t compared_steps = -1;
		stock::list < compared_difference > differences;
		stock::list < shelved_state > listed;
		stock::text listed_for;
		bool listed_stale = true;

	};

	stock::text shelving_folder ( const action_context& at );

	bool shelving_name_fine ( const stock::text& name, stock::text& why );

	void shelving_list ( const stock::text& folder, stock::list < shelved_state >& out );

	stock::text shelving_scene_text ( const document& doc );

	bool shelving_load ( const stock::text& folder, const stock::text& name, stock::list < compared_entity >& out, stock::text& why );

	void shelving_stop ( shelving_state& kept );

	bool shelving_now ( const action_context& at, stock::list < compared_entity >& out, stock::text& why );

	bool shelving_split ( const action_context& at, const stock::text& file, const stock::text& letters, stock::list < compared_entity >& out, stock::text& why );

	bool shelving_refresh ( action_context& at, stock::text& why );

	int32_t shelving_depth ( const world::world& in, world::entity one );

	bool shelving_push ( document& doc, journal_op& op );

	void shelving_register ( action_registry& registry );

	bool shelving_ready ( action_context& at, action_result& out );

	bool shelving_save ( action_context& at, const action_values& given, action_result& out );

	bool shelving_states ( action_context& at, const action_values& given, action_result& out );

	bool shelving_compare ( action_context& at, const action_values& given, action_result& out );

	bool shelving_components ( const document& doc, const stock::text& typed, stock::list < stock::text >& only, stock::text& why );

	bool shelving_restore_parts ( document& doc, const stock::list < compared_entity >& saved, const stock::list < stock::text >& only );

	bool shelving_restore_scene ( document& doc, const stock::list < compared_entity >& saved );

	bool shelving_put_back ( action_context& at, const stock::list < compared_entity >& saved, const stock::text& components, const stock::text& called, action_result& out );

	bool shelving_restore ( action_context& at, const action_values& given, action_result& out );

	bool shelving_delete ( action_context& at, const action_values& given, action_result& out );

}