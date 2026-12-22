#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/codecs/packing/packing.h"
#include "os/network/addresses/addresses.h"
#include "os/network/sockets/sockets.h"
#include "world/world/world.h"
#include "world/reels/reels.h"
#include "net/transport/packets/packets.h"
#include "net/sessions/rights/rights.h"
#include "net/sessions/seating/seating.h"

#define HEIRS_EVERY 1000000000ll
#define HEIRS_HELD_LEAST 15000000000ll
#define HEIRS_NOBODY -1
#define HEIRS_WAITING_MOST 64
#define HEIRS_SEATS_MOST 2048

namespace net {

	struct heir_seat {

		bool taken = false;
		bool away = false;
		bool ticketed = false;
		uint8_t ticket [ SEATING_TICKET_BYTES ] = { };
		rights_held rights;

	};

	struct heir_copy {

		int64_t tick = -1;
		int32_t host = HEIRS_NOBODY;
		stock::list < uint8_t > types;
		world::reel_state state;
		stock::list < heir_seat > seats;

	};

	struct heir_door {

		uint16_t port = 0;
		uint8_t key [ PACKETS_KEY_BYTES ] = { };

	};

	struct next_host {

		bool known = false;
		bool beside = false;
		os::net_address address;
		uint8_t key [ PACKETS_KEY_BYTES ] = { };

	};

	struct heir_sending {

		int32_t slot = HEIRS_NOBODY;
		int64_t due = 0;
		heir_copy last;
		next_host next;

	};

	struct heir_keeping {

		heir_copy copy;
		uint8_t secret [ PACKETS_KEY_BYTES ] = { };
		os::udp_socket place;
		os::net_address at;

		heir_keeping ( ) = default;

		heir_keeping ( const heir_keeping& ) = delete;

		heir_keeping& operator = ( const heir_keeping& ) = delete;

		~heir_keeping ( );

	};

	bool heirs_copy_write ( const heir_copy& before, const heir_copy& now, stock::pack_writer& out );

	bool heirs_copy_read ( stock::pack_reader& in, heir_copy& into );

	void heirs_world ( const heir_copy& of, stock::list < uint8_t >& out );

	void heirs_seat_write ( const heir_seat& one, stock::pack_writer& out );

	bool heirs_seat_read ( stock::pack_reader& in, heir_seat& out );

	void heirs_door_write ( const heir_door& given, stock::pack_writer& out );

	bool heirs_door_read ( stock::pack_reader& in, heir_door& out );

	void heirs_next_write ( const next_host& given, stock::pack_writer& out );

	bool heirs_next_read ( stock::pack_reader& in, next_host& out );

}