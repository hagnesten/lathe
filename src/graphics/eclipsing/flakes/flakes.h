#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "gpu/drawing/drawing.h"
#include "gpu/resources/resources.h"
#include "graphics/details/details.h"
#include "graphics/instances/instances.h"
#include "graphics/repeats/repeats.h"
#include "graphics/eclipsing/chipping/chipping.h"
#include "graphics/eclipsing/pyramids/pyramids.h"
#include "graphics/eclipsing/sifting/sifting.h"
#include "graphics/eclipsing/steps/steps.h"
#include "models/model/model.h"

#define FLAKES_CHUNK 64
#define FLAKES_CHUNK_FLOATS 16
#define FLAKES_HEADS 56
#define FLAKES_COUNTS_AT 16
#define FLAKES_DRAWS_MOST 16384
#define FLAKES_SHOWN_MOST 8388608
#define FLAKES_TRIANGLES_MOST 4194304
#define FLAKES_TRIANGLES_SHADOW 2097152
#define FLAKES_SEEN_LEAST 8
#define FLAKES_FINEST 0.125f
#define FLAKES_COARSEST 2897.0f

namespace graphics {

	struct mesh_drawer;
	struct mesh_item;
	struct mesh_model_slot;

	enum class flake_way : int32_t {

		NONE,
		BOTH,
		ONLY,
		REST

	};

	enum class flake_count : int32_t {

		WHOLE,
		VIEW,
		SMALL,
		BEHIND,
		DRAWN,
		TRIANGLES,
		SPARED,
		DEEP,
		MISSED

	};

	struct flake_range {

		int32_t first = 0;
		int32_t count = 0;

	};

	struct flake_file {

		int32_t span = -1;
		stock::list < flake_range > chunks;

	};

	struct flake_span {

		flake_range chunks;
		flake_range flakes;
		flake_range corners;
		bool live = false;

	};

	struct flake_pool {

		gpu::buffer chunks;
		gpu::buffer flakes;
		gpu::buffer corners;
		int64_t chunks_room = 0;
		int64_t flakes_room = 0;
		int64_t corners_room = 0;
		flake_span used;
		stock::list < flake_span > spans;
		int32_t live = 0;

	};

	struct flake_row {

		float rows [ 3 ] [ 4 ] = { };
		float wide [ 4 ] = { };
		uint32_t about [ 4 ] = { };
		uint32_t more [ 4 ] = { };

	};

	static_assert ( sizeof ( flake_row ) == 96, "the shaders read six float4 of a flaked draw" );

	struct flake_push {

		float deep [ 4 ] = { };
		float lens [ 4 ] = { };
		uint32_t part [ 4 ] = { };
		uint32_t room [ 4 ] = { };

	};

	static_assert ( sizeof ( flake_push ) == CHIP_PUSH_BYTES, "the steps are told this much" );

	struct flake_run {

		stock::list < repeat_draw > draws;
		stock::list < bool > walls;
		stock::list < flake_row > rows;
		int32_t chunks = 0;
		int32_t shown = 0;
		int32_t taken = 0;
		int64_t triangles = 0;
		int32_t room = 0;
		int32_t seen = 0;
		bool over = false;
		bool looked = false;
		eclipse_bound rows_from;
		eclipse_bound made_from;
		eclipse_bound knobs_from;
		gpu::buffer queue;
		gpu::buffer heads;
		gpu::buffer found;
		gpu::buffer args;
		gpu::buffer indices;
		int64_t queue_room = 0;
		int64_t heads_room = 0;
		int64_t found_room = 0;
		int64_t args_room = 0;
		int64_t indices_room = 0;
		flake_push push;

	};

	struct flake_told {

		gpu::buffer back;
		uint64_t asked = 0;
		bool waiting = false;
		uint32_t counts [ FLAKES_HEADS ] = { };

	};

	struct flake_view {

		gpu::buffer shown;
		int64_t shown_room = 0;
		bool fresh = true;
		bool drawn = false;
		flake_told told;

	};

	struct flake_state {

		eclipse_step steps [ static_cast < int32_t > ( chip_step::COUNT ) ];
		flake_pool pool;
		instance_memory memory;
		flake_run view;
		flake_run shadow;
		flake_run rest;
		flake_way way = flake_way::NONE;
		flake_run* into = nullptr;
		bool begun = false;
		bool failed = false;
		stock::text problem;

	};

	void flakes_end ( gpu::device on, flake_state& state );

	void flakes_view_drop ( gpu::device on, flake_view& of );

	void flakes_ball ( const float* balls, int32_t count, int32_t step, float* out );

	void flakes_chunks ( const models::model& from, stock::list < float >& out, flake_file& file );

	bool flakes_grow ( gpu::device on, gpu::commands list, flake_pool& pool, const flake_span& more );

	void flakes_put ( mesh_drawer& drawer, gpu::commands list, mesh_model_slot& one );

	void flakes_drop ( mesh_drawer& drawer, mesh_model_slot& one );

	bool flakes_ready ( mesh_drawer& drawer );

	void flakes_open ( mesh_drawer& drawer, flake_run& run, flake_way way );

	void flakes_close ( mesh_drawer& drawer );

	bool flakes_take ( mesh_drawer& drawer, const mesh_item& item, const mesh_model_slot& file, const repeat_draw& made, bool blows, bool& skipped );

	bool flakes_send ( mesh_drawer& drawer, const void* data, int64_t bytes, eclipse_bound& into );

	bool flakes_lay ( mesh_drawer& drawer, gpu::commands list, flake_run& run, const mesh_item* items, const detail_view& lens, const sift_look& look, const pyramid_picture* pyramid, int32_t most );

	bool flakes_step ( flake_state& state, gpu::commands list, flake_run& run, chip_step step, const pyramid_picture* pyramid, gpu::buffer shown );

	bool flakes_pick ( flake_state& state, gpu::commands list, flake_run& run, const pyramid_picture* pyramid, gpu::buffer shown, uint32_t flags, int32_t part );

	bool flakes_view_ready ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, const sift_look& look, const pyramid_picture* pyramid, flake_view& into );

	bool flakes_first ( mesh_drawer& drawer, gpu::commands list, flake_view& into );

	bool flakes_second ( mesh_drawer& drawer, gpu::commands list, const pyramid_picture* pyramid, bool hides, flake_view& into );

	bool flakes_deepen ( mesh_drawer& drawer, gpu::commands list, const float* constants, int32_t samples, int32_t part );

	bool flakes_draw ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, flake_run& run, bool casters_only );

	bool flakes_run ( const mesh_drawer& drawer, gpu::commands list, const flake_run& run, int32_t part, int32_t first, int32_t count );

	bool flakes_shadow ( mesh_drawer& drawer, gpu::commands list, const float* matrix, const float* eye, int32_t size, const mesh_item* items, int32_t count );

	bool flakes_ask ( gpu::device on, gpu::commands list, const flake_run& run, flake_told& told );

	void flakes_count ( mesh_drawer& drawer, const flake_told& told );

}