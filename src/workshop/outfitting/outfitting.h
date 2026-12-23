#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/outfits/listing/listing.h"
#include "models/outfits/wearing/wearing.h"
#include "workshop/actions/actions.h"

namespace workshop {

	struct outfit_edit {

		uint64_t id = 0;
		stock::text worn_path;
		stock::text path;
		stock::text before;
		models::outfit of;
		models::outfit_worn worn;
		stock::text problem;

	};

	void outfitting_register ( action_registry& registry );

	stock::text outfitting_path ( const world::world& in, world::entity one );

	bool outfitting_read_file ( const stock::text& worn_path, outfit_edit& out, stock::text& why );

	bool outfitting_open ( action_context& at, const action_values& given, outfit_edit& out, action_result& result );

	bool outfitting_wear_path ( action_context& at, uint64_t id, const stock::text& path, action_result& out );

	bool outfitting_keep ( action_context& at, const outfit_edit& edit, const char* title, action_result& out );

	void outfitting_names ( const char* words, stock::list < stock::text >& out );

	stock::text outfitting_joined ( const stock::list < stock::text >& names );

	bool outfitting_file ( action_context& at, const char* given, stock::text& out, action_result& result );

	stock::text outfitting_near ( const stock::text& outfit, const stock::text& model );

	bool outfitting_new ( action_context& at, const action_values& given, action_result& out );

	bool outfitting_wear ( action_context& at, const action_values& given, action_result& out );

	bool outfitting_usual ( action_context& at, const action_values& given, action_result& out );

	bool outfitting_piece ( action_context& at, const action_values& given, action_result& out );

	bool outfitting_shape ( action_context& at, const action_values& given, action_result& out );

	bool outfitting_tint ( action_context& at, const action_values& given, action_result& out );

	bool outfitting_remove ( action_context& at, const action_values& given, action_result& out );

	void outfitting_write_names ( stock::json_writer& to, const char* key, const stock::list < stock::text >& names );

	bool outfitting_read ( action_context& at, const action_values& given, action_result& out );

}