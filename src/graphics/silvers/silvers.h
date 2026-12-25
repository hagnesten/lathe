#pragma once

#include "gpu/device/device.h"
#include "gpu/drawing/drawing.h"
#include "gpu/resources/resources.h"
#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"

#define SILVERS_MOST 4
#define SILVERS_MIPS 8
#define SILVERS_ROW_FLOATS 20
#define SILVERS_LEAST 0.001f
#define SILVERS_MARGIN 0.06f

namespace graphics {

	struct behind_drawer;

	struct canvas;

	struct scene_target;

	struct scene_view;

	struct silver_item {

		float place [ 3 ] = { };
		float ways [ 9 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };
		float half [ 2 ] = { 1.0f, 1.0f };
		float strength = 1.0f;
		float away = 3.0f;
		float thick = 0.01f;

	};

	struct silver_look {

		silver_item of;
		float view_projection [ 16 ] = { };
		float eye [ 3 ] = { };
		float box [ 4 ] = { };

	};

	struct silver_picture {

		gpu::texture picture;
		gpu::view levels [ SILVERS_MOST * SILVERS_MIPS ];
		gpu::bind_set sources [ SILVERS_MOST * SILVERS_MIPS ];
		gpu::bind_set light;
		int32_t mips = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t room = 0;
		stock::list < silver_look > looks;

	};

	bool silvers_make ( behind_drawer& by, gpu::texture light, int32_t width, int32_t height, int32_t room, silver_picture& out );

	void silvers_drop ( gpu::device on, silver_picture& which );

	bool silvers_box ( const silver_item& of, const float* view_projection, float* out );

	bool silvers_look ( const silver_item& of, const float* view_projection, const float* eye, silver_look& out );

	void silvers_choose ( const stock::list < silver_item >& from, const float* view_projection, const float* eye, stock::list < silver_look >& out );

	bool silvers_pass ( canvas& paint, gpu::commands list, const scene_view& view, const silver_look& look, scene_target& target );

	bool silvers_keep ( behind_drawer& by, gpu::commands list, const silver_picture& into, int32_t layer );

	bool silvers_draw ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, scene_target& target );

	int64_t silvers_bytes ( const silver_picture* from );

	void silvers_write ( const silver_picture* from, float* into );

}