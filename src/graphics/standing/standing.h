#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"
#include "graphics/batches/batches.h"
#include "graphics/instances/instances.h"
#include "graphics/sampling/sampling.h"
#include "graphics/solids/solids.h"

#define STANDING_ROW_BYTES 112
#define STANDING_SEND_ROWS 16384
#define STANDING_STORES_MOST 4
#define STANDING_MESH_DRAW_DATA 128
#define STANDING_SHADOW_DRAW_DATA 128

namespace graphics {

	extern const char* const standing_mesh_source;

	extern const char* const standing_shadow_source;

	struct standing_row {

		float across [ 3 ] = { };
		float metal = 0.0f;
		float up [ 3 ] = { };
		float rough = 0.0f;
		float forward [ 3 ] = { };
		float bumps = 0.0f;
		float place [ 4 ] = { };
		float rest [ 4 ] = { };
		float color [ 4 ] = { };
		float own [ 4 ] = { };

	};

	static_assert ( sizeof ( standing_row ) == STANDING_ROW_BYTES, "a row is read as seven float4 by the shaders" );

	struct standing_store {

		uint64_t batch = 0;
		uint64_t frame = 0;
		gpu::buffer rows;
		gpu::bind_set set;
		int32_t room = 0;
		stock::list < uint64_t > sent;
		solid_picks seen;
		uint64_t seen_key = 0;

	};

	struct standing_state {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader shadow_vertex;
		gpu::bind_layout layout;
		sampled_pipeline mesh;
		gpu::pipeline_desc shadow_desc;
		gpu::pipeline shadow;
		int32_t binding = 0;
		instance_memory indices;
		standing_store stores [ STANDING_STORES_MOST ];
		solid_picks cast;
		stock::list < standing_row > sending;
		int64_t rows_sent = 0;
		int32_t picked = 0;
		int32_t draws = 0;
		stock::text problem;

	};

	struct standing_view {

		const solid_batch* batch = nullptr;
		const solid_set* solids = nullptr;
		gpu::buffer points;
		gpu::buffer indices;
		gpu::bind_set lamps;
		const stock::list < gpu::bind_set >* materials = nullptr;
		const stock::list < gpu::pipeline >* pipelines = nullptr;
		const stock::list < bool >* merged = nullptr;
		gpu::bind_set shared;
		gpu::pipeline shared_pipeline;
		const double* origin = nullptr;
		const float* eye = nullptr;
		float pixels_high = 0.0f;
		float reach = 0.0f;
		uint32_t sees = BATCH_LAYERS_ALL;
		const shroud* hides = nullptr;
		const solid_beyond* beyond = nullptr;
		const stock::list < bool >* only = nullptr;
		bool shadow = false;

	};

	bool standing_begin ( standing_state& state, gpu::device on, gpu::shader pixel, const gpu::bind_layout* layouts, gpu::format color, gpu::format depth );

	bool standing_shadows_begin ( standing_state& state, gpu::shader pixel, const gpu::bind_layout* layouts );

	void standing_streams ( gpu::pipeline_desc& desc );

	void standing_end ( standing_state& state );

	standing_store* standing_store_find ( standing_state& state, const solid_batch& of );

	bool standing_store_grow ( standing_state& state, standing_store& store, int32_t rows );

	void standing_row_write ( const solid_spot& spot, const solid_look& look, standing_row& out );

	bool standing_send ( standing_state& state, gpu::commands list, const solid_batch& of );

	const solid_picks& standing_pick ( standing_state& state, standing_store& store, const standing_view& view, const float* matrix );

	void standing_constants ( const standing_view& view, const float* constants, float* out );

	bool standing_draw_shared ( standing_state& state, gpu::commands list, const standing_view& view, const solid_picks& picks, gpu::bind_set rows, uint8_t* into, int32_t& first );

	bool standing_draw ( standing_state& state, gpu::commands list, const standing_view& view, const float* constants );

}