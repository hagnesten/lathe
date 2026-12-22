#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define TRACKED_TEST_ROW 5760
#define TRACKED_TEST_TICK 960
#define TRACKED_TEST_HERTZ 261.34375

namespace tests {

	struct tracked_bits {

		stock::list < uint8_t > bytes;
		int32_t at = 0;

		void put ( int32_t value, int32_t count );

	};

	struct tracked_sound {

		stock::list < float > left;
		stock::list < float > right;
		int64_t length = 0;
		int64_t loop_start = 0;

		double hertz ( int32_t from, int32_t count ) const;

	};

	void tracked_put ( stock::list < uint8_t >& out, int32_t at, int64_t value, int32_t count );

	void tracked_word ( stock::list < uint8_t >& out, int32_t at, const char* words );

	int32_t tracked_wave_value ( int32_t which, int32_t i );

	void tracked_mod ( stock::list < uint8_t >& out, const uint8_t* orders, int32_t order_count, int32_t patterns );

	void tracked_mod_cell ( stock::list < uint8_t >& out, int32_t row, int32_t channel, int32_t period, int32_t sample, int32_t effect, int32_t value );

	void tracked_s3m ( stock::list < uint8_t >& out, const uint8_t* packed, int32_t size, int32_t rate );

	void tracked_xm ( stock::list < uint8_t >& out, const uint8_t* packed, int32_t size, int32_t rows, bool even );

	void tracked_it ( stock::list < uint8_t >& out, const uint8_t* packed, int32_t size, int32_t rows );

	bool tracked_play ( check& report, const stock::list < uint8_t >& bytes, int32_t frames, tracked_sound& out );

	void tracked_mod_plays_in_time_and_tune ( check& report );

	void tracked_slides_move_by_the_tick ( check& report );

	void tracked_rows_are_held_repeated_and_jumped ( check& report );

	void tracked_s3m_plays_packed_patterns ( check& report );

	void tracked_xm_plays_envelopes_and_loops ( check& report );

	void tracked_it_plays_behind_its_notes ( check& report );

	void tracked_it_unpacks_its_samples ( check& report );

	void tracked_songs_loop_as_streams ( check& report );

	void tracked_songs_refuse_what_is_damaged ( check& report );

	void tracked_songs_play_from_a_game ( check& report );

	void tracked_tests ( suite& all );

}