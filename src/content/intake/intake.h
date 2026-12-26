#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/threading/threads/threads.h"
#include "content/database/database.h"
#include "content/importing/importing.h"
#include "content/links/links.h"

namespace content {

	struct intake_order {

		stock::text root;
		stock::list < stock::text > files;
		stock::text folder;
		import_clash clash = import_clash::STOP;
		bool code = false;

	};

	struct intake {

		os::thread worker;
		stock::atomic < int32_t > finished;
		import_progress progress;
		stock::list < intake_order > waiting;
		intake_order order;
		asset_database base;
		asset_links links;
		asset_scan scan;
		stock::list < import_result > brought;
		stock::text why;
		import_plain plain = nullptr;
		void* plain_given = nullptr;
		bool busy = false;
		bool fine = false;

		~intake ( );

	};

	void intake_ask ( intake& run, const stock::text& root, const stock::list < stock::text >& files, const stock::text& folder, import_clash clash = import_clash::STOP, bool code = false );

	bool intake_next ( intake& run );

	bool intake_take ( intake& run );

	void intake_drop ( intake& run );

	void intake_work ( void* given );

}