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

#define STANDING_POINT_CODE \
	"struct standing_point {\n" \
	"\tfloat3 position;\n" \
	"\tfloat3 normal;\n" \
	"\tfloat2 uv;\n" \
	"\tfloat4 tangent;\n" \
	"}\n" \
	"\n" \
	"[draw] buffer < float4 > standing_rows;\n" \
	"\n"

#define STANDING_CAMERA_CODE \
	"[draw] uniform mesh_camera {\n" \
	"\tfloat4x4 view_projection;\n" \
	"\tfloat4 sun;\n" \
	"\tfloat4 sun_color;\n" \
	"\tfloat4 ambient;\n" \
	"\tfloat4 eye;\n" \
	"}\n" \
	"\n" \
	"struct mesh_to_pixel {\n" \
	"\tfloat4 position : position;\n" \
	"\tfloat3 normal;\n" \
	"\tfloat3 world;\n" \
	"\tfloat4 color;\n" \
	"\tfloat2 uv;\n" \
	"\tfloat4 finish;\n" \
	"\tfloat4 tangent;\n" \
	"\tfloat4 glow;\n" \
	"\tfloat4 own;\n" \
	"\tfloat4 fill;\n" \
	"\tfloat4 top;\n" \
	"\tfloat2 lit;\n" \
	"\tfloat4 tint;\n" \
	"\tfloat4 baked;\n" \
	"}\n" \
	"\n"

#define STANDING_PLACED_CODE \
	"mesh_to_pixel standing_placed ( standing_point point, uint row, float4 share ) {\n" \
	"\tmesh_to_pixel out;\n" \
	"\tuint at = row * 7u;\n" \
	"\tfloat4 across = standing_rows [ at ];\n" \
	"\tfloat4 up = standing_rows [ at + 1u ];\n" \
	"\tfloat4 forward = standing_rows [ at + 2u ];\n" \
	"\tfloat bumps = look_chosen ( forward.w );\n" \
	"\tfloat3 origin = float3 ( mesh_camera.sun.w, mesh_camera.sun_color.w, mesh_camera.ambient.w );\n" \
	"\tfloat3 place = ( standing_rows [ at + 3u ].xyz - origin ) + standing_rows [ at + 4u ].xyz;\n" \
	"\tfloat3 world = across.xyz * point.position.x + up.xyz * point.position.y + forward.xyz * point.position.z + place;\n" \
	"\tfloat3 side = cross ( up.xyz, forward.xyz );\n" \
	"\tfloat3 turned = side * point.normal.x + cross ( forward.xyz, across.xyz ) * point.normal.y + cross ( across.xyz, up.xyz ) * point.normal.z;\n" \
	"\tout.normal = dot ( side, across.xyz ) < 0 ? -turned : turned;\n" \
	"\tout.world = wind_moved ( world, point.position, out.normal, up.xyz, float2 ( -0.5, standing_rows [ at + 4u ].w ), standing_rows [ at + 3u ].xz + standing_rows [ at + 4u ].xz );\n" \
	"\tout.position = mesh_camera.view_projection * float4 ( out.world, 1 );\n" \
	"\tout.color = standing_rows [ at + 5u ];\n" \
	"\tout.uv = point.uv;\n" \
	"\tout.finish = float4 ( across.w, up.w, bumps, 0 );\n" \
	"\tout.tangent = float4 ( across.xyz * point.tangent.x + up.xyz * point.tangent.y + forward.xyz * point.tangent.z, dot ( side, across.xyz ) < 0 ? -point.tangent.w : point.tangent.w );\n" \
	"\tout.glow = float4 ( 0, 0, 0, 0 );\n" \
	"\tout.own = standing_rows [ at + 6u ];\n" \
	"\tout.fill = float4 ( 0, 0, 0, 0 );\n" \
	"\tout.top = float4 ( 0, 0, 0, 0 );\n" \
	"\tout.lit = float2 ( standing_rows [ at + 3u ].w, 0.0 );\n" \
	"\tout.tint = share;\n" \
	"\tout.baked = float4 ( 0.0 );\n" \
	"\treturn out;\n" \
	"}\n" \
	"\n"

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
		const ground_part* part = nullptr;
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