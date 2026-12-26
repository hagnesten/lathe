#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "tools/profiler/frames/frames.h"
#include "graphics/batches/batches.h"
#include "graphics/sampling/sampling.h"
#include "graphics/standing/standing.h"
#include "graphics/eclipsing/pyramids/pyramids.h"
#include "graphics/eclipsing/rules/rules.h"
#include "graphics/eclipsing/sifting/sifting.h"

#define ECLIPSE_LEAST 256

namespace graphics {

	struct mesh_drawer;

	struct mesh_light;

	struct eclipse_state {

		sift_state sifts;
		pyramid_state pyramids;
		sampled_pipeline plain;
		sampled_pipeline shared;
		stock::list < gpu::pipeline > pipelines;
		stock::list < bool > kept;
		stock::list < bool > merged;
		stock::list < bool > glass;
		stock::text problem;
		bool begun = false;
		bool glassy = false;
		int64_t triangles = 0;
		int64_t left [ static_cast < int32_t > ( tools::profile_left::COUNT ) ] = { };

	};

	struct eclipse_order {

		const float* matrix = nullptr;
		const float* eye = nullptr;
		const mesh_light* light = nullptr;
		const solid_batch* standing = nullptr;
		gpu::texture depth;
		float pixels_high = 0.0f;
		int32_t width = 0;
		int32_t height = 0;
		int32_t samples = 1;
		bool nearby = false;

	};

	bool eclipses_begin ( mesh_drawer& drawer );

	void eclipses_end ( mesh_drawer& drawer );

	void eclipses_count ( eclipse_state& state, const sift_view& from );

	bool eclipses_wanted ( const mesh_drawer& drawer, const eclipse_order& order );

	void eclipses_groups ( mesh_drawer& drawer, const solid_batch& standing, bool shared );

	bool eclipses_deepen ( mesh_drawer& drawer, gpu::commands list, const eclipse_order& order, const sift_view& from, standing_view& kept, const float* constants, sift_part part );

	bool eclipses_draw ( mesh_drawer& drawer, gpu::commands list, const eclipse_order& order, sift_view& into );

	bool eclipses_fits ( mesh_drawer& drawer, const standing_view& kept, float pixels_high, const float* constants, sift_part& part );

}