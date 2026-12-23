#pragma once

#include "tests/suite/suite.h"
#include "net/web/visits/visits.h"
#include "os/network/tcp/tcp.h"
#include "program/paging/paging.h"
#include "tests/vp8_tests/vp8_tests.h"
#include "tests/vp8_tools/vp8_tools.h"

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

	bool page_upgrade ( net::visit_desk& of, page_guest& guest, int64_t now );

	stock::text page_answer ( net::visit_desk& of, const stock::text& asked );

	void a_page_is_served_and_its_key_opens_the_game ( check& report );

	void a_page_turns_away_whoever_breaks_its_rules ( check& report );

	void what_a_page_sends_becomes_input ( check& report );

	void a_phone_tells_where_it_is_once_its_player_agrees ( check& report );

	void a_phone_faces_where_its_back_or_its_top_points ( check& report );

	void a_text_field_in_use_is_told_to_the_page ( check& report );

	void the_oldest_page_plays_and_the_rest_watch ( check& report );

	int32_t page_films ( stock::list < uint8_t >& got, vp8_reader& reader, bool& whole, bool& fine );

	void a_page_that_falls_behind_a_video_joins_at_a_whole_picture ( check& report );

	void a_video_that_rests_gets_finer ( check& report );

	void a_written_jpeg_reads_back_close ( check& report );

	void sound_nobody_plays_is_kept_for_the_page ( check& report );

	void paging_tests ( suite& into );

}