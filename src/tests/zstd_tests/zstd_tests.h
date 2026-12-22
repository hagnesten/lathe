#pragma once

#include "tests/suite/suite.h"
#include "stock/codecs/zstd/unpacking/unpacking.h"
#include "stock/containers/list/list.h"

namespace tests {

	struct zstd_run {

		int32_t run = 0;
		int32_t match = 0;
		int32_t offset_code = 0;
		uint32_t offset_rest = 0;

	};

	struct zstd_bit_list {

		stock::list < uint8_t > bits;

		void high_first ( uint32_t value, int32_t count );

		void low_first ( uint32_t value, int32_t count );

		void close_backward ( stock::list < uint8_t >& into ) const;

		void close_forward ( stock::list < uint8_t >& into ) const;

	};

	void zstd_put_frame ( stock::list < uint8_t >& into, int32_t kind, const stock::list < uint8_t >& body, int32_t length );

	void zstd_put_shares ( stock::list < uint8_t >& into, const int16_t* shares, int32_t symbols, int32_t accuracy );

	void zstd_put_runs ( stock::list < uint8_t >& into, const zstd_run* runs, int32_t count, bool described );

	void zstd_put_letters ( stock::list < uint8_t >& into, const uint8_t* letters, int32_t count, bool four );

	void zstd_block ( stock::list < uint8_t >& into, bool described );

	bool zstd_gives ( const stock::list < uint8_t >& file, const char* wanted, int32_t size );

	void xxhash_matches_its_known_sums ( check& report );

	void zstd_reads_stored_and_repeated_blocks ( check& report );

	void zstd_reads_coded_letters_and_runs ( check& report );

	void zstd_repeats_recent_offsets ( check& report );

	void zstd_survives_damage ( check& report );

	void zstd_tests ( suite& into );

}