#pragma once

#include "tests/suite/suite.h"

namespace tests {

	struct counted {

		int32_t* alive = nullptr;
		int32_t value = 0;

		counted ( int32_t* tally, int32_t held );

		counted ( const counted& other );

		counted ( counted&& other );

		~counted ( );

		counted& operator = ( const counted& other );

		counted& operator = ( counted&& other );

	};

	void bytes_copy_fill_and_compare ( check& report );

	void bytes_move_handles_overlap ( check& report );

	void memory_slots_cover_every_size ( check& report );

	void memory_blocks_keep_their_bytes ( check& report );

	void memory_counts_follow_use ( check& report );

	void list_grows_and_keeps_order ( check& report );

	void list_inserts_and_removes ( check& report );

	void list_runs_constructors_and_destructors ( check& report );

	void list_sorts_stably ( check& report );

	void text_compares_and_searches ( check& report );

	void utf8_reads_and_writes_every_length ( check& report );

	void utf8_rejects_bad_bytes ( check& report );

	void wide_text_round_trips ( check& report );

	void writer_formats_numbers ( check& report );

	void arguments_split_like_windows ( check& report );

	void dates_split_and_write ( check& report );

	void reckoning_works_out_what_is_typed ( check& report );

	void stock_tests ( suite& into );

}