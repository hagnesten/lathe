#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"

namespace tests {

	void wav_build ( stock::list < uint8_t >& out, uint16_t code, int32_t channels, int32_t rate, int32_t bits, const uint8_t* data, int32_t data_size, bool odd_chunk );

	void wav_round_trips_every_kind ( check& report );

	void wav_reads_other_depths_and_skips_chunks ( check& report );

	void wav_refuses_damaged_files ( check& report );

	void wav_survives_random_damage ( check& report );

	void wav_tests ( suite& into );

}