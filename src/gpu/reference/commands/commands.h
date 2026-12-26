#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gpu/reference/objects/objects.h"

namespace gpu {

	enum class reference_step : int32_t {

		COPY_BUFFER,
		FILL_BUFFER,
		COPY_TEXTURE,
		CLEAR_TEXTURE,
		PASS_BEGIN,
		PASS_END,
		PIPELINE,
		SET,
		DRAW_DATA,
		VERTICES,
		INDICES,
		VIEWPORT,
		SCISSOR,
		DRAW,
		DRAW_INDEXED,
		DRAW_INDIRECT,
		DISPATCH,
		DISPATCH_INDIRECT,
		TIMESTAMP,
		RAY_MESH,
		RAY_SCENE

	};

	struct reference_command {

		reference_step kind = reference_step::DRAW;
		void* first = nullptr;
		void* second = nullptr;
		int64_t numbers [ 6 ] = { };
		float reals [ 6 ] = { };
		texture_copy region;
		clear_value clear;
		ray_mesh_native mesh;
		bool flag = false;
		int32_t extra = -1;

	};

	struct reference_list {

		reference_device* device = nullptr;
		int32_t slot = 0;
		stock::list < reference_command > commands;
		stock::list < pass_native > passes;
		stock::list < uint8_t > bytes;

	};

	struct reference_stream {

		reference_buffer* buffer = nullptr;
		int64_t offset = 0;

	};

	struct reference_drawing {

		reference_list* list = nullptr;
		pass_native pass;
		bool in_pass = false;
		reference_pipeline* pipeline = nullptr;
		reference_set* sets [ 4 ] = { };
		uint8_t draw_data [ GPU_DRAW_DATA_MOST ] = { };
		int32_t draw_data_size = 0;
		reference_stream streams [ GPU_VERTEX_STREAMS_MOST ];
		reference_buffer* indices = nullptr;
		int64_t index_offset = 0;
		bool wide = false;
		float viewport [ 6 ] = { };
		int32_t scissor [ 4 ] = { };

	};

	reference_command& reference_record ( void* list, reference_step kind );

	void* reference_commands_begin ( void* native, int32_t slot );

	uint64_t reference_commands_submit ( void* native, void* list );

	void reference_slot_reset ( void* native, int32_t slot );

	void reference_copy_buffer ( void* native, void* list, void* from, int64_t from_offset, void* to, int64_t to_offset, int64_t size );

	void reference_fill_buffer ( void* native, void* list, void* target, int64_t offset, int64_t size, uint32_t value );

	void reference_copy_buffer_texture ( void* native, void* list, void* buffer_object, void* texture_object, const texture_desc& texture, const texture_copy& region, bool into_texture );

	void reference_clear_texture ( void* native, void* list, void* texture_object, const texture_desc& texture, const clear_value& value );

	void reference_pass_begin ( void* native, void* list, const pass_native& pass );

	void reference_pass_end ( void* native, void* list );

	void reference_pipeline_set ( void* native, void* list, void* pipeline_object );

	void reference_set_use ( void* native, void* list, void* pipeline_object, int32_t index, void* set_object );

	void reference_draw_data ( void* native, void* list, void* pipeline_object, const void* data, int32_t size );

	void reference_vertices_set ( void* native, void* list, int32_t stream, void* buffer_object, int64_t offset );

	void reference_indices_set ( void* native, void* list, void* buffer_object, int64_t offset, bool wide );

	void reference_viewport_set ( void* native, void* list, float x, float y, float width, float height, float near, float far );

	void reference_scissor_set ( void* native, void* list, int32_t x, int32_t y, int32_t width, int32_t height );

	void reference_draw ( void* native, void* list, int32_t vertices, int32_t instances, int32_t first_vertex, int32_t first_instance );

	void reference_draw_indexed ( void* native, void* list, int32_t indices, int32_t instances, int32_t first_index, int32_t vertex_offset, int32_t first_instance );

	void reference_draw_indirect ( void* native, void* list, void* buffer_object, int64_t offset, int32_t count, int32_t stride, bool indexed );

	void reference_dispatch ( void* native, void* list, int32_t x, int32_t y, int32_t z );

	void reference_dispatch_indirect ( void* native, void* list, void* buffer_object, int64_t offset );

	void reference_label_begin ( void* native, void* list, const char* name );

	void reference_label_end ( void* native, void* list );

	bool reference_timestamps_ready ( void* native, stock::text& why );

	bool reference_timestamp_write ( void* native, void* list, int32_t slot, int32_t index );

	bool reference_timestamps_read ( void* native, int32_t slot, int32_t count, uint64_t* into );

	void reference_copy_texture_run ( const reference_command& step );

	void reference_clear_view ( reference_texture& texture, int32_t first_mip, int32_t mips, int32_t first_layer, int32_t layers, const clear_value& value, bool depth_part, const int32_t* area = nullptr );

	void reference_execute ( reference_list& list );

}