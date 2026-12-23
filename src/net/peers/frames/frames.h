#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/codecs/packing/packing.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"
#include "net/replication/catalog/catalog.h"

#define FRAMES_PLAYERS_MOST 16
#define FRAMES_KEPT 256
#define FRAMES_SENT_MOST 32
#define FRAMES_EARLY_MOST 8
#define FRAMES_COMMANDS_MOST 256
#define FRAMES_TICK_MOST 0x7FFFFFFFFFFFll

namespace net {

	struct peer_command {

		int32_t event = CATALOG_NONE;
		int32_t sender = -1;
		stock::list < uint8_t > bytes;

	};

	struct peer_frame {

		int64_t tick = -1;
		uint32_t present = 0;
		uint32_t left = 0;
		uint32_t joined = 0;
		uint32_t away = 0;
		uint32_t back = 0;
		lathe::input given [ FRAMES_PLAYERS_MOST ];
		stock::list < peer_command > commands;

	};

	struct peer_news {

		int64_t tick = 0;
		int64_t heard = 0;
		stock::list < peer_frame > frames;
		stock::list < lathe::input > early [ FRAMES_PLAYERS_MOST ];

	};

	enum class seat_news : uint8_t {

		JOINED,
		LEFT,
		LOST,
		BACK

	};

	void frames_tell ( peer_frame& into, int32_t slot, seat_news what );

	bool frames_same ( const peer_frame& a, const peer_frame& b );

	bool frames_input_same ( const lathe::input& a, const lathe::input& b );

	void frames_repeat ( lathe::input& of );

	int32_t frames_count ( uint32_t slots );

	void frames_command_write ( const peer_command& one, stock::pack_writer& out );

	bool frames_command_read ( stock::pack_reader& in, const net_catalog& catalog, peer_command& out );

	void frames_put ( const peer_frame& one, const peer_frame* before, stock::pack_writer& out );

	bool frames_take ( stock::pack_reader& in, const net_catalog& catalog, const peer_frame* before, peer_frame& out );

	void frames_news_write ( const peer_news& news, int32_t count, stock::pack_writer& out );

	bool frames_news_read ( stock::pack_reader& in, const net_catalog& catalog, peer_news& out );

	void frames_apply ( const peer_frame& one, const net_catalog& catalog, world::world& in );

	void frames_asked ( world::world& in, const net_catalog& catalog, bool all, stock::list < peer_command >& out );

	uint64_t frames_hash ( world::world& of );

}