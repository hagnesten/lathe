#pragma once

#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "graphics/eclipsing/steps/steps.h"

#define CHIP_PUSH_BYTES 64
#define CHIP_PARTS 5

namespace graphics {

	extern const char* const chip_push_source;

	extern const char* const chip_draws_source;

	extern const char* const chip_view_source;

	extern const char* const chip_look_source;

	extern const char* const chip_fold_source;

	extern const char* const chip_rows_source;

	extern const char* const chip_tally_source;

	extern const char* const chip_settle_source;

	extern const char* const chip_pick_source;

	extern const char* const chip_lay_source;

	extern const char* const chip_write_source;

	enum class chip_step : int32_t {

		LOOK,
		FOLD,
		TALLY,
		SETTLE,
		PICK,
		LAY,
		WRITE,
		COUNT

	};

	struct chip_maker {

		const char* entry = "";
		const char* parts [ CHIP_PARTS ] = { };
		const char* const* names = nullptr;
		int32_t count = 0;

	};

	bool chipping_begin ( eclipse_step* steps, gpu::device on, stock::text& problem );

}