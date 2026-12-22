#pragma once

#include "tests/suite/suite.h"
#include "net/web/visits/visits.h"
#include "os/network/tcp/tcp.h"
#include "program/paging/paging.h"

#define PAGING_TEST_TURNS 2000

namespace tests {

	struct page_guest {

		os::tcp_socket link;
		stock::list < uint8_t > got;
		bool ended = false;

		~page_guest ( );

	};

	bool page_call ( net::visit_desk& of, page_guest& guest );

	bool page_say ( page_guest& guest, const void* bytes, int32_t size );

	bool page_words ( page_guest& guest, const stock::text& words );

	void page_hear ( net::visit_desk& of, page_guest& guest, int32_t least, int64_t now );

	bool page_enter ( net::visit_desk& of, page_guest& guest );

	stock::text page_answer ( net::visit_desk& of, const stock::text& asked );

	void a_page_is_served_and_its_key_opens_the_game ( check& report );

	void a_page_turns_away_whoever_breaks_its_rules ( check& report );

	void what_a_page_sends_becomes_input ( check& report );

	void the_oldest_page_plays_and_the_rest_watch ( check& report );

	void a_written_jpeg_reads_back_close ( check& report );

	void sound_nobody_plays_is_kept_for_the_page ( check& report );

	void paging_tests ( suite& into );

}