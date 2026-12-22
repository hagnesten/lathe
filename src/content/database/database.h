#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "content/ids/ids.h"
#include "content/kinds/kinds.h"
#include "content/sidecars/sidecars.h"

#define DATABASE_FILES_MOST 200000
#define DATABASE_DEEPEST 32
#define DATABASE_GRAIN 16

namespace content {

	struct asset_record {

		asset_id id;
		asset_kind kind = asset_kind::NONE;
		stock::text path;
		int64_t size = 0;
		int64_t modified = 0;
		int64_t side_size = 0;
		int64_t side_modified = 0;
		stock::list < asset_setting > notes;

	};

	struct asset_scan {

		int32_t found = 0;
		int32_t made = 0;
		int32_t adopted = 0;
		int32_t renewed = 0;
		int32_t dropped = 0;
		int32_t read = 0;
		stock::list < stock::text > problems;

	};

	struct asset_found {

		stock::text path;
		int64_t size = 0;
		int64_t modified = 0;
		bool sidecar = false;

	};

	struct asset_settling {

		asset_record record;
		sidecar side;
		stock::text why;
		bool there = false;
		bool known = false;
		bool fine = false;
		bool write = false;

	};

	struct asset_database {

		stock::text root;
		stock::list < asset_record > records;
		stock::table < asset_id, int32_t > ids;
		stock::table < stock::text, int32_t > paths;
		uint64_t version = 0;

	};

	bool database_scan ( asset_database& base, const stock::text& root, asset_scan& report, stock::text& why );

	bool database_walk ( const stock::text& root, stock::list < asset_found >& out );

	bool database_skip ( const stock::text& name, bool folder );

	void database_gather ( const asset_database& before, const stock::list < asset_found >& files, stock::list < asset_settling >& out, stock::list < stock::text >& orphans );

	void database_read ( asset_settling& one );

	bool database_apart ( const stock::text& beside );

	void database_settle ( asset_settling& one, asset_database& base, stock::table < stock::text, stock::list < stock::text > >& orphans, asset_scan& report );

	void database_write ( asset_settling& one );

	const asset_record* database_find ( const asset_database& base, const asset_id& id );

	const asset_record* database_at ( const asset_database& base, const stock::text& path );

}