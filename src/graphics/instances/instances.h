#pragma once

#include "stock/essentials/integers/integers.h"
#include "gpu/resources/resources.h"

#define INSTANCES_FIRST_BYTES 65536
#define INSTANCES_SETTLE_FRAMES 120
#define INSTANCES_RETIRED 8

namespace graphics {

	struct instance_memory {

		gpu::buffer buffer;
		int64_t capacity = 0;
		gpu::buffer resting;
		int64_t resting_capacity = 0;
		int64_t used = 0;
		int64_t taken = 0;
		int64_t most = 0;
		int64_t needed = 0;
		int32_t frames = 0;
		uint64_t frame = ~0ull;
		const char* name = "instances";
		uint32_t uses = GPU_BUFFER_VERTEX;
		int64_t alignment = 1;
		gpu::buffer retired [ INSTANCES_RETIRED ];
		int32_t retired_count = 0;

	};

	uint8_t* instances_take ( gpu::device on, instance_memory& memory, int64_t bytes, int64_t& offset );

	int64_t instances_room ( int64_t bytes );

	void instances_turn ( gpu::device on, instance_memory& memory, uint64_t frame );

	void instances_release ( gpu::device on, instance_memory& memory );

	void instances_drop ( gpu::device on, instance_memory& memory );

}