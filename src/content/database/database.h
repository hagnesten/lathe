#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/ids/ids.h"
#include "content/kinds/kinds.h"
#include "content/sidecars/sidecars.h"

#define DATABASE_FILES_MOST 200000
#define DATABASE_DEEPEST 32

namespace content {

	struct asset_record {

		asset_id id;
		asset_kind kind = asset_kind::NONE;
		stock::text path;
		int64_t size = 0;
		int64_t modified = 0;

	};

	struct asset_scan {

		int32_t found = 0;
		int32_t made = 0;
		int32_t adopted = 0;
		int32_t renewed = 0;
		int32_t dropped = 0;
		stock::list < stock::text > problems;

	};

	struct asset_found {

		stock::text path;
		int64_t size = 0;
		int64_t modified = 0;
		bool sidecar = false;

	};

	struct asset_database {

		stock::text root;
		stock::list < asset_record > records;
		uint64_t version = 0;

	};

	bool database_scan ( asset_database& base, const stock::text& root, asset_scan& report, stock::text& why );

	bool database_walk ( const stock::text& root, stock::list < asset_found >& out );

	bool database_skip ( const stock::text& name, bool folder );

	bool database_settle ( const stock::text& path, asset_kind kind, asset_database& base, stock::list < asset_found >& orphans, asset_scan& report, asset_record& out );

	const asset_record* database_find ( const asset_database& base, const asset_id& id );

	const asset_record* database_at ( const asset_database& base, const stock::text& path );

	int32_t database_index ( const asset_database& base, const stock::text& path );

}