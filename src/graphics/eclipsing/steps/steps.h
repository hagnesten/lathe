#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/containers/list/list.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "gpu/device/device.h"

#define ECLIPSE_SLOTS 10
#define STEPS_KEPT 96

namespace graphics {

	struct step_set {

		uint64_t key = 0;
		uint64_t used = 0;
		gpu::bind_set set;

	};

	struct eclipse_step {

		gpu::device on;
		gpu::shader code;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline pipeline;
		int32_t slots [ ECLIPSE_SLOTS ] = { };
		int32_t count = 0;
		int32_t knob_bytes = 0;
		stock::list < step_set > sets;
		uint64_t turns = 0;

	};

	struct eclipse_bound {

		gpu::buffer data;
		int64_t offset = 0;
		int64_t size = 0;
		gpu::texture picture;

	};

	bool steps_begin ( eclipse_step& step, gpu::device on, const char* source, const char* entry, const char* const* names, int32_t count, int32_t knob_bytes, stock::text& problem );

	void steps_end ( eclipse_step& step );

	bool steps_run ( eclipse_step& step, gpu::commands list, const eclipse_bound* bound, const void* knobs, int32_t across, int32_t down = 1 );

	bool steps_run_from ( eclipse_step& step, gpu::commands list, const eclipse_bound* bound, const void* knobs, gpu::buffer groups, int64_t at );

	gpu::bind_set steps_set ( eclipse_step& step, const gpu::bind_item* items );

	bool steps_bind ( eclipse_step& step, gpu::commands list, const eclipse_bound* bound, const void* knobs );

	int32_t steps_groups ( int64_t things, int32_t each );

	bool steps_room ( gpu::device on, gpu::buffer& which, int64_t& room, int64_t bytes, uint32_t uses, const char* name );

}