#pragma once

#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/names/names.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "gpu/resources/resources.h"
#include "graphics/filters/filters.h"
#include "graphics/graph/graph.h"
#include "graphics/paints/paints.h"
#include "graphics/post/post.h"
#include "graphics/sampling/sampling.h"

#define PASSES_MOST 16
#define PASSES_READS 3
#define PASSES_LIGHT "light"
#define PASSES_PICTURE "picture"
#define PASSES_BUILT_IN "built-in pass.shade"
#define PASSES_SIZE_LEAST 0.0625f
#define PASSES_IDLE 120

namespace graphics {

	struct mesh_drawer;

	extern const char* const passes_shader_head;

	extern const char* const passes_shader_source;

	extern const char* const passes_lay_source;

	enum class pass_stage : int32_t {

		PICTURE,
		LIGHT,
		SOLID,
		SHOWN

	};

	struct pass_item {

		stock::name file;
		stock::name picture;
		stock::name reads [ PASSES_READS ];
		stock::name writes;
		float own [ 4 ] = { };
		float size = 1.0f;
		pass_stage stage = pass_stage::PICTURE;
		bool keep = false;

	};

	struct pass_kept {

		stock::name name;
		gpu::texture pictures [ 2 ];
		int32_t width = 0;
		int32_t height = 0;
		int32_t now = 0;
		pass_stage stage = pass_stage::PICTURE;
		bool filled = false;
		bool used = false;

	};

	struct pass_state {

		stock::list < filter_slot > slots;
		graph_pool pool;
		gpu::shader lay;
		sampled_pipeline over;
		gpu::pipeline copy;

	};

	struct pass_named {

		stock::name name;
		graph_texture now;

	};

	struct pass_order {

		const stock::list < pass_item >* items = nullptr;
		filter_run run;
		gpu::texture from;
		gpu::texture light;
		gpu::texture into;
		stock::list < pass_kept >* kept = nullptr;
		pass_stage stage = pass_stage::PICTURE;

	};

	struct pass_work {

		const mesh_drawer* meshes = nullptr;
		post_drawer* post = nullptr;
		const filter_slot* slot = nullptr;
		const pass_item* item = nullptr;
		const filter_run* run = nullptr;
		graph_texture reads [ PASSES_READS ];
		graph_texture into;
		bool fine = true;

	};

	bool passes_read ( void* context, const char* name, const char* from, stock::text& path, stock::text& source );

	bool passes_compile ( const stock::text& root, const stock::text& code, paint_program& out );

	void passes_ready ( mesh_drawer& meshes, post_drawer& post, pass_state& state, stock::list < pass_item >& items, bool& deep, bool& marks );

	bool passes_lit ( pass_stage stage );

	int32_t passes_count ( const stock::list < pass_item >& items, pass_stage stage );

	int32_t passes_last ( const stock::list < pass_item >& items, pass_stage stage, stock::name writes );

	bool passes_replace ( const stock::list < pass_item >& items, pass_stage stage );

	graph_texture passes_found ( const stock::list < pass_named >& named, stock::name name );

	void passes_name ( stock::list < pass_named >& named, stock::name name, graph_texture now );

	pass_kept* passes_keep ( gpu::device on, const pass_order& order, const pass_item& item );

	void passes_work ( graph_context& context, void* data );

	bool passes_draw ( mesh_drawer& meshes, post_drawer& post, pass_state& state, gpu::commands list, const pass_order& order, gpu::texture& out );

	bool passes_lay_ready ( post_drawer& post, pass_state& state );

	bool passes_lay ( post_drawer& post, pass_state& state, gpu::commands list, gpu::texture from, int32_t width, int32_t height, int32_t samples );

	bool passes_copy ( post_drawer& post, pass_state& state, gpu::commands list, gpu::texture from, gpu::texture into );

	void passes_turn ( gpu::device on, stock::list < pass_kept >& kept );

	void passes_drop ( gpu::device on, stock::list < pass_kept >& kept );

	void passes_end ( post_drawer& post, pass_state& state );

}