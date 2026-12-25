#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/listing/listing.h"

#define BROWSING_TREE_MOST 512
#define BROWSING_TREE_DEEPEST 12
#define BROWSING_TILES 3
#define BROWSING_TILES_USUAL 1

namespace workshop {

	struct folder_row {

		stock::text path;
		stock::text name;
		int32_t depth = 0;
		bool inner = false;
		bool folder = true;
		bool open = false;
		listing_kind kind = listing_kind::FOLDER;

	};

	void browsing_register ( action_registry& registry );

	void browsing_tree ( const stock::text& root, const stock::list < stock::text >& opened, stock::list < folder_row >& out );

	void browsing_tree_walk ( const stock::text& folder, int32_t depth, const stock::list < stock::text >& opened, stock::list < folder_row >& out );

	void browsing_open_to ( const stock::text& root, const stock::text& folder, stock::list < stock::text >& opened );

	stock::text browsing_root ( const project& game );

	stock::text browsing_within ( const project& game, const char* given );

	stock::text browsing_place ( const project& game, const stock::text& path );

	bool browsing_folder ( const action_context& at, const char* given, stock::text& folder, stock::text& why );

	bool browsing_list ( action_context& at, const action_values& given, action_result& out );

	bool browsing_show ( action_context& at, const action_values& given, action_result& out );

	const char* browsing_tile_name ( int32_t size );

	const char* browsing_tile_title ( int32_t size );

	int32_t browsing_tile_find ( const char* name );

	bool browsing_tiles ( action_context& at, const action_values& given, action_result& out );

}