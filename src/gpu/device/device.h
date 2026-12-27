#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/handles/handles.h"
#include "gpu/resources/resources.h"
#include "gpu/backend/backend.h"
#include "gpu/timing/timing.h"

#define GPU_ADAPTER_ANY ( -1 )
#define GPU_DRAW_DATA_MOST 128
#define GPU_BIND_SETS_MOST 4
#define GPU_COLOR_TARGETS_MOST 8
#define GPU_FRAMES_IN_FLIGHT 2
#define GPU_UPLOAD_LEAST 1048576
#define GPU_UPLOAD_CHUNK 16777216
#define GPU_KEPT_MOST 268435456

namespace gpu {

	enum class backend_kind : int32_t {

		VULKAN,
		REFERENCE,
		COUNT

	};

	enum class adapter_kind : int32_t {

		OTHER,
		INTEGRATED,
		DISCRETE,
		VIRTUAL,
		PROCESSOR,
		COUNT

	};

	struct device_options {

		backend_kind backend = backend_kind::VULKAN;
		int32_t adapter = GPU_ADAPTER_ANY;
		const char* adapter_named = nullptr;
		bool overlays_off = false;
		const char* application = "Lathe";
		const stock::list < uint8_t >* kept = nullptr;

	};

	struct adapter {

		int32_t index = -1;
		stock::text name;
		adapter_kind kind = adapter_kind::OTHER;
		uint32_t vendor = 0;
		uint32_t id = 0;
		int32_t api_major = 0;
		int32_t api_minor = 0;
		int32_t api_patch = 0;
		uint32_t driver_version = 0;
		int64_t memory_bytes = 0;
		int64_t shared_bytes = 0;
		bool usable = false;
		stock::text unusable;

	};

	struct limits {

		int32_t texture_2d_most = 0;
		int32_t texture_3d_most = 0;
		int32_t texture_cube_most = 0;
		int32_t texture_layers_most = 0;
		int64_t uniform_range_most = 0;
		int64_t storage_range_most = 0;
		int32_t draw_data_most = 0;
		int32_t bind_sets_most = 0;
		int32_t color_targets_most = 0;
		int32_t vertex_attributes_most = 0;
		int32_t vertex_buffers_most = 0;
		int32_t vertex_stride_most = 0;
		int32_t compute_groups_most [ 3 ] = { 0, 0, 0 };
		int32_t compute_group_size_most [ 3 ] = { 0, 0, 0 };
		int32_t compute_group_threads_most = 0;
		int32_t compute_shared_bytes_most = 0;
		int32_t viewport_most [ 2 ] = { 0, 0 };
		float anisotropy_most = 0;
		uint32_t color_sample_counts = 0;
		uint32_t depth_sample_counts = 0;
		int64_t uniform_offset_alignment = 0;
		int64_t storage_offset_alignment = 0;
		int64_t copy_offset_alignment = 0;
		int64_t copy_row_alignment = 0;
		double timestamp_nanoseconds = 0;

	};

	struct features {

		bool compression_bc = false;
		bool compression_astc = false;
		bool compression_etc2 = false;
		bool anisotropy = false;
		bool cube_arrays = false;
		bool independent_blend = false;
		bool dual_source_blend = false;
		bool multi_draw_indirect = false;
		bool indirect_first_instance = false;
		bool indirect_count = false;
		bool wireframe = false;
		bool depth_clamp = false;
		bool sample_shading = false;
		bool shader_int64 = false;
		bool shader_int16 = false;
		bool shader_int8 = false;
		bool shader_float64 = false;
		bool shader_float16 = false;
		bool storage_without_format = false;
		bool bindless = false;
		bool buffer_addresses = false;
		bool timestamps = false;
		bool mesh_shaders = false;
		bool ray_tracing = false;
		bool surfaces = false;
		bool hdr = false;
		bool names = false;

	};

	enum class grave_kind : int32_t {

		BUFFER,
		TEXTURE,
		VIEW,
		SAMPLER,
		SHADER,
		LAYOUT,
		SET,
		PIPELINE,
		SURFACE,
		RAYS

	};

	struct grave {

		grave_kind kind = grave_kind::BUFFER;
		void* object = nullptr;
		uint64_t frame = 0;

	};

	struct upload_chunk {

		buffer handle;
		uint8_t* mapped = nullptr;
		int64_t size = 0;
		int64_t used = 0;

	};

	struct commands_kept {

		bind_set sets [ GPU_BIND_SETS_MOST ];
		buffer streams [ GPU_VERTEX_STREAMS_MOST ];
		int64_t stream_offsets [ GPU_VERTEX_STREAMS_MOST ] = { };
		buffer indices;
		int64_t indices_offset = 0;
		bool wide = false;
		bool piped = false;

	};

	struct commands_record {

		void* native = nullptr;
		uint64_t frame = 0;
		bool open = false;
		bool in_pass = false;
		pipeline bound;
		commands_kept kept;
		int32_t timing_open [ GPU_TIMING_DEPTH ] = { };
		int32_t timing_depth = 0;
		bool pass_timed = false;

	};

	struct build_crew;

	struct device_record {

		backend_kind backend = backend_kind::VULKAN;
		const backend_calls* calls = nullptr;
		void* native = nullptr;
		adapter chosen;
		gpu::limits limit;
		gpu::features feature;
		slots < buffer_record > buffers;
		slots < texture_record > textures;
		slots < view_record > views;
		slots < sampler_record > samplers;
		slots < commands_record > lists;
		slots < shader_record > shaders;
		slots < bind_layout_record > layouts;
		slots < bind_set_record > sets;
		slots < pipeline_record > pipelines;
		slots < ray_mesh_record > ray_meshes;
		slots < ray_scene_record > ray_scenes;
		int32_t pipelines_made = 0;
		build_crew* building = nullptr;
		slots < surface_record > surfaces;
		stock::list < grave > graves;
		stock::list < upload_chunk > uploads [ GPU_FRAMES_IN_FLIGHT ];
		uint64_t ended_values [ GPU_FRAMES_IN_FLIGHT ] = { 0, 0 };
		uint64_t ended_frames [ GPU_FRAMES_IN_FLIGHT ] = { 0, 0 };
		uint64_t frame = 0;
		uint64_t last_submit = 0;
		bool in_frame = false;
		timing_state timing;

	};

	struct device_registry {

		device_record* open = nullptr;
		uint32_t generation = 0;

	};

	extern device_registry devices_now;

	bool adapters_list ( backend_kind backend, bool overlays_off, stock::list < adapter >& into, stock::text& reason );

	device device_open ( const device_options& options, stock::text& reason );

	void device_close ( device which );

	bool device_valid ( device which );

	bool device_lost ( device which );

	device_record* device_find ( device which );

	const adapter& device_adapter ( device which );

	const limits& device_limits ( device which );

	const features& device_features ( device which );

	const char* backend_name ( backend_kind backend );

	const char* adapter_kind_name ( adapter_kind kind );

	const backend_calls* backend_table ( backend_kind backend );

	device_registry device_aside ( );

	void device_back ( const device_registry& kept );

	device_record* device_only ( );

	device device_now ( );

	int32_t frame_slot ( uint64_t frame );

	uint64_t frame_completed ( device_record& record );

	void graves_settle ( device_record& record, bool everything );

}