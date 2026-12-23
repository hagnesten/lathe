#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"
#include "graphics/coarse/coarse.h"
#include "graphics/fans/fans.h"
#include "graphics/paints/paints.h"
#include "graphics/sprites/sprites.h"
#include "graphics/stencils/stencils.h"
#include "models/materials/materials.h"

#define COATS_NONE -1
#define COATS_DRAW_DATA 128
#define COATS_PICTURE_SIDE 4096
#define COATS_GROWN 2.0f

namespace graphics {

	extern const char* const coats_source;

	enum class coat_form : int32_t {

		PICTURE,
		BOX,
		ROUND,
		WHOLE

	};

	struct coat_wish {

		const char* path = nullptr;
		float across [ 2 ] = { 0.0f, 0.0f };
		float scale = 1.0f;
		float depth = 0.0f;
		float time = 0.0f;
		float own [ 4 ] = { };
		const models::material_shared* shared = nullptr;
		int32_t shared_count = 0;

	};

	struct coat_use {

		int32_t look = COATS_NONE;
		coat_form form = coat_form::PICTURE;
		float place [ 4 ] = { };
		float own [ 4 ] = { };
		float time = 0.0f;
		float depth = 0.0f;

	};

	struct coat_numbers {

		float view [ 16 ] = { };
		float cut [ 4 ] = { };
		float place [ 4 ] = { };
		float own [ 4 ] = { };
		float rest [ 4 ] = { };

	};

	static_assert ( sizeof ( coat_numbers ) == COATS_DRAW_DATA, "a coat fills the draw data" );

	struct coat_pipeline {

		uint32_t vertex = 0;
		bool cut = false;
		bool adding = false;
		gpu::pipeline made;

	};

	struct coat_code {

		paint_program program;
		gpu::shader pixel;
		gpu::shader cut_pixel;
		gpu::bind_layout layout;
		gpu::bind_layout cut_layout;
		int32_t cut_binding = 0;
		stock::list < coat_pipeline > pipelines;
		stock::list < stencil_set > stencils;
		stock::text problem;

	};

	struct coat_picture {

		stock::text path;
		stock::text file;
		bool shown = true;
		bool waiting = false;
		gpu::texture texture;
		int32_t width = 1;
		int32_t height = 1;
		stock::list < stock::list < uint8_t > > levels;

	};

	struct coat_set {

		gpu::texture page;
		gpu::sampler filter;
		gpu::bind_set set;

	};

	struct coat_look {

		stock::text path;
		models::material look;
		stock::list < stock::text > files;
		int32_t code = COATS_NONE;
		stock::list < int32_t > pictures;
		gpu::buffer values;
		gpu::buffer own_values;
		stock::list < coat_set > sets;
		uint64_t shared_key = 0;
		bool linked = false;
		bool sent = false;
		bool failed = false;
		stock::text problem;

	};

	struct coat_shelf {

		gpu::device on;
		stock::text root;
		gpu::sampler crisp;
		gpu::sampler smooth;
		gpu::sampler repeat;
		gpu::sampler crisp_repeat;
		gpu::sampler clamp;
		stock::list < coat_look > looks;
		stock::list < coat_code > codes;
		stock::list < coat_picture > pictures;
		stock::list < coat_use > uses;
		stock::list < models::material_shared > shared;
		stock::list < uint8_t > bytes;
		stock::text problem;

	};

	bool coats_begin ( coat_shelf& shelf, gpu::device on );

	void coats_end ( coat_shelf& shelf );

	bool coats_compile ( const stock::text& root, const stock::text& code, bool cut, paint_program& out );

	void coats_code_fill ( coat_shelf& shelf, coat_code& made );

	void coats_code_drop ( coat_shelf& shelf, coat_code& from );

	int32_t coats_code ( coat_shelf& shelf, const stock::text& code );

	int32_t coats_picture ( coat_shelf& shelf, const stock::text& path, bool shown );

	void coats_picture_fill ( coat_shelf& shelf, coat_picture& made );

	int32_t coats_find ( coat_shelf& shelf, const char* path );

	void coats_fill ( coat_shelf& shelf, coat_look& made );

	void coats_wear ( coat_shelf& shelf, coat_look& made );

	void coats_unset ( coat_shelf& shelf, coat_look& from );

	void coats_forget ( coat_shelf& shelf, gpu::texture picture );

	bool coats_show ( coat_shelf& shelf, const char* path, const models::material& look );

	int32_t coats_reload ( coat_shelf& shelf, const stock::text& path );

	int32_t coats_use ( coat_shelf& shelf, const coat_wish& wish, const float* transform );

	bool coats_send ( coat_shelf& shelf, gpu::commands list, const void* from, int32_t size, gpu::buffer& into );

	bool coats_upload ( coat_shelf& shelf, gpu::commands list );

	gpu::pipeline coats_pipeline ( coat_shelf& shelf, coat_code& from, const gpu::pipeline_desc& plain, bool cut, bool adding );

	gpu::bind_set coats_set ( coat_shelf& shelf, coat_look& look, gpu::texture page, gpu::sampler filter );

	bool coats_stencil ( coat_shelf& shelf, coat_code& from, gpu::commands list, gpu::texture picture );

	bool coats_start ( coat_shelf& shelf, gpu::commands list, const gpu::pipeline_desc& plain, const float* camera, const coat_use& use, const stencil_cut* cut, const coarse_layer* layer );

	bool coats_sprites ( coat_shelf& shelf, sprite_drawer& drawer, gpu::commands list, const float* camera, int32_t first, int32_t count, bool crisp, const coat_use& use, const stencil_cut* cut, const coarse_layer* layer );

	bool coats_fan ( coat_shelf& shelf, fan_drawer& drawer, gpu::commands list, const float* camera, gpu::texture page, int32_t first, int32_t count, bool crisp, const coat_use& use, const stencil_cut* cut, const coarse_layer* layer );

}