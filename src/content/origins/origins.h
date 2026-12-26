#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/text/text.h"
#include "content/importing/importing.h"

#define ORIGINS_FILE ".lathe/brought/origins"
#define ORIGINS_VERSION 1
#define ORIGINS_MOST 262144

namespace content {

	struct origin_stamp {

		int64_t size = -1;
		int64_t modified = -1;

	};

	struct origin {

		stock::text at;
		stock::text from;
		stock::text folder;
		stock::text id;
		origin_stamp source;
		origin_stamp own;
		bool packed = false;

	};

	struct origin_book {

		stock::list < origin > rows;
		stock::table < stock::text, int32_t > places;
		stock::table < stock::text, int32_t > ids;
		stock::table < stock::text, int32_t > sources;

	};

	struct origin_run {

		const import_site& site;
		origin_book book;
		import_plan plan;
		stock::group < int32_t > done;
		bool named = false;

	};

	void origins_load ( const stock::text& root, origin_book& out );

	void origins_line ( const stock::lines_document& from, int32_t line, origin_book& out );

	bool origins_save ( const stock::text& root, const origin_book& book );

	void origins_set ( origin_book& book, const origin& one );

	int32_t origins_find ( const origin_book& book, const stock::text& root, const stock::text& path );

	origin_stamp origins_stamp ( const stock::text& path );

	void origins_keep ( const stock::text& root, const stock::text& folder, const stock::list < import_result >& brought );

	void origins_note ( origin_book& book, const stock::text& root, const stock::text& folder, const import_result& one );

	int32_t origins_again ( const stock::list < stock::text >& files, stock::list < import_result >& out, const import_site& site );

	stock::text origins_place ( const origin_run& run, const origin& one );

	void origins_one ( origin_run& run, int32_t index );

	bool origins_put ( origin_run& run, origin& one, import_result& made );

	void origins_beside ( origin_run& run, const stock::text& from, const stock::text& to );

	void origins_packed ( const origin_run& run, const stock::list < int32_t >& asked, stock::list < origin >& out );

}