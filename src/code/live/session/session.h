#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "code/build/driver/driver.h"
#include "code/loader/host/host.h"
#include "code/loader/load/load.h"

#define LIVE_NONE -1

namespace code {

	struct live_module {

		build_request request;
		loaded_module* loaded = nullptr;
		loaded_module* previous = nullptr;
		int32_t serial = 0;
		int64_t library_time = 0;

	};

	struct live_session {

		world::world* in = nullptr;
		world::schedule* plan = nullptr;
		module_host host;
		stock::list < live_module* > modules;
		stock::list < uint8_t > before;
		stock::text words;
		world::leftover_store kept;
		int32_t settling = LIVE_NONE;
		int32_t swaps = 0;
		int32_t rollbacks = 0;
		stock::text problem;

		live_session ( ) = default;

		live_session ( const live_session& ) = delete;

		live_session& operator = ( const live_session& ) = delete;

		~live_session ( );

	};

	void live_start ( live_session& session, world::world& in, world::schedule& plan );

	void live_stop ( live_session& session );

	int32_t live_add ( live_session& session, const toolset& tools, const build_request& asked, build_result& made );

	bool live_update ( live_session& session, const toolset& tools, int32_t module, build_result& made, bool& swapped );

	bool live_swap ( live_session& session, int32_t module, const stock::text& library );

	void live_forget ( live_session& session );

	bool live_settle ( live_session& session, bool keep );

	bool live_rebuild ( live_session& session, const stock::list < module_entry >& entries, const stock::list < uint8_t >& state, stock::text& why );

	void live_engine_systems ( const world::schedule& plan, stock::list < world::system_record >& out );

	void live_entries ( const live_session& session, int32_t replace, module_entry with, stock::list < module_entry >& out );

}