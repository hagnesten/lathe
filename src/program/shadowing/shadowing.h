#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"

#define SHADOWING_LISTED_ONE "src/"
#define SHADOWING_LISTED_TWO "sdk/"
#define SHADOWING_ELSEWHERE '?'

namespace program {

	struct shadowing {

		stock::text root;
		stock::list < stock::text > folders;
		stock::list < stock::text > listing;
		stock::list < stock::text > asks;
		stock::list < stock::text > exact;
		bool unclear = false;

	};

	stock::text shadowing_plain ( const stock::text& path );

	bool shadowing_under ( const stock::text& root, const stock::text& path, stock::text& out );

	bool shadowing_listed ( const stock::text& inside );

	void shadowing_lines ( const char* letters, int32_t amount, stock::list < stock::text >& out );

	void shadowing_options ( const stock::list < stock::text >& options, shadowing& into );

	void shadowing_ask ( const stock::text& path, shadowing& into );

	void shadowing_line ( const stock::text& line, shadowing& into );

	void shadowing_quoted ( const stock::text& line, int32_t at, shadowing& into );

	void shadowing_scan ( const char* letters, int32_t amount, shadowing& into );

	void shadowing_once ( stock::list < stock::text >& asks );

	void shadowing_explain ( const stock::list < stock::text >& names, const stock::text& source, const stock::text& header, shadowing& into );

	void shadowing_find ( const shadowing& from, const stock::list < stock::text >& names, stock::list < stock::text >& out );

	void shadowing_find_outside ( const shadowing& from, const stock::table < stock::text, bool >& folders, stock::list < stock::text >& out );

}