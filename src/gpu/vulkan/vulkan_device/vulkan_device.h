#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gpu/vulkan_api/vulkan_api.h"
#include "gpu/vulkan/opening/opening.h"
#include "gpu/resources/resources.h"

#define VULKAN_BLOCK_SIZE 67108864ull
#define VULKAN_DEDICATED_FROM 33554432ull
#define VULKAN_NO_TYPE 0xFFFFFFFFu
#define VULKAN_SLOTS 2

namespace gpu {

	struct vulkan_free_range {

		uint64_t offset = 0;
		uint64_t size = 0;

	};

	struct vulkan_block {

		vulkan_memory memory = nullptr;
		uint64_t size = 0;
		uint64_t used = 0;
		uint32_t type = 0;
		memory_kind kind = memory_kind::GPU;
		bool images = false;
		bool dedicated = false;
		uint8_t* mapped = nullptr;
		stock::list < vulkan_free_range > free;

	};

	struct vulkan_allocation {

		vulkan_block* block = nullptr;
		uint64_t offset = 0;
		uint64_t size = 0;

	};

	struct vulkan_buffer_object {

		vulkan_buffer handle = nullptr;
		vulkan_allocation memory;
		uint64_t size = 0;
		bool coherent = true;

	};

	struct vulkan_texture_object {

		vulkan_image image = nullptr;
		vulkan_allocation memory;
		uint32_t format = 0;
		uint32_t aspects = 0;
		uint32_t layout = VULKAN_LAYOUT_UNDEFINED;
		uint64_t stages = VULKAN_STAGE_NONE;
		uint64_t access = VULKAN_ACCESS_NONE;
		int32_t mips = 1;
		int32_t layers = 1;
		bool owned = true;

	};

	struct vulkan_view_object {

		vulkan_image_view handle = nullptr;

	};

	struct vulkan_sampler_object {

		vulkan_sampler handle = nullptr;

	};

	struct vulkan_slot {

		vulkan_command_pool pool = nullptr;
		stock::list < vulkan_command_buffer > lists;
		int32_t used = 0;

	};

	struct vulkan_device_state {

		vulkan_state* opened = nullptr;
		stock::list < vulkan_block* > blocks;
		vulkan_semaphore timeline = nullptr;
		uint64_t submitted = 0;
		vulkan_slot slots [ VULKAN_SLOTS ];
		int64_t used [ static_cast < int32_t > ( memory_kind::COUNT ) ] = { 0, 0, 0 };

	};

}