#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"
#include "world/reels/reels.h"
#include "net/replication/publisher/publisher.h"
#include "net/replication/remote/remote.h"
#include "net/replication/volumes/volumes.h"
#include "net/replication/folds/folds.h"

#define DELAYING_REEL "delayed"

namespace net {

	struct delayed_game {

		int64_t ticks = 0;
		int64_t tick = -1;
		world::world in;
		world::reel tape;
		world::reel_view view;
		publisher replicas;
		volume_book volumes;
		fold_book folds;
		stock::list < uint8_t > events;
		bool broken = false;

		delayed_game ( ) = default;

		delayed_game ( const delayed_game& ) = delete;

		delayed_game& operator = ( const delayed_game& ) = delete;

	};

	void delaying_start ( delayed_game& of, const world::world& from, int64_t ticks, int32_t slots );

	void delaying_event ( delayed_game& of, const remote_out& one );

	void delaying_keep ( delayed_game& of, const world::world& from, int64_t tick );

	bool delaying_show ( delayed_game& of, int64_t now, const halting& still );

	bool delaying_told ( stock::pack_reader& from, bool& unreliable, stock::list < uint8_t >& message );

}