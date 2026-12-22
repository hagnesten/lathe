#pragma once

#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/network/tcp/tcp.h"
#include "net/web/errands/errands.h"
#include "tests/secure_tests/secure_tests.h"
#include "tests/suite/suite.h"

#define WEB_TEST_WAIT 20000000000ll

namespace tests {

	struct web_server {

		os::tcp_socket listener;
		os::net_address at;
		os::tcp_socket stream;
		secure_host* secret = nullptr;
		stock::list < uint8_t > got;
		stock::list < uint8_t > sending;
		stock::list < stock::text > asked;
		stock::text other;
		bool talking = false;
		bool closing = false;
		int32_t pongs = 0;

		~web_server ( );

	};

	bool web_server_open ( web_server& of );

	void web_server_turn ( web_server& of );

	void web_server_say ( web_server& of, const void* bytes, int32_t size );

	void web_server_answer ( web_server& of, const stock::text& head );

	void web_server_frames ( web_server& of );

	stock::text web_address ( const web_server& of, const char* path );

	const net::errand& web_wait ( net::errands& of, int32_t number, web_server& server, web_server* second = nullptr );

	int32_t web_get ( net::errands& of, const stock::text& address );

	bool web_told ( const net::errand& of, const char* body );

	void web_addresses_are_read_and_followed ( check& report );

	void web_answers_come_whole_however_they_are_cut ( check& report );

	void packed_web_answers_are_unpacked ( check& report );

	void damaged_web_answers_are_refused ( check& report );

	void socket_frames_match_rfc_6455 ( check& report );

	void damaged_socket_frames_end_the_connection ( check& report );

	void names_are_looked_up_from_replies_and_files ( check& report );

	void web_requests_are_answered_and_sent_on ( check& report );

	void a_secure_request_trusts_the_pinned_certificate_only ( check& report );

	void words_and_bytes_go_both_ways_over_a_socket ( check& report );

	void a_game_asks_the_web_from_a_system ( check& report );

	void web_tests ( suite& into );

}