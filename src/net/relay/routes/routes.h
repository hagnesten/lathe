#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "os/network/addresses/addresses.h"
#include "net/relay/notes/notes.h"
#include "net/relay/rooms/rooms.h"

#define ROUTES_ASK_EVERY 250000000ll
#define ROUTES_ASK_MOST 5000000000ll
#define ROUTES_KEEP_EVERY 5000000000ll
#define ROUTES_CARD_EVERY 1000000000ll
#define ROUTES_QUIET_MOST 12000000000ll
#define ROUTES_PROBE_EVERY 250000000ll
#define ROUTES_PROBE_FOR 5000000000ll
#define ROUTES_STRAIGHT_EVERY 1000000000ll
#define ROUTES_STRAIGHT_MOST 3000000000ll
#define ROUTES_GUESTS_MOST 1024
#define ROUTES_PORT 1

namespace net {

	enum class route_state : uint8_t {

		OFF,
		ASKING,
		OPEN,
		FAILED

	};

	struct route_peer {

		bool known = false;
		uint8_t pair [ NOTES_SECRET_BYTES ] = { };
		os::net_address place;
		os::net_address straight;
		uint64_t salt = 0;
		int64_t probing_since = 0;
		int64_t probed = 0;
		int64_t answered = 0;

	};

	struct route {

		route_state state = route_state::OFF;
		bool hosting = false;
		bool hidden = false;
		os::net_address relay;
		char code [ NOTES_CODE_LETTERS + 1 ] = { };
		uint8_t check [ NOTES_SECRET_BYTES ] = { };
		uint8_t pass [ NOTES_SECRET_BYTES ] = { };
		uint64_t salt = 0;
		uint16_t number = 0;
		note_refusal refusal = note_refusal::NONE;
		bool seated = false;
		int64_t now = 0;
		int64_t started = 0;
		int64_t asked = 0;
		bool listed = false;
		bool card_new = false;
		uint64_t game = 0;
		relay_card card;
		int64_t kept = 0;
		int64_t heard = 0;
		stock::list < route_peer > peers;
		int64_t sent_carried = 0;
		int64_t sent_straight = 0;

	};

	void routes_host ( route& of, const os::net_address& relay, bool hidden, const char* code, uint64_t salt, int64_t now );

	bool routes_join ( route& of, const os::net_address& relay, const char* code, uint64_t salt, int64_t now );

	void routes_list ( route& of, uint64_t game, const relay_card& card );

	void routes_ask ( route& of, uint64_t salt, int64_t now );

	os::net_address routes_address ( int32_t number );

	int32_t routes_number ( const os::net_address& of );

	bool routes_send ( route& of, const os::net_address& to, const uint8_t* bytes, int32_t size, relay_sent& out );

	bool routes_take ( route& of, uint8_t* bytes, int32_t& size, os::net_address& from, stock::list < relay_sent >& out );

	void routes_hear ( route& of, const note& given, stock::list < relay_sent >& out );

	void routes_probe ( route& of, const note& given, const os::net_address& from, stock::list < relay_sent >& out );

	void routes_meet ( route& of, int32_t number, const uint8_t* pair, const os::net_address& place );

	bool routes_straight ( const route& of, int32_t number );

	void routes_update ( route& of, int64_t now, stock::list < relay_sent >& out );

	void routes_leave ( route& of, stock::list < relay_sent >& out );

	void routes_put ( const route& of, note& made, stock::list < relay_sent >& out );

}