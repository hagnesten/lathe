#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"

#define SQUEEZING_KINDS 7
#define SQUEEZING_ROUNDS 600

namespace tests {

	void squeezing_sample ( int32_t kind, int32_t size, stock::list < uint8_t >& out );

	void squeezing_gives_back_what_it_took ( check& report );

	void squeezing_reads_a_block_written_by_hand ( check& report );

	void squeezing_makes_game_files_small ( check& report );

	void squeezing_survives_damage ( check& report );

	void squeezing_tests ( suite& into );

}