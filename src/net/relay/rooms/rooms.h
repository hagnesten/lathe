#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "os/network/addresses/addresses.h"
#include "os/random/entropy/entropy.h"
#include "net/relay/notes/notes.h"
#include "net/transport/handshake/handshake.h"

#define ROOMS_TRIES_MOST 10
#define ROOMS_TRIES_FOR 60000000000ll
#define ROOMS_SOURCES_MOST 4096
#define ROOMS_IDLE_MOST 30000000000ll
#define ROOMS_TELL_EVERY 250000000ll
#define ROOMS_HOST 0
#define ROOMS_NO_RANDOM "the system gave no random bytes for the codes"

namespace net {

	struct relay_settings {

		int32_t rooms_most = 1024;
		int32_t rooms_each = 8;
		int32_t guests_most = 64;
		int32_t room_rate = 512000;
		bool ( *entropy ) ( void* into, int64_t size ) = os::entropy_fill;

	};

	struct relay_sent {

		os::net_address to;
		stock::list < uint8_t > bytes;

	};

	struct relay_key {

		os::net_address at;

		bool operator == ( const relay_key& other ) const;

	};

	uint64_t hash_of ( const relay_key& key );

	struct relay_spot {

		int32_t room = -1;
		int32_t seat = -1;

	};

	struct relay_seat {

		bool taken = false;
		os::net_address at;
		uint64_t salt = 0;
		uint8_t pass [ NOTES_SECRET_BYTES ] = { };
		uint8_t pair [ NOTES_SECRET_BYTES ] = { };
		int64_t heard = 0;
		int64_t told = 0;
		bool met = false;

	};

	struct relay_room {

		bool open = false;
		bool hidden = false;
		char code [ NOTES_CODE_LETTERS + 1 ] = { };
		stock::list < relay_seat > seats;
		bool listed = false;
		uint64_t game = 0;
		relay_card card;
		int64_t promised = 0;
		double allowance = 0.0;
		int64_t filled = 0;

	};

	struct relay_seeker {

		os::net_address at;
		uint64_t salt = 0;
		uint64_t game = 0;
		relay_wish wish;
		int64_t since = 0;
		int64_t heard = 0;
		char code [ NOTES_CODE_LETTERS + 1 ] = { };
		bool hosting = false;
		int64_t matched = 0;
		int32_t party = -1;

	};

	struct relay_tries {

		os::net_address from;
		int32_t wrong = 0;
		int32_t looks = 0;
		int64_t since = 0;

	};

	struct relay_counters {

		int64_t carried = 0;
		int64_t carried_bytes = 0;
		int64_t over = 0;
		int64_t refused = 0;
		int64_t malformed = 0;
		int64_t opened = 0;

	};

	struct relay {

		relay_settings settings;
		uint8_t secret [ HANDSHAKE_SECRET_BYTES ] = { };
		stock::list < relay_room > rooms;
		stock::table < relay_key, relay_spot > spots;
		stock::list < relay_seeker > seekers;
		stock::table < relay_key, int32_t > seekers_at;
		int64_t matched = 0;
		stock::list < relay_tries > tries;
		relay_counters counters;

	};

	bool rooms_start ( relay& of, const relay_settings& settings, stock::text& why );

	void rooms_take ( relay& of, const uint8_t* bytes, int32_t size, const os::net_address& from, int64_t now, stock::list < relay_sent >& out );

	void rooms_carry ( relay& of, const uint8_t* bytes, int32_t size, const os::net_address& from, int64_t now, stock::list < relay_sent >& out );

	void rooms_ask ( relay& of, const note& asked, const os::net_address& from, int64_t now, stock::list < relay_sent >& out );

	bool rooms_proven ( relay& of, const note& asked, const os::net_address& from, int64_t now, stock::list < relay_sent >& out );

	void rooms_refuse ( relay& of, const note& asked, note_refusal why, const os::net_address& from, stock::list < relay_sent >& out );

	note_refusal rooms_seat ( relay& of, const note& asked, const os::net_address& from, int64_t now, relay_spot& out );

	note_refusal rooms_open ( relay& of, const note& asked, const os::net_address& from, int64_t now, relay_spot& out );

	note_refusal rooms_join ( relay& of, const note& asked, const os::net_address& from, int64_t now, relay_spot& out );

	bool rooms_back ( relay& of, const note& asked, const os::net_address& from, relay_spot& out );

	bool rooms_sit ( relay& of, relay_spot at, const os::net_address& from, uint64_t salt, int64_t now );

	void rooms_leave ( relay& of, relay_spot at );

	void rooms_update ( relay& of, int64_t now, stock::list < relay_sent >& out );

	int32_t rooms_find ( const relay& of, const char* code );

	bool rooms_code ( relay& of, char* out );

	relay_tries* rooms_tries ( relay& of, const os::net_address& from, int64_t now );

	int32_t rooms_count ( const relay& of );

	int32_t rooms_guests ( const relay& of );

	os::net_address rooms_source ( const os::net_address& of );

	void rooms_put ( const note& made, const os::net_address& to, stock::list < relay_sent >& out );

}