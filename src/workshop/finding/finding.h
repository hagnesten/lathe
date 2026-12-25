#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define FINDING_MOST 12
#define FINDING_FILES_MOST 4096
#define FINDING_ACTION 0
#define FINDING_ENTITY 1
#define FINDING_FILE 2
#define FINDING_PICK_MOST 64
#define FINDING_SAME 0
#define FINDING_STARTS 1
#define FINDING_HOLDS 2
#define FINDING_KEYWORD 3

namespace workshop {

	struct find_hit {

		int32_t kind = FINDING_ACTION;
		stock::text words;
		stock::text detail;
		stock::text line;
		uint64_t id = 0;
		stock::text path;
		bool ready = true;
		bool asks = false;
		int32_t rank = FINDING_KEYWORD;

	};

	struct finding_setting {

		const char* name = nullptr;
		const char* words = nullptr;
		bool editor = false;
		bool code = false;

	};

	void finding_register ( action_registry& registry );

	bool finding_open ( action_context& at, const action_values& given, action_result& out );

	bool finding_pick ( action_context& at, const action_values& given, action_result& out );

	stock::text finding_within ( const world::type_registry& types, const world::field_record& field );

	void finding_search_for ( const world::world* in, uint32_t scene, const stock::list < stock::text >& files, const find_target& target, const char* query, stock::list < find_hit >& out );

	void finding_files ( const stock::text& root, stock::list < stock::text >& out );

	int32_t finding_rank ( const char* words, const char* query );

	bool finding_fits ( const stock::list < find_hit >& out, int32_t rank );

	void finding_put ( stock::list < find_hit >& out, find_hit& hit );

	void finding_settings ( const char* query, bool project, stock::list < find_hit >& out );

	void finding_setting_add ( const char* query, bool project, const finding_setting& one, stock::list < find_hit >& out );

	void finding_search ( const action_registry& registry, const action_context& at, const world::world* in, uint32_t scene, const stock::text& root, const stock::list < stock::text >& files, const char* query, stock::list < find_hit >& out );

}