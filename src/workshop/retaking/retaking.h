#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "content/joining/joining.h"
#include "world/world/world.h"
#include "workshop/actions/actions.h"
#include "workshop/journal/journal.h"

#define RETAKING_FOLDER ".lathe/brought/scenes"
#define RETAKING_ENTITIES_MOST 262144
#define RETAKING_WAYS 4

namespace workshop {

	typedef bool ( *retaking_maker ) ( action_context& at, const action_values& given, action_result& out );

	struct retaking_source {

		stock::text action;
		stock::text path;
		stock::text pixels;

	};

	struct retaking_twig {

		int32_t at = 0;
		int64_t order = 0;
		stock::text name;
		stock::text place;
		stock::text words;
		stock::text print;
		bool paired = false;

	};

	struct retaking_cells {

		int32_t width = 0;
		int32_t height = 0;
		double cell [ 2 ] = { };
		double from [ 2 ] = { };
		bool square = false;
		stock::list < uint8_t > bytes;

	};

	void retaking_register ( action_registry& registry );

	bool retaking_map ( action_context& at, const action_values& given, action_result& out );

	bool retaking_layers ( action_context& at, const action_values& given, action_result& out );

	bool retaking_make ( action_context& at, const action_values& given, const char* action, retaking_maker make, action_result& out );

	stock::text retaking_file ( uint64_t top );

	bool retaking_write ( const stock::text& path, const stock::text& text, stock::text& why );

	stock::text retaking_letters ( const document& doc, uint64_t top );

	stock::text retaking_head ( const retaking_source& from );

	bool retaking_read ( const stock::text& root, uint64_t top, retaking_source& from, stock::text& whole, stock::text& letters );

	bool retaking_again ( action_context& at, const action_values& given, action_result& out );

	bool retaking_fresh ( action_context& at, const retaking_source& from, uint64_t& top, stock::text& letters, stock::text& why );

	void retaking_twigs ( const content::joint_text& in, const stock::text& parent, stock::list < retaking_twig >& out );

	void retaking_pair ( const content::joint_text& base, const content::joint_text& now, const stock::text& base_parent, const stock::text& now_parent, int32_t depth, stock::table < stock::text, stock::text >& out );

	stock::text retaking_renamed ( const stock::text& letters, const stock::table < stock::text, stock::text >& names );

	stock::text retaking_inside ( const stock::text& letters, const stock::text& top, bool mine );

	bool retaking_cells_read ( const content::joint_entity* in, retaking_cells& out );

	uint32_t retaking_cell ( const retaking_cells& in, int32_t x, int32_t y );

	int32_t retaking_cells_join ( const retaking_cells& base, const retaking_cells& mine, const retaking_cells& now, bool take, stock::text& out );

	int32_t retaking_paint ( const stock::text& mine, bool take, stock::text& base, stock::text& now );

	stock::text retaking_value ( const content::joint_entity* in, const char* part, const char* field );

}