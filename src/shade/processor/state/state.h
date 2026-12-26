#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "shade/processor/module/module.h"

#define PROCESSOR_LOCATIONS 32
#define PROCESSOR_LANES 4
#define PROCESSOR_STEPS_MOST 50000000

namespace shade {

	struct processor_buffer {

		int32_t set = 0;
		int32_t binding = 0;
		uint8_t* bytes = nullptr;
		int64_t size = 0;

	};

	struct processor_picture {

		int32_t set = 0;
		int32_t binding = 0;
		int32_t width = 1;
		int32_t height = 1;
		int32_t depth = 1;
		int32_t layers = 1;
		int32_t mips = 1;
		void* context = nullptr;
		void ( *read ) ( void* context, int32_t x, int32_t y, int32_t z, int32_t layer, int32_t mip, uint32_t* texel ) = nullptr;
		void ( *write ) ( void* context, int32_t x, int32_t y, int32_t z, int32_t layer, const uint32_t* texel ) = nullptr;

	};

	struct processor_filter {

		int32_t set = 0;
		int32_t binding = 0;
		bool linear_larger = true;
		bool linear_smaller = true;
		bool linear_mips = true;
		int32_t address [ 3 ] = { 0, 0, 0 };
		bool comparing = false;
		int32_t compare = 0;
		float lod_bias = 0.0f;
		float lod_least = 0.0f;
		float lod_most = 1000.0f;
		float slant_most = 1.0f;
		float border [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

	};

	struct processor_ray {

		float from [ 3 ] = { };
		float near = 0.0f;
		float way [ 3 ] = { };
		float far = 0.0f;
		bool any = false;

	};

	struct processor_ray_hit {

		int32_t item = -1;
		int32_t triangle = -1;
		float away = 0.0f;
		float u = 0.0f;
		float v = 0.0f;

	};

	struct processor_scene {

		int32_t set = 0;
		int32_t binding = 0;
		const void* context = nullptr;
		void ( *trace ) ( const void* context, const processor_ray& ray, processor_ray_hit& hit ) = nullptr;

	};

	struct processor_bindings {

		stock::list < processor_buffer > buffers;
		stock::list < processor_picture > pictures;
		stock::list < processor_filter > filters;
		stock::list < processor_scene > scenes;
		const uint8_t* draw_data = nullptr;
		int32_t draw_data_size = 0;
		bool plain = false;

	};

	struct processor_stage_values {

		uint32_t locations [ PROCESSOR_LOCATIONS ] [ 4 ] = { };
		float position [ 4 ] = { };
		float depth = 0.0f;
		bool depth_written = false;
		uint32_t coverage = 0xffffffffu;
		uint32_t vertex_index = 0;
		uint32_t instance_index = 0;
		bool front_facing = true;
		uint32_t thread [ 3 ] = { };
		uint32_t group [ 3 ] = { };
		uint32_t local [ 3 ] = { };
		uint32_t groups [ 3 ] = { 1, 1, 1 };
		bool killed = false;
		bool helper = false;

	};

	struct processor_frame {

		int32_t back = 0;
		uint32_t result = 0;
		uint32_t block = 0;
		uint32_t previous = 0;

	};

	struct processor_lane {

		stock::list < uint32_t > values;
		stock::list < uint32_t > memory;
		stock::list < processor_frame > frames;
		int32_t pc = 0;
		uint32_t block = 0;
		uint32_t previous = 0;
		bool done = false;
		bool ready = false;
		processor_stage_values* io = nullptr;

	};

	struct processor_run {

		const processor_module* module = nullptr;
		processor_bindings* bound = nullptr;
		processor_lane lanes [ PROCESSOR_LANES ];
		int32_t lane_count = 0;
		stock::list < int32_t > resource_of;
		stock::list < uint8_t > entered;
		int64_t steps = 0;
		int64_t steps_most = PROCESSOR_STEPS_MOST;
		bool failed = false;
		stock::text why;

	};

}