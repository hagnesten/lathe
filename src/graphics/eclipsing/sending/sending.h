#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gpu/device/device.h"
#include "gpu/resources/resources.h"
#include "graphics/eclipsing/steps/steps.h"

#define SENDING_BLOCK 704
#define SENDING_GAP 2

namespace graphics {

	struct sent_rows {

		gpu::buffer held;
		int64_t room = 0;
		stock::list < uint8_t > known;

	};

	void sending_drop ( gpu::device on, sent_rows& of );

	bool sending_rows ( gpu::device on, gpu::commands list, sent_rows& of, const void* data, int64_t bytes, const char* name, eclipse_bound& into, int64_t& sent );

}