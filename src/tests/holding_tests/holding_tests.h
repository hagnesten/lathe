#pragma once

#include "tests/suite/suite.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "content/holding/holding.h"

#define HOLDING_BOSS "fedcba98765432100011223344556677"

namespace tests {

	struct holding_count {

		stock::atomic < int32_t > made;
		stock::atomic < int32_t > dropped;
		stock::atomic < int32_t > gate;

	};

	extern holding_count holding_counts;

	extern const content::held_kind holding_numbers;

	bool holding_number_make ( const stock::text& path, content::held_made& out );

	void* holding_number_twin ( const void* data );

	void holding_number_drop ( void* data );

	bool holding_wait ( const stock::text& path );

	void holding_keeps_files_while_wanted ( check& report );

	void holding_waits_for_all_a_file_needs ( check& report );

	void holding_shares_and_starts_over ( check& report );

	void keeping_answers_game_code ( check& report );

	void keeping_fills_the_picture_and_model_caches ( check& report );

	void keeping_fills_the_sound_cache ( check& report );

	void keeping_loads_for_a_shipped_game ( check& report );

	void ahead_view_lists_what_is_loaded ( check& report );

	void holding_tests ( suite& into );

}