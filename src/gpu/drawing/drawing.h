#pragma once

#include "stock/essentials/integers/integers.h"
#include "gpu/handles/handles.h"
#include "gpu/formats/formats.h"
#include "gpu/pipelines/pipelines.h"

namespace gpu {

	enum class load_choice : int32_t {

		LOAD,
		CLEAR,
		DISCARD

	};

	enum class store_choice : int32_t {

		STORE,
		DISCARD

	};

	struct pass_target {

		view target;
		load_choice load = load_choice::CLEAR;
		store_choice store = store_choice::STORE;
		clear_value clear;
		view resolve;

	};

	struct pass_desc {

		pass_target colors [ 8 ];
		int32_t color_count = 0;
		pass_target depth;
		int32_t left = 0;
		int32_t top = 0;
		int32_t width = 0;
		int32_t height = 0;
		const char* name = "";

	};

	bool pass_begin ( commands list, const pass_desc& desc );

	void pass_end ( commands list );

	bool pipeline_set ( commands list, pipeline which );

	bool bind_set_use ( commands list, int32_t index, bind_set which );

	bool draw_data ( commands list, const void* data, int32_t size );

	bool vertices_set ( commands list, int32_t stream, buffer from, int64_t offset );

	bool indices_set ( commands list, buffer from, int64_t offset, bool wide );

	void viewport_set ( commands list, float x, float y, float width, float height, float near = 0.0f, float far = 1.0f );

	void scissor_set ( commands list, int32_t x, int32_t y, int32_t width, int32_t height );

	bool draw ( commands list, int32_t vertices, int32_t instances = 1, int32_t first_vertex = 0, int32_t first_instance = 0 );

	bool draw_indexed ( commands list, int32_t indices, int32_t instances = 1, int32_t first_index = 0, int32_t vertex_offset = 0, int32_t first_instance = 0 );

	bool draw_indirect ( commands list, buffer from, int64_t offset, int32_t count, int32_t stride, bool indexed );

	bool dispatch ( commands list, int32_t x, int32_t y, int32_t z );

	bool dispatch_indirect ( commands list, buffer from, int64_t offset );

	void label_begin ( commands list, const char* name );

	void label_end ( commands list );

}