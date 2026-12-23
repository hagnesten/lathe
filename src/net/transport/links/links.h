#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "os/network/addresses/addresses.h"
#include "os/random/entropy/entropy.h"
#include "net/transport/packets/packets.h"
#include "net/transport/handshake/handshake.h"
#include "net/transport/acks/acks.h"
#include "net/transport/channels/channels.h"
#include "net/transport/pacing/pacing.h"

#define LINKS_PROTOCOL 0x4C4154484520554Eull
#define LINKS_VERSION 8
#define LINKS_SINGLE_MOST ( PACKETS_BODY_MOST - 8 )
#define LINKS_PACKETS_MOST 64
#define LINKS_MESSAGES_MOST 512
#define LINKS_RATE_WINDOW 1000000000ll

namespace net {

	enum class link_state : uint8_t {

		FREE,
		REQUESTING,
		RESPONDING,
		CONNECTED,
		ENDED

	};

	enum class link_end : uint8_t {

		NONE,
		CLOSED,
		DISCONNECTED,
		TIMED_OUT,
		DENIED_FULL,
		DENIED_VERSION,
		WRONG_SERVER,
		WRONG_PASSWORD,
		REMOVED,
		OTHER_LEVEL,
		WRONG_CODE

	};

	struct link_settings {

		uint64_t protocol = LINKS_PROTOCOL;
		uint32_t version = LINKS_VERSION;
		int32_t links_most = 64;
		int64_t timeout = 5000000000ll;
		int64_t keep_alive = 100000000ll;
		int64_t retry = 100000000ll;
		int64_t connect_most = 5000000000ll;
		int32_t rate_least = 4000;
		int32_t rate_start = 32000;
		int32_t rate_most = 128000;
		int32_t message_most = 1048576;
		uint8_t identity [ PACKETS_KEY_BYTES ] = { };
		uint8_t server_key [ PACKETS_KEY_BYTES ] = { };
		stock::text code;
		uint64_t seed = 0;
		bool ( *entropy ) ( void* into, int64_t size ) = os::entropy_fill;

	};

	struct link_counters {

		int64_t sent_packets = 0;
		int64_t received_packets = 0;
		int64_t sent_bytes = 0;
		int64_t received_bytes = 0;
		int64_t malformed = 0;
		int64_t forged = 0;
		int64_t refused = 0;
		int64_t stale = 0;
		int64_t duplicates = 0;
		int64_t dropped = 0;
		int64_t resent = 0;
		int64_t lost = 0;

	};

	struct link_rates {

		int64_t from = 0;
		int64_t sent = 0;
		int64_t received = 0;
		double sent_rate = 0.0;
		double received_rate = 0.0;

	};

	struct message_view {

		channel on = channel::UNRELIABLE;
		uint16_t id = 0;
		uint16_t part = 0;
		uint16_t parts = 1;
		int32_t from = 0;
		int32_t size = 0;

	};

	struct link {

		link_state state = link_state::FREE;
		link_end ended = link_end::NONE;
		os::net_address peer;
		uint64_t salt = 0;
		uint16_t slot = 0;
		uint8_t token [ PACKETS_TOKEN_BYTES ] = { };
		uint8_t secret [ PACKETS_KEY_BYTES ] = { };
		handshake_script script;
		handshake_keys keys;
		stock::list < uint8_t > accept;
		int64_t started = 0;
		int64_t last_received = 0;
		int64_t last_sent = 0;
		uint64_t next_number = 0;
		uint64_t newest_number = 0;
		received_window received;
		bool ack_pending = false;
		int32_t unacked = 0;
		stock::list < sent_record > records;
		rtt_state rtt;
		pace_state pace;
		int32_t rate_most = 0;
		reliable_sender reliable_out;
		reliable_receiver reliable_in;
		sequenced_sender sequenced_out;
		sequenced_receiver sequenced_in;
		stock::list < stock::list < uint8_t > > unreliable_out;
		int32_t unreliable_read = 0;
		stock::list < delivered > inbox;
		int32_t inbox_read = 0;
		link_counters counters;
		link_rates rates;

	};

	void link_begin ( link& of, int64_t now, const link_settings& settings );

	bool link_has_messages ( const link& of, int64_t now );

	uint64_t link_number ( uint64_t newest, uint16_t sequence );

	void link_seal ( const link& of, stock::list < uint8_t >& bytes );

	void link_build ( link& of, int64_t now, bool messages, stock::list < uint8_t >& out );

	void link_build_end ( const link& of, stock::list < uint8_t >& out );

	bool link_parse ( const uint8_t* body, int32_t size, stock::list < message_view >& out );

	bool link_read ( link& of, const uint8_t* bytes, int32_t size, int64_t now, const link_settings& settings );

	void link_acks ( link& of, uint16_t ack, uint32_t bits, int64_t now );

	void link_resolve ( link& of, int64_t now, const link_settings& settings );

	void link_note_sent ( link& of, int64_t now, int32_t size );

	void link_drop_unsent ( link& of );

	bool link_send ( link& of, channel on, const uint8_t* bytes, int32_t size, const link_settings& settings );

	bool link_receive ( link& of, delivered& out );

	const char* link_end_name ( link_end reason );

}