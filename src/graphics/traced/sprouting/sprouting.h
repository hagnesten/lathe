#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "graphics/eclipsing/steps/steps.h"

#define SPROUTING_BLOCK 64
#define SPROUTING_CHUNK 512
#define SPROUTING_DIGITS 16
#define SPROUTING_NODE_CELLS 7
#define SPROUTING_TRIANGLE_CELLS 3
#define SPROUTING_LEAF 4

namespace graphics {

	enum class sprout_step : int32_t {

		TRIANGLES,
		THINGS,
		KEYS,
		RANK,
		COUNT_DIGITS,
		SUM,
		TOP,
		SPREAD,
		SCATTER,
		AGAIN,
		LAY,
		LEAVES,
		JOIN,
		COUNT

	};

	struct sprout_push {

		uint32_t count = 0;
		uint32_t points = 0;
		uint32_t corners = 0;
		uint32_t shift = 0;
		uint32_t triangles = 0;
		uint32_t nodes = 0;
		uint32_t below = 0;
		uint32_t below_count = 0;

	};

	struct sprout_maker {

		const char* source = "";
		const char* entry = "";
		const char* names [ 4 ] = { };
		int32_t count = 0;

	};

	extern const char* const sprout_push_source;

	extern const sprout_maker sprout_makers [ static_cast < int32_t > ( sprout_step::COUNT ) ];

	bool sprouting_begin ( eclipse_step* steps, gpu::device on, stock::text& problem );

}