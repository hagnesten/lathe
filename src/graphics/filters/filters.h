#pragma once

#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/names/names.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/creases/creases.h"
#include "graphics/marking/marking.h"
#include "graphics/paints/paints.h"
#include "graphics/post/post.h"

#define FILTERS_MOST 8
#define FILTERS_BUILT_IN "built-in filter.shade"

namespace graphics {

	struct mesh_drawer;

	extern const char* const filters_shader_head;

	extern const char* const filters_shader_source;

	struct filter_item {

		stock::name file;
		stock::name picture;
		float own [ 4 ] = { };
		float share = 1.0f;
		bool light = false;

	};

	struct filter_slot {

		paint_program program;
		gpu::shader pixel;
		gpu::pipeline over_light;
		gpu::pipeline over_picture;
		bool deep = false;
		bool marks = false;

	};

	typedef bool ( *filter_compile ) ( const stock::text& root, const stock::text& code, paint_program& out );

	struct filter_picture {

		gpu::texture light [ 2 ];
		gpu::texture shown [ 2 ];

	};

	struct filter_run {

		const stock::list < filter_item >* items = nullptr;
		const crease_picture* surfaces = nullptr;
		const mark_picture* marks = nullptr;
		const float* view_projection = nullptr;
		const float* eye = nullptr;
		double time = 0.0;
		float quality = 2.0f;
		int32_t width = 0;
		int32_t height = 0;

	};

	bool filters_read ( void* context, const char* name, const char* from, stock::text& path, stock::text& source );

	bool filters_build ( const stock::text& root, const stock::text& code, const char* entry, const stock::text& source, bool ( *reader ) ( void*, const char*, const char*, stock::text&, stock::text& ), const char* refused, paint_program& out );

	bool filters_compile ( const stock::text& root, const stock::text& code, paint_program& out );

	void filters_fill ( post_drawer& post, filter_slot& into, paint_program& read );

	int32_t filters_find ( const stock::list < filter_slot >& slots, stock::name file );

	int32_t filters_file ( mesh_drawer& meshes, post_drawer& post, stock::list < filter_slot >& slots, stock::name file, filter_compile compile = filters_compile );

	int32_t filters_reload ( mesh_drawer& meshes, post_drawer& post, stock::list < filter_slot >& slots, const stock::text& path, filter_compile compile = filters_compile );

	bool filters_ready ( mesh_drawer& meshes, post_drawer& post, stock::list < filter_slot >& slots, stock::list < filter_item >& items, bool& marks );

	int32_t filters_count ( const stock::list < filter_item >& items, bool light );

	void filters_knobs ( const filter_run& run, float* knobs );

	bool filters_draw ( const mesh_drawer& meshes, post_drawer& post, const stock::list < filter_slot >& slots, gpu::commands list, const filter_run& run, bool light, gpu::texture from, gpu::texture last, gpu::texture* kept, gpu::texture& out );

	gpu::texture filters_between ( gpu::device on, int32_t width, int32_t height, bool light, gpu::texture& kept );

	void filters_drop ( gpu::device on, gpu::texture* kept );

	void filters_end ( post_drawer& post, stock::list < filter_slot >& slots );

}