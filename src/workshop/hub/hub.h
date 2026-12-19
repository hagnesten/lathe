#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define HUB_RECENT_MOST 30
#define HUB_RECENT_FILE "recent.lines"
#define HUB_DAY 86400000000000ll

namespace workshop {

	struct hub_recent {

		stock::text path;
		int64_t opened = 0;
		bool pinned = false;

	};

	struct hub_entry {

		stock::text name;
		stock::text path;
		stock::text place;
		int64_t opened = 0;
		bool pinned = false;

	};

	stock::text hub_place ( const stock::text& project_file, const stock::text& root );

	void hub_find ( const stock::text& recent, stock::list < hub_entry >& out );

	void hub_read_recent ( const stock::text& recent, stock::list < hub_recent >& out );

	bool hub_write_recent ( const stock::text& recent, const stock::list < hub_recent >& known );

	bool hub_remember ( const stock::text& recent, const stock::text& project );

	bool hub_remember_at ( const stock::text& recent, const stock::text& project, int64_t when );

	bool hub_pin ( const stock::text& recent, const stock::text& project, bool pinned );

	bool hub_forget ( const stock::text& recent, const stock::text& project );

	bool hub_recent_file ( stock::text& out );

	bool hub_has ( const stock::list < hub_entry >& entries, const stock::text& path );

	int32_t hub_group ( int64_t opened, int64_t now, bool pinned );

	const char* hub_group_name ( int32_t group );

	bool hub_matches ( const hub_entry& entry, const stock::text& words );

}