#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/handles/handles.h"
#include "gpu/formats/formats.h"
#include "gpu/resources/resources.h"

#define GPU_STAGE_VERTEX 0x1u
#define GPU_STAGE_PIXEL 0x2u
#define GPU_STAGE_COMPUTE 0x4u
#define GPU_BIND_ENTRIES_MOST 40
#define GPU_TABLE_MOST 65536
#define GPU_VERTEX_STREAMS_MOST 8
#define GPU_VERTEX_ATTRIBUTES_MOST 16
#define GPU_WRITE_ALL 0xFu

namespace gpu {

	struct shader {

		uint32_t value = 0;

	};

	struct bind_layout {

		uint32_t value = 0;

	};

	struct bind_set {

		uint32_t value = 0;

	};

	struct pipeline {

		uint32_t value = 0;

	};

	enum class shader_stage : int32_t {

		VERTEX,
		PIXEL,
		COMPUTE

	};

	enum class bind_kind : int32_t {

		UNIFORM_BUFFER,
		STORAGE_BUFFER,
		SAMPLED_TEXTURE,
		STORAGE_TEXTURE,
		SAMPLER,
		RAY_SCENE

	};

	enum class vertex_format : int32_t {

		FLOAT1,
		FLOAT2,
		FLOAT3,
		FLOAT4,
		HALF2,
		HALF4,
		UNORM8X4,
		SNORM8X4,
		UINT8X4,
		UINT1,
		UINT2,
		UINT4,
		SINT1,
		UNORM16X2,
		SNORM16X2

	};

	enum class topology : int32_t {

		TRIANGLES,
		TRIANGLE_STRIP,
		LINES,
		LINE_STRIP,
		POINTS

	};

	enum class cull : int32_t {

		NONE,
		FRONT,
		BACK

	};

	enum class blend_factor : int32_t {

		ZERO,
		ONE,
		SOURCE_COLOR,
		ONE_MINUS_SOURCE_COLOR,
		TARGET_COLOR,
		ONE_MINUS_TARGET_COLOR,
		SOURCE_ALPHA,
		ONE_MINUS_SOURCE_ALPHA,
		TARGET_ALPHA,
		ONE_MINUS_TARGET_ALPHA,
		CONSTANT,
		ONE_MINUS_CONSTANT

	};

	enum class blend_op : int32_t {

		ADD,
		SUBTRACT,
		REVERSE_SUBTRACT,
		MIN,
		MAX

	};

	struct shader_desc {

		shader_stage stage = shader_stage::VERTEX;
		const uint32_t* words = nullptr;
		int64_t word_count = 0;
		const char* entry = "main";
		const char* name = "";

	};

	struct bind_entry {

		int32_t slot = 0;
		bind_kind kind = bind_kind::UNIFORM_BUFFER;
		uint32_t stages = GPU_STAGE_VERTEX | GPU_STAGE_PIXEL;
		int32_t count = 1;

	};

	struct bind_layout_desc {

		bind_entry entries [ GPU_BIND_ENTRIES_MOST ];
		int32_t count = 0;

	};

	struct bind_item {

		int32_t slot = 0;
		buffer data;
		int64_t offset = 0;
		int64_t size = 0;
		view picture;
		sampler filter;
		ray_scene rays;

	};

	struct vertex_stream {

		int32_t stride = 0;
		bool per_instance = false;

	};

	struct vertex_attribute {

		int32_t location = 0;
		int32_t stream = 0;
		vertex_format kind = vertex_format::FLOAT4;
		int32_t offset = 0;

	};

	struct blend_desc {

		bool on = false;
		blend_factor color_from = blend_factor::ONE;
		blend_factor color_to = blend_factor::ZERO;
		blend_op color_op = blend_op::ADD;
		blend_factor alpha_from = blend_factor::ONE;
		blend_factor alpha_to = blend_factor::ZERO;
		blend_op alpha_op = blend_op::ADD;
		uint32_t writes = GPU_WRITE_ALL;

	};

	struct pipeline_desc {

		shader vertex;
		shader pixel;
		shader compute;
		bind_layout layouts [ 4 ];
		int32_t layout_count = 0;
		int32_t draw_data_size = 0;
		vertex_stream streams [ GPU_VERTEX_STREAMS_MOST ];
		int32_t stream_count = 0;
		vertex_attribute attributes [ GPU_VERTEX_ATTRIBUTES_MOST ];
		int32_t attribute_count = 0;
		gpu::topology shape = gpu::topology::TRIANGLES;
		gpu::cull culling = gpu::cull::NONE;
		bool wireframe = false;
		format colors [ 8 ] = { };
		blend_desc blends [ 8 ];
		int32_t color_count = 0;
		format depth = format::UNDEFINED;
		bool depth_test = false;
		bool depth_write = false;
		compare depth_compare = compare::GREATER_EQUAL;
		int32_t samples = 1;
		const char* name = "";

	};

	struct shader_record {

		shader_desc desc;
		stock::text name;
		stock::text entry;
		void* native = nullptr;

	};

	struct bind_layout_record {

		bind_layout_desc desc;
		void* native = nullptr;

	};

	struct bind_set_record {

		bind_layout layout;
		stock::list < bind_item > items;
		stock::list < buffer > mapped;
		void* native = nullptr;

	};

	struct pipeline_work;

	typedef void ( *wait_step ) ( );

	struct pipeline_record {

		pipeline_desc desc;
		stock::text name;
		bool compute = false;
		void* native = nullptr;
		pipeline_work* later = nullptr;

	};

	struct backend_calls;

	struct pipeline_work {

		pipeline_record kept;
		const backend_calls* calls = nullptr;
		void* native = nullptr;
		void* shaders [ 3 ] = { };
		void* layouts [ 4 ] = { };
		bool built = false;

	};

	shader shader_make ( device on, const shader_desc& desc );

	void shader_destroy ( device on, shader which );

	bind_layout bind_layout_make ( device on, const bind_layout_desc& desc );

	void bind_layout_destroy ( device on, bind_layout which );

	bool bind_entry_table ( const bind_entry& entry );

	bind_set bind_set_make ( device on, bind_layout layout, const bind_item* items, int32_t count );

	bool bind_table_put ( device on, bind_set which, int32_t slot, int32_t at, view picture );

	void bind_set_destroy ( device on, bind_set which );

	pipeline pipeline_make ( device on, const pipeline_desc& desc );

	bool pipeline_prepare ( device on, const pipeline_desc& desc, pipeline_work& out );

	void pipeline_build ( pipeline_work& work );

	pipeline pipeline_finish ( device on, pipeline_work& work );

	bool pipelines_apart ( device on, bool apart, wait_step resting = nullptr );

	int32_t pipelines_waiting ( device on );

	bool pipelines_copy ( device on, stock::list < uint8_t >& out );

	int32_t pipelines_made ( device on );

	int32_t pipelines_found ( device on );

	void pipeline_destroy ( device on, pipeline which );

	blend_desc blend_alpha ( );

	blend_desc blend_premultiplied ( );

	blend_desc blend_add ( );

	blend_desc blend_shine ( );

	blend_desc blend_multiply ( );

}