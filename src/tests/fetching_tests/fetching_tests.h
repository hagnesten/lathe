#pragma once

#include "tests/suite/suite.h"
#include "content/fetching/downloads/downloads.h"
#include "os/network/tcp/tcp.h"
#include "os/threading/threads/threads.h"
#include "stock/containers/list/list.h"
#include "stock/threading/atomic/atomic.h"

#define FETCHING_TESTS_PATIENCE 20000000000ll
#define FETCHING_TESTS_SIZE 300000
#define FETCHING_TESTS_ROUNDS 3000

namespace tests {

	enum class web_habit : int32_t {

		PLAIN,
		CHUNKED,
		BREAKS,
		NO_RANGES,
		MOVES,
		LOSES,
		FLICKERS

	};

	struct web_bench {

		os::tcp_socket listener;
		os::net_address place;
		os::thread thread;
		stock::atomic < int32_t > stop;
		stock::atomic < int32_t > habit;
		stock::atomic < int32_t > asked;
		stock::atomic < int32_t > resumed;
		stock::list < uint8_t > bytes;

		~web_bench ( );

	};

	bool web_bench_start ( web_bench& bench, check& report );

	void web_bench_work ( void* given );

	void web_bench_answer ( web_bench& bench, const os::tcp_socket& to, const stock::text& asked );

	stock::text web_bench_address ( const web_bench& bench, const char* path );

	bool web_bench_sink_start ( void* given, int64_t from, int64_t size );

	bool web_bench_sink_take ( void* given, const uint8_t* bytes, int32_t size );

	void web_addresses_are_read ( check& report );

	void a_plain_server_is_no_secret_one ( check& report );

	void downloads_come_whole_whatever_the_server_does ( check& report );

	void downloads_go_on_where_they_stopped ( check& report );

	void downloads_refuse_what_is_not_theirs ( check& report );

	void downloads_give_up_on_a_server_that_gets_nowhere ( check& report );

	void parts_are_fetched_while_a_game_runs ( check& report );

	void fetching_tests ( suite& into );

}