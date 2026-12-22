#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/codecs/packing/packing.h"
#include "stock/codecs/sha/sha.h"
#include "stock/strings/text/text.h"
#include "net/transport/handshake/handshake.h"
#include "net/transport/links/links.h"

#define SEATING_TICKET_BYTES 16
#define SEATING_PROOF_LABEL "lathe password 1"
#define SEATING_LINKS_SPARE 4
#define SEATING_PATIENCE 5000000000ll
#define SEATING_PASSWORD_WAIT 1000000000ll
#define SEATING_GOODBYE 1000000000ll

namespace net {

	enum class door_state : uint8_t {

		SHUT,
		WAITING,
		REFUSED,
		TOLD,
		FETCHING,
		SEATED

	};

	struct door {

		door_state state = door_state::SHUT;
		int32_t seat = -1;
		int64_t due = 0;
		link_end why = link_end::NONE;

	};

	struct join_message {

		bool watching = false;
		bool returning = false;
		uint8_t ticket [ SEATING_TICKET_BYTES ] = { };
		uint8_t proof [ SHA256_SIZE ] = { };
		bool fetching = false;
		uint8_t level [ SHA256_SIZE ] = { };

	};

	void seating_write ( const join_message& given, stock::pack_writer& out );

	bool seating_read ( stock::pack_reader& in, join_message& out );

	void seating_refuse_write ( link_end why, stock::pack_writer& out );

	bool seating_refuse_read ( stock::pack_reader& in, link_end& out );

	void seating_proof ( const stock::text& password, const handshake_script& said, uint8_t* out );

}