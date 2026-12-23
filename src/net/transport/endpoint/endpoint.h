#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/text/text.h"
#include "os/network/addresses/addresses.h"
#include "net/transport/links/links.h"
#include "net/transport/wires/wires.h"
#include "net/transport/handshake/handshake.h"
#include "net/simulation/simulator/simulator.h"

#define ENDPOINT_NONE -1
#define ENDPOINT_RECEIVES_MOST 4096
#define ENDPOINT_ACCEPTS_MOST 16
#define ENDPOINT_GOODBYES 3
#define ENDPOINT_AWAY 100000000ll
#define ENDPOINT_NO_RANDOM "the system gave no random bytes for the connection keys"

namespace net {

	enum class link_event_kind : uint8_t {

		CONNECTED,
		ENDED

	};

	struct link_event {

		link_event_kind kind = link_event_kind::CONNECTED;
		int32_t link = ENDPOINT_NONE;
		link_end why = link_end::NONE;

	};

	struct endpoint_joining {

		hello said;
		os::net_address from;

	};

	struct endpoint {

		link_settings settings;
		net_wire wire;
		simulator sim;
		bool serving = false;
		int64_t updated = 0;
		uint8_t secret [ HANDSHAKE_SECRET_BYTES ] = { };
		uint8_t identity [ PACKETS_KEY_BYTES ] = { };
		uint8_t open_key [ PACKETS_KEY_BYTES ] = { };
		stock::list < endpoint_joining > joining;
		stock::random_state random;
		stock::list < link > links;
		stock::list < link_event > events;
		link_counters counters;
		stock::list < uint8_t > room;
		stock::list < uint8_t > scratch;

		endpoint ( ) = default;

		endpoint ( const endpoint& ) = delete;

		endpoint& operator = ( const endpoint& ) = delete;

		~endpoint ( );

	};

	bool endpoint_start ( endpoint& of, const link_settings& settings, stock::text& why );

	bool endpoint_open_socket ( endpoint& of, const link_settings& settings, const os::net_address& at, stock::text& why );

	bool endpoint_open_hub ( endpoint& of, const link_settings& settings, wire_hub& hub, stock::text& why );

	void endpoint_simulate ( endpoint& of, const sim_settings& settings );

	void endpoint_serve ( endpoint& of );

	bool endpoint_connect ( endpoint& of, const os::net_address& server, int64_t now, stock::text& why );

	bool endpoint_offer ( endpoint& of, const os::net_address& relay, bool hidden, const stock::text& code, int64_t now, stock::text& why );

	int32_t endpoint_update ( endpoint& of, int64_t now );

	void endpoint_return ( endpoint& of, int64_t now );

	void endpoint_take ( endpoint& of, const uint8_t* bytes, int32_t size, const os::net_address& from, int64_t now );

	void endpoint_take_hello ( endpoint& of, const uint8_t* bytes, int32_t size, const os::net_address& from, int64_t now );

	void endpoint_take_response ( endpoint& of, const hello& given, const os::net_address& from, int64_t now );

	void endpoint_accept ( endpoint& of, const hello& given, const os::net_address& from, int64_t now );

	void endpoint_take_challenge ( endpoint& of, const hello& given, int64_t now );

	void endpoint_take_accept ( endpoint& of, const hello& given, int64_t now );

	void endpoint_put ( endpoint& of, const os::net_address& to, const uint8_t* bytes, int32_t size, int64_t now );

	void endpoint_put_hello ( endpoint& of, const hello& made, const os::net_address& to, int64_t now );

	void endpoint_flush ( endpoint& of, int32_t index, int64_t now );

	void endpoint_end ( endpoint& of, int32_t index, link_end why, int64_t now );

	int32_t endpoint_find ( const endpoint& of, const os::net_address& peer );

	int32_t endpoint_free_slot ( endpoint& of );

	bool endpoint_send ( endpoint& of, int32_t index, channel on, const void* bytes, int32_t size );

	bool endpoint_receive ( endpoint& of, int32_t index, delivered& out );

	bool endpoint_connected ( const endpoint& of, int32_t index );

	int32_t endpoint_count ( const endpoint& of );

	void endpoint_disconnect ( endpoint& of, int32_t index, int64_t now );

	void endpoint_close ( endpoint& of, int64_t now );

	link_end endpoint_refusal ( note_refusal why );

	bool endpoint_draw ( endpoint& of, void* into, int32_t size );

	void endpoint_rate ( endpoint& of, int32_t index, int32_t most );

	const link* endpoint_link ( const endpoint& of, int32_t index );

	os::net_address endpoint_address ( const endpoint& of );

}