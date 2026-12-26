#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/drawing/drawing.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"

#define BLOWING_GROUP 64
#define BLOWING_BYTES 112

namespace graphics {

	struct wind_state;

	struct mesh_instance;

	extern const char* const blowing_source;

	struct blowing_knobs {

		float bend [ 4 ] = { };
		float phase [ 4 ] = { };
		float back [ 12 ] = { };
		float place [ 4 ] = { };
		uint32_t from [ 4 ] = { };

	};

	static_assert ( sizeof ( blowing_knobs ) == BLOWING_BYTES, "the shader reads seven float4 for a thing in the wind" );

	struct blowing_state {

		gpu::device on;
		gpu::shader code;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline pipeline;
		int32_t binding = -1;

	};

	bool blowing_begin ( blowing_state& state, gpu::device on, stock::text& problem );

	void blowing_end ( blowing_state& state );

	bool blowing_fill ( const wind_state& wind, float sway, float flutter, const mesh_instance& made, double height, blowing_knobs& out );

	bool blowing_run ( blowing_state& state, gpu::commands list, gpu::buffer points, int64_t first_pair, int64_t count, blowing_knobs knobs );

}