#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "tests/bit_tools/bit_tools.h"

#define FLAC_TOOLS_PARTS 4

namespace tests {

	enum class flac_shape : int32_t {

		VERBATIM,
		FIXED,
		LINEAR

	};


	struct flac_plan {

		int32_t rate = 44100;
		int32_t bits = 16;
		int32_t block = 192;
		int32_t arrangement = -1;
		flac_shape shape = flac_shape::FIXED;
		int32_t order = 2;
		int32_t wasted = 0;
		bool raw_part = false;
		bool counted = true;

	};

	void flac_put_channel ( bit_writer& into, const flac_plan& plan, const int64_t* samples, int32_t count, int32_t bits );

	void flac_put_leftovers ( bit_writer& into, const flac_plan& plan, const int64_t* values, int32_t count );

	void flac_put_frame ( bit_writer& into, const flac_plan& plan, const stock::list < int64_t >* samples, int32_t channels, int32_t from, int32_t count );

	void flac_build ( const flac_plan& plan, const stock::list < int64_t >* samples, int32_t channels, stock::list < uint8_t >& out );

	void flac_build_ogg ( const stock::list < uint8_t >& plain, stock::list < uint8_t >& out );

}