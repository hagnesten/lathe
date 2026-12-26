#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/network/addresses/addresses.h"
#include "os/network/tcp/tcp.h"
#include "workshop/actions/actions.h"

#define HAILING_FOLDER "open"
#define HAILING_ENDING ".editor"
#define HAILING_NOTE "lathe editor 1"
#define HAILING_HEAD "lathe hail 1 "
#define HAILING_HEAD_SIZE 13
#define HAILING_KEY 32
#define HAILING_KEY_LETTERS 64
#define HAILING_DIGITS 8
#define HAILING_ASK 87
#define HAILING_SAID 20
#define HAILING_MOST 0x1000000u
#define HAILING_CHUNK 65536
#define HAILING_CLIENTS 16
#define HAILING_IDLE 10000000000ll
#define HAILING_REACH 2000000000ll
#define HAILING_WAIT 600000000000ll

namespace program {

	struct hail_client {

		os::tcp_socket socket;
		stock::list < uint8_t > in;
		stock::list < uint8_t > out;
		int32_t sent = 0;
		int64_t heard = 0;

	};

	struct hail_door {

		os::tcp_socket listener;
		os::net_address place;
		stock::text key;
		stock::text note;
		stock::text project;
		stock::list < hail_client* > clients;

		hail_door ( ) = default;

		hail_door ( const hail_door& ) = delete;

		hail_door& operator = ( const hail_door& ) = delete;

		~hail_door ( );

	};

	struct hail_editor {

		stock::text note;
		stock::text key;
		stock::text project;
		uint16_t port = 0;
		int64_t since = 0;

	};

	typedef workshop::action_result ( *hail_answer ) ( void* given, const stock::text& line );

	bool hailing_folder ( stock::text& out );

	bool hailing_open ( hail_door& door, const stock::text& folder, const stock::text& project, stock::text& why );

	bool hailing_write ( const hail_door& door );

	void hailing_project ( hail_door& door, const stock::text& project );

	void hailing_close ( hail_door& door );

	void hailing_poll ( hail_door& door, int64_t now, hail_answer answer, void* given );

	void hailing_welcome ( hail_door& door, int64_t now );

	bool hailing_hear ( const hail_door& door, hail_client& client, int64_t now, hail_answer answer, void* given );

	bool hailing_known ( const hail_door& door, const hail_client& client, int32_t& size );

	void hailing_say ( hail_client& client, const workshop::action_result& done );

	bool hailing_send ( hail_client& client, int64_t now );

	bool hailing_size ( const uint8_t* letters, int32_t& out );

	bool hailing_read ( const stock::text& path, hail_editor& out );

	void hailing_find ( const stock::text& folder, stock::list < hail_editor >& out );

	bool hailing_there ( const hail_editor& of );

	bool hailing_ask ( const hail_editor& of, const stock::text& line, workshop::action_result& out );

	bool hailing_pick ( const stock::list < hail_editor >& open, const stock::text& project, hail_editor& out, stock::text& why );

	int32_t hailing_run ( const stock::list < stock::text >& arguments );

	int32_t hailing_hand ( const stock::text& line, const char* project );

	int32_t hailing_link ( const stock::list < stock::text >& arguments );

}