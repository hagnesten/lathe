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
		END

	};

	enum class note_refusal : uint8_t {

		NONE,
		VERSION,
		NO_SUCH_CODE,
		TOO_MANY_TRIES,
		ROOM_FULL,
		RELAY_FULL,
		NO_ANSWER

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

	};

	bool notes_is ( const uint8_t* bytes, int32_t size );

	void notes_write ( const note& made, stock::list < uint8_t >& out );

	bool notes_read ( const uint8_t* bytes, int32_t size, note& out );

	void notes_body_write ( stock::pack_writer& out, const note& made );

	void notes_body_read ( stock::pack_reader& in, note& out );

	void notes_place_write ( stock::pack_writer& out, const os::net_address& place );

	void notes_place_read ( stock::pack_reader& in, os::net_address& out );

	bool notes_code_read ( const char* given, char* out );

	void notes_code_say ( const char* code, stock::text& out );

	const char* notes_refusal_name ( note_refusal of );

}