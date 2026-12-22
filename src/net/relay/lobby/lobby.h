#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/network/addresses/addresses.h"
#include "net/relay/notes/notes.h"
#include "net/transport/wires/wires.h"

#define LOBBY_ASK_EVERY 500000000ll
#define LOBBY_LOOK_EVERY 5000000000ll
#define LOBBY_SEEK_EVERY 1000000000ll
#define LOBBY_QUIET_MOST 5000000000ll
#define LOBBY_CARDS_MOST 256
#define LOBBY_ROOM 2048
#define LOBBY_RECEIVES_MOST 64

namespace net {

	enum class lobby_state : uint8_t {

		CLOSED,
		LOOKING,
		LISTED,
		SEEKING,
		MATCHED,
		FAILED

	};

	struct lobby {

		lobby_state state = lobby_state::CLOSED;
		net_wire on;
		os::net_address relay;
		uint64_t game = 0;
		uint64_t salt = 0;
		uint8_t check [ NOTES_SECRET_BYTES ] = { };
		stock::list < relay_card > found;
		stock::list < relay_card > coming;
		relay_wish wish;
		int32_t waiting = 0;
		bool hosting = false;
		stock::text code;
		uint16_t first = 0;
		bool asking = false;
		int64_t asked = 0;
		int64_t heard = 0;
		stock::text problem;

		lobby ( ) = default;

		lobby ( const lobby& ) = delete;

		lobby& operator = ( const lobby& ) = delete;

		~lobby ( );

	};

	void lobby_look ( lobby& of, const os::net_address& relay, uint64_t game, int64_t now );

	void lobby_seek ( lobby& of, const os::net_address& relay, uint64_t game, const relay_wish& wish, int64_t now );

	bool lobby_open ( lobby& of, const os::net_address& relay, uint64_t game, int64_t now );

	void lobby_update ( lobby& of, int64_t now );

	void lobby_hear ( lobby& of, const note& given, int64_t now );

	void lobby_ask ( lobby& of, int64_t now );

	void lobby_put ( lobby& of, note_kind kind );

	void lobby_fail ( lobby& of, const char* why );

	void lobby_close ( lobby& of );

}