#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "gpu/resources/resources.h"
#include "gpu/drawing/drawing.h"

#define GRAPH_ACCESSES_MOST 16

namespace graphics {

	struct graph;

	struct graph_texture {

		uint32_t value = 0;

	};

	enum class graph_use : int32_t {

		SAMPLED,
		STORAGE_READ,
		STORAGE_WRITE,
		COLOR,
		DEPTH,
		DEPTH_READ,
		COPY_SOURCE,
		COPY_TARGET

	};

	struct graph_texture_desc {

		gpu::format pixels = gpu::format::RGBA8_UNORM;
		float scale = 1.0f;
		int32_t width = 0;
		int32_t height = 0;
		int32_t mips = 1;
		const char* name = "";

	};

	struct graph_resource {

		stock::text name;
		graph_texture_desc desc;
		gpu::texture_desc real;
		gpu::texture texture;
		bool imported = false;
		bool exported = false;
		bool needed = false;
		int32_t first_use = -1;
		int32_t last_use = -1;
		int32_t pool_slot = -1;

	};

	struct graph_access {

		int32_t resource = -1;
		graph_use use = graph_use::SAMPLED;
		bool writes = false;
		gpu::load_choice load = gpu::load_choice::LOAD;
		gpu::clear_value clear;
		gpu::store_choice store = gpu::store_choice::STORE;

	};

	struct graph_context {

		gpu::device on;
		gpu::commands list;
		graph* frame = nullptr;
		int32_t pass = -1;

	};

	typedef void ( *graph_work ) ( graph_context& context, void* data );

	struct graph_pass {

		stock::text name;
		graph_work work = nullptr;
		void* data = nullptr;
		graph_access accesses [ GRAPH_ACCESSES_MOST ];
		int32_t access_count = 0;
		bool keep = false;
		bool kept = false;

	};

	struct graph_pool_entry {

		gpu::texture texture;
		gpu::texture_desc desc;
		uint64_t last_frame = 0;
		bool taken = false;

	};

	struct graph_pool {

		stock::list < graph_pool_entry > entries;
		uint64_t frame = 0;
		int32_t made = 0;

	};

	struct graph {

		gpu::device on;
		graph_pool* pool = nullptr;
		int32_t width = 0;
		int32_t height = 0;
		stock::list < graph_resource > resources;
		stock::list < graph_pass > passes;
		stock::text problem;
		bool compiled = false;

	};

	void graph_begin ( graph& frame, gpu::device on, graph_pool& pool, int32_t width, int32_t height );

	graph_texture graph_import ( graph& frame, gpu::texture texture, const char* name );

	graph_texture graph_create ( graph& frame, const graph_texture_desc& desc );

	int32_t graph_add ( graph& frame, const char* name, graph_work work, void* data );

	bool graph_access_add ( graph& frame, int32_t pass, graph_texture texture, graph_use use, bool writes, gpu::load_choice load, const gpu::clear_value& clear );

	bool graph_reads ( graph& frame, int32_t pass, graph_texture texture, graph_use use );

	bool graph_writes ( graph& frame, int32_t pass, graph_texture texture, graph_use use );

	bool graph_clears ( graph& frame, int32_t pass, graph_texture texture, graph_use use, const gpu::clear_value& clear );

	void graph_keep ( graph& frame, int32_t pass );

	void graph_export ( graph& frame, graph_texture texture );

	bool graph_fail ( graph& frame, const char* message, const char* pass, const char* resource );

	uint32_t graph_uses_of ( const graph& frame, int32_t resource );

	bool graph_pool_take ( graph& frame, graph_resource& resource );

	void graph_pool_give ( graph& frame, graph_resource& resource );

	void graph_pool_trim ( graph_pool& pool, gpu::device on, uint64_t idle_frames );

	void graph_pool_drop ( graph_pool& pool, gpu::device on );

	bool graph_compile ( graph& frame );

	bool graph_record ( graph& frame, gpu::commands list );

	void graph_end ( graph& frame );

	gpu::texture graph_real ( const graph_context& context, graph_texture texture );

	const char* graph_use_name ( graph_use use );

	void graph_write_text ( const graph& frame, stock::writer& out );

}