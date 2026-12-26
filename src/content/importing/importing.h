#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "content/ids/ids.h"
#include "content/kinds/kinds.h"
#include "content/links/links.h"
#include "content/settings/ruling/ruling.h"

#define IMPORTING_NAMES_MOST 1000
#define IMPORTING_DEEPEST 16
#define IMPORTING_FILES_MOST 10000
#define IMPORTING_GRAIN 4

namespace content {

	struct asset_database;

	enum class import_clash : uint8_t {

		STOP,
		KEEP,
		TAKE

	};

	enum class import_left : uint8_t {

		NONE,
		SAME,
		KEPT,
		CLASH,
		CODE,
		WAITING,
		RULED

	};

	typedef bool ( *import_plain ) ( void* given, const stock::text& from, stock::text& out );

	struct import_site {

		stock::text root;
		const asset_database* base = nullptr;
		import_clash clash = import_clash::STOP;
		bool code = false;
		import_plain plain = nullptr;
		void* plain_given = nullptr;

	};

	struct import_result {

		stock::text from;
		stock::text to;
		asset_kind kind = asset_kind::NONE;
		asset_id id;
		bool fine = false;
		bool folder = false;
		bool waiting = false;
		bool packed = false;
		bool joined = false;
		int32_t kept = 0;
		import_left left = import_left::NONE;
		stock::list < stock::text > labels;
		stock::text why;

	};

	struct import_progress {

		stock::atomic < int32_t > total;
		stock::atomic < int32_t > done;

	};

	struct import_plan {

		stock::list < import_result >& out;
		stock::group < stock::text > taken;
		stock::group < stock::text > brought;

	};

	int32_t importing_files ( const stock::list < stock::text >& files, const stock::text& folder, stock::list < import_result >& out, import_progress* seen = nullptr, const import_site* site = nullptr );

	void importing_one ( import_plan& plan, const stock::text& from, const stock::text& folder, int32_t depth );

	void importing_sides ( const stock::text& from, stock::list < stock::text >& out );

	void importing_beside ( import_plan& plan, const stock::text& from, const stock::text& to );

	bool importing_same ( const stock::text& one, const stock::text& two );

	void importing_copy ( import_result& one );

	void importing_rules ( import_plan& plan, const stock::text& root );

	void importing_ruled ( import_plan& plan, import_result& one, const stock::list < import_rule >& rules, bool named, bool names );

	void importing_mentions ( const import_plan& plan, asset_links& out );

	bool importing_folders ( const stock::text& folder );

	bool importing_claim ( import_plan& plan, const stock::text& path );

	stock::text importing_folded ( const stock::text& path );

	stock::text importing_free_name ( import_plan& plan, const stock::text& folder, const stock::text& name );

}