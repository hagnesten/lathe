#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "gpu/drawing/drawing.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/repeats/repeats.h"

#define IMPOSTORS_CODE "built-in far.shade"
#define IMPOSTORS_ACROSS 12
#define IMPOSTORS_BATCH 4
#define IMPOSTORS_OVER 2
#define IMPOSTORS_ROOM 1.08f
#define IMPOSTORS_CUT 0.5f
#define IMPOSTORS_LEVEL 7
#define IMPOSTORS_TRIANGLES_LEAST 64
#define IMPOSTORS_SMALL 64
#define IMPOSTORS_LARGE 128
#define IMPOSTORS_EYE 4.0f

namespace graphics {

	struct mesh_drawer;
	struct mesh_item;
	struct mesh_model_slot;

	extern const char* const impostors_paint_source;

	extern const char* const impostors_bake_source;

	enum class impostor_part : int32_t {

		COLOR,
		NORMALS,
		DEPTH,
		WORN,
		THROUGH,
		GLOW,
		COUNT

	};

	enum class impostor_picture : int32_t {

		COLOR,
		NORMALS,
		FINISH,
		GLOW,
		COUNT

	};

	struct impostor_file {

		int32_t texels = 0;
		int32_t triangles = 0;
		float middle [ 3 ] = { };
		float wide = 0.0f;
		bool wanted = false;
		bool made = false;
		bool failed = false;
		bool glows = false;
		bool thin = false;
		int64_t bytes = 0;
		gpu::texture pictures [ static_cast < int32_t > ( impostor_picture::COUNT ) ];

	};

	struct impostor_state {

		gpu::shader vertex;
		gpu::shader gather;
		gpu::shader shrink;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline gathers [ 2 ];
		gpu::pipeline shrinks [ 2 ];
		int32_t bindings [ static_cast < int32_t > ( impostor_part::COUNT ) ] = { };
		int32_t paint = -1;
		bool begun = false;
		bool failed = false;
		int64_t bytes = 0;

	};

	struct impostor_temps {

		gpu::texture parts [ static_cast < int32_t > ( impostor_part::COUNT ) ];
		gpu::texture depth;
		int32_t across = 0;

	};

	struct impostor_side {

		float right [ 3 ] = { };
		float up [ 3 ] = { };
		float toward [ 3 ] = { };

	};

	bool impostors_code ( const stock::text& path, stock::text& source );

	void impostors_side ( int32_t frame, impostor_side& out );

	int32_t impostors_frame ( const float* toward );

	bool impostors_begin ( mesh_drawer& drawer );

	void impostors_end ( mesh_drawer& drawer );

	void impostors_drop ( mesh_drawer& drawer, impostor_file& of );

	void impostors_keep ( mesh_drawer& drawer, mesh_model_slot& one );

	bool impostors_fits ( const mesh_drawer& drawer, const mesh_model_slot& file, const mesh_item& item );

	float impostors_take ( mesh_drawer& drawer, const mesh_item& item, int32_t slot, repeat_draw& made );

	bool impostors_make ( mesh_drawer& drawer, mesh_model_slot& one, impostor_temps& temps );

	bool impostors_bake ( mesh_drawer& drawer, gpu::commands list );

	bool impostors_draw ( mesh_drawer& drawer, gpu::commands list, const mesh_model_slot& one, const impostor_temps& temps, int32_t batch );

	bool impostors_pass ( mesh_drawer& drawer, gpu::commands list, const impostor_file& into, const gpu::view* from, int32_t mip, const int32_t* place, gpu::pipeline by, int32_t side );

	bool impostors_shrink ( mesh_drawer& drawer, gpu::commands list, const impostor_file& of, int32_t mip );

}