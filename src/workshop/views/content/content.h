#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"
#include "workshop/querying/querying.h"

#define CONTENT_CRUMBS_MORE "\xe2\x80\xa6"
#define CONTENT_TILE_LEAST 104.0f
#define CONTENT_TILE_AROUND 24.0f
#define CONTENT_TILE_BELOW 52.0f
#define CONTENT_SIZES_WIDTH 92.0f
#define CONTENT_REFRESH 60
#define CONTENT_BAR 36.0f
#define CONTENT_SEARCH_WIDTH 200.0f
#define CONTENT_SEARCH_NARROW 140.0f
#define CONTENT_SEARCH_TIGHT 96.0f
#define CONTENT_TREE_WIDTH 200.0f
#define CONTENT_TREE_NARROW 140.0f
#define CONTENT_DETAILS 26.0f
#define CONTENT_LABELS_WIDTH 220.0f
#define CONTENT_DETAILS_WIDE 600.0f
#define CONTENT_IMPORT_WIDE 340.0f
#define CONTENT_SAVED_KEYS 100000

namespace workshop {

	void views_content ( shell& made );

	void views_content_refresh ( shell& made, const stock::text& root );

	stock::text views_content_bar ( shell& made, const stock::text& root, content_query& query );

	void views_content_refresh_marks ( shell& made, const stock::text& root, bool everywhere );

	bool views_content_drawn ( const listing_entry& one );

	float views_content_side ( int32_t size );

	void views_content_sizes ( shell& made );

	stock::text views_content_tiles ( shell& made, const stock::text& root, const content_query& query, const stock::text& filter, bool everywhere, int32_t& shown );

	void views_content_crumbs ( shell& made, const stock::text& root );

	int32_t views_content_crumbs_shown ( const shell& made, const stock::list < stock::text >& folders, float room );

	stock::text views_content_folders ( shell& made );

	void views_content_parcel ( shell& made, const stock::text& root );

	void views_content_details ( shell& made, bool searching, int32_t found );

	void views_content_pick ( shell& made, const stock::text& path, listing_kind kind );

	stock::text views_content_opener ( const shell& made, const stock::text& path );

	stock::text views_content_opening ( const shell& made, const stock::text& path );

	stock::text views_content_open_line ( const stock::text& path );

	gui::glyph views_content_glyph ( listing_kind kind );

	bool views_content_mark ( const stock::text& path, listing_kind kind, gui::glyph& shape, float* color );

	void views_content_tint ( gui::context& ui, int32_t at, const stock::text& path, listing_kind kind );

}