#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/ids/ids.h"
#include "content/kinds/kinds.h"

#define IMPORTING_NAMES_MOST 1000
#define IMPORTING_DEEPEST 16
#define IMPORTING_FILES_MOST 10000

namespace content {

	struct import_result {

		stock::text from;
		stock::text to;
		asset_kind kind = asset_kind::NONE;
		asset_id id;
		bool fine = false;
		bool folder = false;
		stock::text why;

	};

	int32_t importing_files ( const stock::list < stock::text >& files, const stock::text& folder, stock::list < import_result >& out );

	bool importing_one ( const stock::text& from, const stock::text& folder, int32_t depth, stock::list < import_result >& out );

	bool importing_file ( const stock::text& from, const stock::text& to, import_result& out );

	void importing_beside ( const stock::text& from, const stock::text& to, stock::list < import_result >& out );

	bool importing_folders ( const stock::text& folder );

	stock::text importing_free_name ( const stock::text& folder, const stock::text& name );

}