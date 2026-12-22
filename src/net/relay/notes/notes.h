#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/codecs/packing/packing.h"
#include "stock/strings/text/text.h"
#include "os/network/addresses/addresses.h"

#define NOTES_PROTOCOL 0x59414C4552485441ull
#define NOTES_VERSION 1
#define NOTES_FIRST 64
#define NOTES_ASK_BYTES 128
#define NOTES_CARRY_BYTES 3
#define NOTES_SECRET_BYTES 16
#define NOTES_CODE_LETTERS 8
#define NOTES_CODE_FROM "23456789ABCDEFGHJKMNPQRSTUVWXYZ"
#define NOTES_CODE_CHOICES 31
#define NOTES_CARDS_MOST 6
#define NOTES_NAME_MOST 32
#define NOTES_LINE_MOST 64

namespace net {

	enum class note_kind : uint8_t {

		NONE = 0,
		ASK = NOTES_FIRST,
		CHECK,
		SEATED,
		REFUSED,
		GUEST,
		MET,
		CARRY,
		KEEP,
		KEPT,
		GONE,
		LEAVE,
		PROBE,
		PROBED,
		CARD,
		LOOK,
		LISTED,
		SEEK,
		WAITING,
		MATCHED,
		UNSEEK,
		END

	};

	enum class note_refusal : uint8_t {

		NONE,
		VERSION,
		NO_SUCH_CODE,
		TOO_MANY_TRIES,
		ROOM_FULL,
		RELAY_FULL,
		ASKED_TOO_OFTEN,
		NO_ANSWER

	};

	struct relay_card {

		char code [ NOTES_CODE_LETTERS + 1 ] = { };
		uint16_t players = 0;
		uint16_t most = 0;
		bool locked = false;
		uint64_t kind = 0;
		stock::text name;
		stock::text details;
		stock::text level;

		bool operator == ( const relay_card& other ) const;

	};

	struct relay_wish {

		uint64_t kind = 0;
		uint8_t players = 2;
		int32_t skill = 0;
		uint32_t reach = 100;
		uint64_t group = 0;
		uint8_t group_players = 1;
		bool may_host = true;

	};

	struct note {

		note_kind kind = note_kind::NONE;
		uint32_t version = NOTES_VERSION;
		uint64_t salt = 0;
		uint8_t check [ NOTES_SECRET_BYTES ] = { };
		uint8_t pass [ NOTES_SECRET_BYTES ] = { };
		uint8_t pair [ NOTES_SECRET_BYTES ] = { };
		bool hosting = false;
		bool hidden = false;
		char code [ NOTES_CODE_LETTERS + 1 ] = { };
		uint16_t number = 0;
		note_refusal refusal = note_refusal::NONE;
		os::net_address place;
		uint64_t game = 0;
		uint16_t first = 0;
		relay_wish wish;
		stock::list < relay_card > cards;

	};

	bool notes_is ( const uint8_t* bytes, int32_t size );

	void notes_write ( const note& made, stock::list < uint8_t >& out );

	bool notes_read ( const uint8_t* bytes, int32_t size, note& out );

	void notes_body_write ( stock::pack_writer& out, const note& made );

	void notes_body_read ( stock::pack_reader& in, note& out );

	void notes_place_write ( stock::pack_writer& out, const os::net_address& place );

	void notes_place_read ( stock::pack_reader& in, os::net_address& out );

	void notes_wish_write ( stock::pack_writer& out, const relay_wish& wish );

	void notes_wish_read ( stock::pack_reader& in, relay_wish& out );

	void notes_card_write ( stock::pack_writer& out, const relay_card& card );

	void notes_card_read ( stock::pack_reader& in, relay_card& out );

	void notes_text_write ( stock::pack_writer& out, const stock::text& given, int32_t most );

	void notes_text_read ( stock::pack_reader& in, stock::text& out, int32_t most );

	bool notes_code_read ( const char* given, char* out );

	void notes_code_say ( const char* code, stock::text& out );

	const char* notes_refusal_name ( note_refusal of );

}