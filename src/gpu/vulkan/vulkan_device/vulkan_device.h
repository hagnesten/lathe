#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gpu/vulkan_api/vulkan_api.h"
#include "gpu/vulkan/opening/opening.h"
#include "gpu/resources/resources.h"
#include "gpu/backend/backend.h"

#define VULKAN_BLOCK_SIZE 67108864ull
#define VULKAN_BLOCK_LEAST 8388608ull
#define VULKAN_POOL_SETS 256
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
		bool sampled = false;
		bool stored = false;

	};

	struct vulkan_view_object {

		vulkan_image_view handle = nullptr;

	};

	struct vulkan_shader_object {

		vulkan_shader_module module = nullptr;
		uint32_t stage = 0;
		char entry [ 64 ] = { };

	};

	struct vulkan_layout_object {

		vulkan_set_layout layout = nullptr;
		bind_layout_desc desc;

	};

	struct vulkan_set_picture {

		vulkan_texture_object* texture = nullptr;
		bool written = false;

	};

	struct vulkan_set_object {

		vulkan_descriptor_set set = nullptr;
		vulkan_descriptor_pool pool = nullptr;
		stock::list < vulkan_set_picture > pictures;
		bool own_pool = false;

	};

	struct vulkan_pipeline_object {

		vulkan_pipeline pipeline = nullptr;
		vulkan_pipeline_layout layout = nullptr;
		uint32_t point = 0;
		uint32_t push_stages = 0;

	};

	struct vulkan_surface_object {

		vulkan_surface surface = nullptr;
		vulkan_swapchain chain = nullptr;
		surface_desc desc;
		vulkan_texture_object* images [ GPU_SURFACE_IMAGES_MOST ] = { };
		vulkan_semaphore acquired [ GPU_SURFACE_IMAGES_MOST ] = { };
		vulkan_semaphore presented [ GPU_SURFACE_IMAGES_MOST ] = { };
		int32_t count = 0;
		int32_t turn = 0;
		uint32_t format = 0;
		uint32_t color_space = 0;
		uint32_t width = 0;
		uint32_t height = 0;
		uint32_t mode = 0;
		bool copied = false;
		vulkan_buffer_object* readback = nullptr;
		uint8_t* readback_bytes = nullptr;
		hdr_metadata metadata;
		bool metadata_kept = false;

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
		int64_t elsewhere = 0;
		int32_t refused = 0;
		stock::list < vulkan_descriptor_pool > pools;
		stock::list < vulkan_texture_object* > unsettled;
		uint64_t gate = 0;
		int32_t current_slot = 0;
		pass_native pass;
		vulkan_query_pool timestamps = nullptr;

	};

}