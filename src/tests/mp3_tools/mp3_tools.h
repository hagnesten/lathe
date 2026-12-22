#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sound/formats/mp3/frames/frames.h"
#include "tests/bit_tools/bit_tools.h"

namespace tests {

	struct mp3_note {

		int32_t line = -1;
		bool negative = false;
		int32_t gain = 190;
		int32_t block = 0;
		int32_t packing = 0;
		int32_t scale = 0;

	};

	struct mp3_plan {

		mp3_note notes [ 2 ];
		int32_t mode = MP3_MONO;
		int32_t joint = 0;
		int32_t frames = 12;
		bool halved = false;
		bool reserved = false;

	};

	void mp3_put_side ( bit_writer& into, const mp3_plan& plan, int32_t back );

	void mp3_put_note ( bit_writer& into, const mp3_plan& plan, const mp3_note& note );

	int32_t mp3_note_bits ( const mp3_plan& plan, const mp3_note& note );

	void mp3_build ( const mp3_plan& plan, stock::list < uint8_t >& out );

}