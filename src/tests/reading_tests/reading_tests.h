#pragma once

#include "tests/suite/suite.h"
#include "stock/strings/text/text.h"

#define READING_TESTS_FILE_SIZE ( 3 * 1024 * 1024 + 517 )

namespace tests {

	uint8_t reading_byte ( int64_t at );

	bool reading_sample ( check& report, stock::text& folder, stock::text& path );

	bool reading_matches ( const uint8_t* got, int64_t from, int64_t size );

	void reads_land_whole_at_their_offsets ( check& report );

	void reads_past_the_end_stop_short ( check& report );

	void bad_reads_are_refused ( check& report );

	void waiting_reads_go_by_priority_then_order ( check& report );

	void reads_can_be_canceled_waiting_or_running ( check& report );

	void many_small_reads_all_arrive ( check& report );

	void uncached_reads_need_aligned_pieces ( check& report );

	void readers_stop_with_reads_in_flight ( check& report );

	void reading_tests ( suite& into );

}