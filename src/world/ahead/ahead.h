#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"

namespace world {

	struct ahead_column {

		int32_t table = 0;
		int32_t chunk = 0;
		int32_t column = 0;
		uint64_t written = 0;
		stock::list < uint8_t > bytes;

	};

	struct ahead_state {

		stock::list < ahead_column > columns;
		stock::list < world_resource > resources;
		stock::list < entity > moved;
		stock::list < entity > turned;
		int32_t kept = 0;

	};

	bool ahead_wanted ( const schedule& plan );

	void ahead_save ( ahead_state& of, const schedule& plan, const world& in );

	void ahead_keep ( ahead_state& of, const world& in, int32_t type );

	void ahead_run ( ahead_state& of, schedule& plan, world& in );

	void ahead_note_moved ( ahead_state& of, const world& in );

	void ahead_restore ( ahead_state& of, world& in );

}