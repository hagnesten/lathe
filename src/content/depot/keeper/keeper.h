#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "content/depot/speaking/speaking.h"
#include "os/files/files/files.h"
#include "os/network/tcp/tcp.h"

#define KEEPER_CLIENTS_MOST 1024
#define KEEPER_CHUNK 262144
#define KEEPER_HELD_MOST 0x40000000ll
#define KEEPER_ROOM 0x1900000000ll
#define KEEPER_ROOM_LEAST 0x100000ll
#define KEEPER_IDLE 120000000000ll
#define KEEPER_STUCK 30000000000ll
#define KEEPER_SAVE_EVERY 60000000000ll
#define KEEPER_USES "uses"
#define KEEPER_USES_MARK 0x5345534Cu
#define KEEPER_USES_HEAD 8
#define KEEPER_USES_EACH 24

namespace content {

	struct keeper_entry {

		int64_t size = 0;
		int64_t used = 0;

	};

	struct keeper_client {

		os::tcp_socket socket;
		bool known = false;
		bool greeted = false;
		uint8_t ours [ SPEAKING_NONCE ] = { };
		uint8_t theirs [ SPEAKING_NONCE ] = { };
		bool headed = false;
		speaking_head head;
		stock::list < uint8_t > in;
		stock::list < uint8_t > out;
		int32_t sent = 0;
		os::file giving;
		int64_t at = 0;
		int64_t left = 0;
		int64_t booked = 0;
		int64_t heard = 0;

	};

	struct keeper_use {

		cache_key key;
		int64_t used = 0;

	};

	struct keeper {

		stock::text folder;
		os::tcp_socket listener;
		os::net_address place;
		bool locked = false;
		uint8_t key [ SPEAKING_KEY ] = { };
		int64_t room = KEEPER_ROOM;
		stock::table < cache_key, keeper_entry > entries;
		int64_t total = 0;
		stock::list < keeper_client* > clients;
		int64_t held = 0;
		int64_t given = 0;
		int64_t missed = 0;
		int64_t taken = 0;
		int64_t refused = 0;
		int64_t dropped = 0;
		bool changed = false;
		int64_t saved = 0;

		keeper ( ) = default;
		keeper ( const keeper& ) = delete;
		keeper& operator = ( const keeper& ) = delete;
		~keeper ( );

	};

	bool keeper_open ( keeper& of, const stock::text& folder, const os::net_address& at, const stock::text& word, stock::text& why );

	void keeper_close ( keeper& of );

	void keeper_index ( keeper& of );

	void keeper_uses_save ( keeper& of );

	void keeper_trim ( keeper& of );

	void keeper_step ( keeper& of, int64_t nanoseconds );

	void keeper_welcome ( keeper& of, int64_t now );

	bool keeper_hear ( keeper& of, keeper_client& client, int64_t now );

	bool keeper_tell ( keeper& of, keeper_client& client, int64_t now );

	bool keeper_answer ( keeper& of, keeper_client& client );

	void keeper_say ( keeper_client& client, speaking_state state, const uint8_t* body, int32_t size );

	void keeper_give ( keeper& of, keeper_client& client );

	speaking_state keeper_take ( keeper& of, const cache_key& key, const stock::list < uint8_t >& bytes );

	bool keeper_late ( const keeper_client& client, int64_t now );

}