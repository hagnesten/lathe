#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/ciphers/curve25519/curve25519.h"
#include "stock/codecs/packing/packing.h"
#include "stock/strings/text/text.h"
#include "net/web/certificates/certificates.h"
#include "net/web/secrets/secrets.h"

#define SECURE_MESSAGE_MOST 131072
#define SECURE_RECORDS_A_KEY 8388608ull
#define SECURE_GROUP_X25519 0x001D
#define SECURE_VERSION 0x0304

namespace net {

	enum class secure_state : uint8_t {

		CLOSED,
		GREETED,
		ANSWERED,
		FACTS,
		SHOWN,
		PROVEN,
		OPEN,
		ENDED,
		FAILED

	};

	enum class secure_message : uint8_t {

		CLIENT_HELLO = 1,
		SERVER_HELLO = 2,
		TICKET = 4,
		EXTENSIONS = 8,
		CERTIFICATE = 11,
		CERTIFICATE_ASKED = 13,
		CERTIFICATE_PROOF = 15,
		FINISHED = 20,
		KEY_UPDATE = 24

	};

	enum class secure_extension : uint16_t {

		NAME = 0,
		GROUPS = 10,
		SIGNATURES = 13,
		VERSIONS = 43,
		KEY = 51

	};

	struct byte_reader {

		const uint8_t* bytes = nullptr;
		int32_t left = 0;
		bool failed = false;

		uint32_t number ( int32_t count );

		byte_reader inside ( int32_t length_bytes );

		const uint8_t* raw ( int32_t count );

	};

	struct secure_client {

		secure_state state = secure_state::CLOSED;
		stock::text name;
		const stock::list < certificate >* roots = nullptr;
		int64_t today = 0;
		uint8_t secret [ CURVE25519_BYTES ] = { };
		uint8_t session [ 32 ] = { };
		int32_t session_size = 0;
		stock::sha256 said;
		uint8_t master [ SECRETS_BYTES ] = { };
		traffic_secret inward;
		traffic_secret outward;
		stock::list < certificate > chain;
		bool asked = false;
		stock::list < uint8_t > asked_with;
		stock::list < uint8_t > received;
		stock::list < uint8_t > messages;
		stock::list < uint8_t > outgoing;
		stock::list < uint8_t > plain;
		stock::text problem;

	};

	void secure_drop ( stock::list < uint8_t >& from, int32_t amount );

	void secure_number ( uint32_t value, int32_t count, stock::list < uint8_t >& out );

	void secure_length ( stock::list < uint8_t >& out, int32_t from, int32_t count );

	bool secure_start ( secure_client& of, const stock::text& name, const stock::list < certificate >* roots, int64_t today );

	void secure_greeting ( const secure_client& of, const uint8_t* random, stock::list < uint8_t >& out );

	void secure_say ( secure_client& of, const stock::list < uint8_t >& message );

	bool secure_fail ( secure_client& of, const char* why );

	bool secure_feed ( secure_client& of, const uint8_t* bytes, int32_t size );

	bool secure_record ( secure_client& of, record_kind kind, const uint8_t* bytes, int32_t size );

	bool secure_messages ( secure_client& of );

	bool secure_message_take ( secure_client& of, secure_message kind, const uint8_t* whole, int32_t size );

	bool secure_answer ( secure_client& of, byte_reader& in );

	bool secure_facts ( secure_client& of, byte_reader& in );

	bool secure_shown ( secure_client& of, byte_reader& in );

	bool secure_proof ( secure_client& of, byte_reader& in );

	bool secure_finish ( secure_client& of, byte_reader& in );

	void secure_reply ( secure_client& of );

	bool secure_turn_key ( secure_client& of, byte_reader& in );

	bool secure_send ( secure_client& of, const uint8_t* bytes, int32_t size );

	void secure_end ( secure_client& of );

}