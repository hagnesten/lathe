#pragma once

#include "stock/essentials/integers/integers.h"
#include "gpu/resources/resources.h"

#define INSTANCES_FIRST_BYTES 65536

namespace graphics {

	struct instance_memory {

		gpu::buffer buffer;
		int64_t capacity = 0;
		int64_t used = 0;
		uint64_t frame = ~0ull;
		const char* name = "instances";

	};

	uint8_t* instances_take ( gpu::device on, instance_memory& memory, int64_t bytes, int64_t& offset );

	void instances_drop ( gpu::device on, instance_memory& memory );

}