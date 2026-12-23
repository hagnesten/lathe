#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/json/json.h"
#include "os/network/tcp/tcp.h"
#include "world/world/world.h"

#define FEEDING_EVERY 100000000ll
#define FEEDING_AGAIN 1000000000ll
#define FEEDING_PATIENCE 2000000000ll
#define FEEDING_READS_MOST 16

namespace match {

	struct match_feed {

		stock::list < stock::text > names;
		os::net_address to;
		os::tcp_socket link;
		stock::text request;
		int32_t sent = 0;
		uint64_t sending = 0;
		uint64_t told = 0;
		int64_t next_at = 0;
		int64_t give_up = 0;

		match_feed ( ) = default;

		match_feed ( const match_feed& ) = delete;

		match_feed& operator = ( const match_feed& ) = delete;

		~match_feed ( );

	};

	bool feeding_open ( match_feed& of, const stock::text& names, const char* port, stock::text& why );

	void feeding_update ( match_feed& of, world::world& in, int64_t now );

	void feeding_begin ( match_feed& of, world::world& in, int64_t now );

	bool feeding_go_on ( match_feed& of );

	void feeding_say ( const match_feed& of, world::world& in, stock::json_writer& out );

	void feeding_record ( const world::world& in, const world::type_record& record, const uint8_t* cell, stock::json_writer& out );

	void feeding_field ( const world::world& in, const world::field_record& field, const uint8_t* cell, stock::json_writer& out );

	void feeding_list ( const world::world& in, const world::field_record& field, const uint8_t* cell, stock::json_writer& out );

	void feeding_value ( const world::world& in, const world::field_record& field, const uint8_t* cell, stock::json_writer& out );

	void feeding_whole ( const world::field_record& field, const uint8_t* cell, stock::json_writer& out );

	uint32_t feeding_net ( const world::world& in, world::entity which );

}