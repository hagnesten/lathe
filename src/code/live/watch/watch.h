#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "os/threading/threads/threads.h"
#include "os/threading/locks/locks.h"
#include "code/build/driver/driver.h"

#define WATCH_PAUSE 200000000ll

namespace code {

	struct live_watch {

		os::thread worker;
		os::lock guard;
		os::signal wake;
		toolset tools;
		build_request asked;
		stock::text folder;
		uint64_t seen = 0;
		uint64_t pending = 0;
		bool stop = false;
		bool ready = false;
		bool held = false;
		bool fine = false;
		bool forced = false;
		bool fresh = false;
		bool building = false;
		stock::text library;
		problems report;
		int32_t builds = 0;
		int64_t took = 0;

		live_watch ( ) = default;

		live_watch ( const live_watch& ) = delete;

		live_watch& operator = ( const live_watch& ) = delete;

		~live_watch ( );

	};

	bool watch_start ( live_watch& watch, const toolset& tools, const build_request& asked, const stock::text& folder );

	void watch_stop ( live_watch& watch );

	bool watch_take ( live_watch& watch, bool& fine, stock::text& library, problems& report, int64_t& took );

	void watch_done ( live_watch& watch );

	void watch_force ( live_watch& watch, bool fresh );

	bool watch_building ( live_watch& watch );

	uint64_t watch_signature ( const stock::text& folder );

	bool watch_lists ( const stock::list < stock::text >& sources, const stock::text& path );

	void watch_sources ( build_request& asked, const stock::text& folder );

	void watch_loop ( void* given );

}