#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "play/telling/telling.h"
#include "world/tables/tables.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"

#define STAYING_SLACK 0.0005
#define STAYING_SPARE 256

namespace play {

	struct staying_one {

		world::placed_transform place;
		int64_t since = 0;
		int64_t told = 0;

	};

	struct staying_stamp {

		uint64_t source = 0;
		uint32_t stamp = 0;

	};

	struct staying_state {

		stock::table < uint64_t, staying_one > known;
		stock::list < staying_stamp > stamps;

	};

	struct staying_push {

		world::entity by;
		int32_t type = TYPES_NONE;

	};

	void staying_above ( const world::world& in, const world::table& rows, int32_t chunk, uint32_t& stamp, bool& recent );

	bool staying_moves ( const world::world& in, world::entity one, int32_t& type );

	bool staying_pushed ( const world::world& in, world::entity one, staying_push& out );

	stock::text staying_why ( const world::world& in, world::entity one, const staying_push& push );

	bool staying_same ( const world::placed_transform& a, const world::placed_transform& b );

	void staying_check ( staying_state& state, telling_state& telling, const world::world& in, int64_t tick );

	void staying_tell ( telling_state& telling, const world::world& in, const stock::list < world::entity >& moved );

	void staying_prune ( staying_state& state, const world::world& in, int32_t live );

	void staying_forget_after ( staying_state& state, int64_t tick );

	void staying_clear ( staying_state& state );

}