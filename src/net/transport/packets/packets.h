#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/codecs/packing/packing.h"

#define PACKETS_SIZE_MOST 1200
#define PACKETS_CHECK_BYTES 4
#define PACKETS_HEADER_BYTES 9
#define PACKETS_BODY_MOST ( PACKETS_SIZE_MOST - PACKETS_HEADER_BYTES - PACKETS_CHECK_BYTES )
#define PACKETS_HELLO_BYTES 256
#define PACKETS_HELLO_SEED 0x4C4E4554u
#define PACKETS_TOKEN_BYTES 16
#define PACKETS_WIRE_OVERHEAD 28

namespace net {

	enum class packet_kind : uint8_t {

		NONE,
		REQUEST,
		CHALLENGE,
		RESPONSE,
		ACCEPT,
		DENY,
		PAYLOAD,
		DISCONNECT,
		COUNT

	};

	enum class deny_reason : uint8_t {

		NONE,
		FULL,
		VERSION

	};

	struct hello {

		packet_kind kind = packet_kind::NONE;
		uint64_t protocol = 0;
		uint32_t version = 0;
		uint64_t salt = 0;
		uint8_t token [ PACKETS_TOKEN_BYTES ] = { };
		uint64_t key = 0;
		uint16_t slot = 0;
		deny_reason reason = deny_reason::NONE;

	};

	struct packet_header {

		packet_kind kind = packet_kind::PAYLOAD;
		uint16_t sequence = 0;
		uint16_t ack = 0;
		uint32_t ack_bits = 0;

	};

	uint32_t packet_check ( const uint8_t* bytes, int32_t size, uint32_t seed );

	void packet_seal ( stock::list < uint8_t >& bytes, uint32_t seed );

	bool packet_checked ( const uint8_t* bytes, int32_t size, uint32_t seed );

	uint32_t packet_key_seed ( uint64_t key );

	bool packet_is_hello ( packet_kind kind );

	void hello_write ( const hello& made, stock::list < uint8_t >& out );

	bool hello_read ( const uint8_t* bytes, int32_t size, hello& out );

	void header_write ( stock::pack_writer& out, const packet_header& made );

	bool header_read ( stock::pack_reader& in, packet_header& out );

	const char* packet_kind_name ( packet_kind kind );

	const char* deny_reason_name ( deny_reason reason );

}