#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "tools/profiler/frames/frames.h"
#include "graphics/batches/batches.h"
#include "graphics/sampling/sampling.h"
#include "graphics/standing/standing.h"
#include "graphics/eclipsing/bodies/bodies.h"
#include "graphics/eclipsing/flakes/flakes.h"
#include "graphics/eclipsing/ledgers/ledgers.h"
#include "graphics/eclipsing/outfits/outfits.h"
#include "graphics/eclipsing/pyramids/pyramids.h"
#include "graphics/eclipsing/rules/rules.h"
#include "graphics/eclipsing/sifting/sifting.h"

#define ECLIPSE_LEAST 256
#define ECLIPSE_ITEM 4
#define ECLIPSE_LAMPS 4
#define ECLIPSE_LEAST_LIT 8

namespace graphics {

	struct mesh_drawer;

	struct mesh_item;

	struct mesh_light;

	struct eclipse_state {

		sift_state sifts;
		pyramid_state pyramids;
		body_state bodies;
		flake_state flakes;
		outfit_state outfits;
		ledger_state ledgers;
		sampled_pipeline plain;
		sampled_pipeline shared;
		stock::list < gpu::pipeline > pipelines;
		stock::list < bool > kept;
		stock::list < bool > merged;
		stock::list < bool > glass;
		stock::text problem;
		bool begun = false;
		bool glassy = false;
		bool fits = false;
		bool moving = false;
		int64_t triangles = 0;
		int64_t left [ static_cast < int32_t > ( tools::profile_left::COUNT ) ] = { };

	};

	struct eclipse_view {

		sift_view still;
		sift_view moving;
		flake_view flaked;
		pyramid_picture pyramid;
		ledger_view ledger;
		body_sent sent;
		uint64_t key = 0;
		int32_t samples = 0;
		bool ready = false;
		bool laid = false;

	};

	struct eclipse_order {

		const float* matrix = nullptr;
		const float* eye = nullptr;
		const mesh_light* light = nullptr;
		const solid_batch* standing = nullptr;
		const mesh_item* items = nullptr;
		int32_t count = 0;
		gpu::texture depth;
		float pixels_high = 0.0f;
		int32_t width = 0;
		int32_t height = 0;
		int32_t samples = 1;
		bool nearby = false;
		bool carding = false;

	};

	bool eclipses_begin ( mesh_drawer& drawer );

	void eclipses_end ( mesh_drawer& drawer );

	void eclipses_drop ( gpu::device on, eclipse_view& of );

	void eclipses_count ( eclipse_state& state, const sift_view& from );

	bool eclipses_wanted ( const mesh_drawer& drawer, const eclipse_order& order );

	void eclipses_groups ( mesh_drawer& drawer, const solid_batch& standing, bool shared );

	uint64_t eclipses_key ( const float* matrix, const float* eye, float pixels_high, const mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count, bool carding );

	bool eclipses_stand ( mesh_drawer& drawer, gpu::commands list, const eclipse_order& order, eclipse_view& into, standing_view& kept );

	bool eclipses_deepen ( mesh_drawer& drawer, gpu::commands list, const eclipse_order& order, const eclipse_view& from, const standing_view& kept, const float* constants, sift_part part );

	bool eclipses_sift ( mesh_drawer& drawer, gpu::commands list, const eclipse_order& order, eclipse_view& into, const standing_view& kept, const float* constants );

	bool eclipses_draw ( mesh_drawer& drawer, gpu::commands list, const eclipse_order& order, eclipse_view& into );

	void eclipses_fits ( mesh_drawer& drawer, const float* matrix, const float* eye, float pixels_high, const mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count );

	bool eclipses_still ( mesh_drawer& drawer, const standing_view& kept );

}