#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/patterns/patterns.h"
#include "workshop/actions/actions.h"

#define PATTERNING_COPIED "pattern_member.pattern"
#define PATTERNING_FOLLOWED "every copy already follows its file"

namespace workshop {

	struct pattern_source {

		stock::text path;
		stock::text file;
		stock::text loaded;

	};

	struct pattern_shelf {

		world::pattern_library library;
		stock::list < pattern_source > sources;
		stock::list < int32_t > order;
		stock::list < uint64_t > looped;
		stock::list < stock::text > missing;

	};

	struct pattern_snapshot {

		stock::list < uint64_t > ids;
		stock::list < uint32_t > scenes;
		stock::list < stock::text > texts;

	};

	struct pattern_shown {

		uint64_t entity = 0;
		uint64_t key = 0;
		int32_t steps = -1;
		stock::text path;
		stock::list < stock::text > changed;
		bool copy_changed = false;
		bool scene = false;

	};

	void patterning_register ( action_registry& registry );

	bool patterning_show ( action_context& at, uint64_t id, pattern_shown& out );

	bool patterning_changed ( const pattern_shown& shown, const char* path );

	bool patterning_open ( action_context& at, pattern_shelf& out, stock::text& why, const stock::text& scene = stock::text ( ) );

	bool patterning_take ( const stock::text& root, pattern_shelf& out, const stock::text& path, stock::text& why );

	bool patterning_read ( pattern_shelf& out, const stock::text& path, const stock::text& letters, stock::text& why );

	uint32_t patterning_opened ( action_context& at, const stock::text& path );

	stock::text patterning_live ( action_context& at, uint32_t scene );

	void patterning_follow ( document& doc );

	bool patterning_scenes ( action_context& at, pattern_shelf& out, const stock::text& scene, stock::text& why );

	bool patterning_fits ( action_context& at, const pattern_shelf& shelf, const stock::text& path, uint32_t into, stock::text& why );

	stock::text patterning_home ( action_context& at, uint32_t scene );

	stock::text patterning_circle ( const pattern_shelf& shelf, uint64_t key );

	stock::text patterning_text ( const pattern_shelf& shelf, const char* name );

	bool patterning_store ( action_context& at, pattern_shelf& shelf, stock::text& why );

	void patterning_look ( const document& doc, pattern_snapshot& out );

	void patterning_record ( document& doc, const pattern_snapshot& before );

	stock::text patterning_bare ( uint64_t id );

	void patterning_hold ( world::world& in, world::entity root );

	bool patterning_placement ( const world::world& in, int32_t type );

	bool patterning_held ( const world::world& in, const world::pattern_tag& tag, uint64_t id, const stock::text& path );

	void patterning_split ( const stock::text& overrides, stock::list < stock::text >& out );

	void patterning_tree ( const world::world& in, world::entity root, stock::list < world::entity >& out );

	bool patterning_member ( action_context& at, const action_values& given, world::entity& one, world::pattern_tag& tag, action_result& out );

	bool patterning_named ( action_context& at, const char* path, stock::text& out, stock::text& why );

	bool patterning_make ( action_context& at, const action_values& given, action_result& out );

	bool patterning_place ( action_context& at, const action_values& given, action_result& out );

	bool patterning_apply ( action_context& at, const action_values& given, action_result& out );

	bool patterning_revert ( action_context& at, const action_values& given, action_result& out );

	bool patterning_overrides ( action_context& at, const action_values& given, action_result& out );

	bool patterning_variant ( action_context& at, const action_values& given, action_result& out );

	bool patterning_unpack ( action_context& at, const action_values& given, action_result& out );

	bool patterning_refresh ( action_context& at, const action_values& given, action_result& out );

	bool patterning_used ( const document& doc );

	void patterning_settle ( pattern_shelf& shelf );

	void patterning_fresh ( document& doc, project& game, bool whole, stock::list < world::pattern_file >& out );

}