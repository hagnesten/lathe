#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "jobs/pool/pool.h"
#include "os/files/files/files.h"
#include "content/packs/reading/reading.h"

#define BILLET_BATCH_BYTES 67108864ll

namespace content {

	struct billet_source {

		stock::text path;
		stock::text file;
		asset_id id;
		int64_t size = 0;
		bool lent = false;
		bool whole = false;

	};

	struct billet_piece {

		billet_block block;
		uint32_t stored = 0;
		stock::list < uint8_t > packed;

	};

	struct billet_work {

		stock::list < billet_piece > pieces;
		uint64_t hash = 0;
		int64_t size = 0;
		os::file_error error = os::file_error::NONE;
		stock::text why;

	};

	struct billet_size {

		stock::text path;
		int64_t raw = 0;
		int64_t packed = 0;

	};

	struct billet_report {

		int32_t files = 0;
		int32_t changed = 0;
		int32_t gone = 0;
		int64_t raw = 0;
		int64_t written = 0;
		int32_t blocks = 0;
		int32_t shared = 0;
		stock::list < billet_size > sizes;

	};

	bool billet_write ( const stock::text& to, stock::list < billet_source >& files, const billet* below, billet_report& report, stock::text& why, const stock::text& part = stock::text ( ) );

	bool billet_write_open ( os::file& out, jobs::pool& on, const stock::text& to, stock::list < billet_source >& files, const billet* below, billet_report& report, stock::text& why, const stock::text& part = stock::text ( ) );

	void billet_prepare ( const billet_source& from, const billet* below, const uint64_t* turns, billet_work& out );

	const billet_entry* billet_find_below ( const billet* below, const stock::text& path, const stock::text& part );

	void billet_report_add ( const billet_report& one, billet_report& out );

	bool billet_say ( stock::text& why, const char* what, const stock::text& path, os::file_error error );

}