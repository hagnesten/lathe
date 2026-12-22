#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"
#include "net/replication/catalog/catalog.h"

#define GUESSING_OPEN_MOST 256
#define GUESSING_FROM_SERVER -1
#define GUESSING_KEPT 256

namespace net {

	struct guess {

		int32_t id = 0;
		int32_t event = CATALOG_NONE;
		int64_t tick = 0;
		stock::list < uint8_t > bytes;

	};

	enum class guess_ruling : uint8_t {

		WAITING,
		CONFIRMED,
		WITHDRAWN,
		SENT

	};

	struct guess_note {

		int64_t tick = 0;
		int64_t answered = 0;
		int32_t event = CATALOG_NONE;
		int32_t id = 0;
		guess_ruling ruling = guess_ruling::WAITING;

	};

	struct guess_book {

		stock::list < guess > open;
		stock::list < guess_note > notes;
		bool noting = false;
		int32_t slot = -1;
		int64_t tick = 0;
		int64_t answered = -1;
		int64_t told_tick = -1;
		uint16_t told = 0;
		uint16_t heard = 0;
		uint32_t made = 0;
		uint32_t wrong = 0;

	};

	void guessing_note ( guess_book& of, world::world& in, const net_catalog& catalog, int32_t event );

	bool guessing_met ( guess_book& of, world::world& in, const net_catalog& catalog, int32_t event, int64_t tick, const stock::list < uint8_t >& truth );

	void guessing_settle ( guess_book& of, world::world& in );

	void guessing_answer ( guess_book& of, world::world& in, int32_t open, bool right );

	void guessing_write ( guess_book& of, const guess_note& one );

	bool guessing_same ( const world::type_registry& types, const world::type_record& record, const uint8_t* a, const uint8_t* b );

}