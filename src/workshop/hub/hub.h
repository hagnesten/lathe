#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define HUB_RECENT_MOST 10
#define HUB_RECENT_FILE "recent.lines"

namespace workshop {

	struct hub_entry {

		stock::text name;
		stock::text path;
		stock::text place;
		bool sample = false;

	};

	stock::text hub_place ( const stock::text& project_file, const stock::text& root );

	void hub_find ( const stock::text& root, const stock::text& recent, stock::list < hub_entry >& out );

	void hub_read_recent ( const stock::text& recent, stock::list < stock::text >& out );

	bool hub_remember ( const stock::text& recent, const stock::text& project );

	bool hub_recent_file ( stock::text& out );

	bool hub_has ( const stock::list < hub_entry >& entries, const stock::text& path );

}