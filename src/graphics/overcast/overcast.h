#pragma once

#include "graphics/air/painting/painting.h"
#include "graphics/clouds/clouds.h"
#include "stock/strings/names/names.h"

#define OVERCAST_WIDE 512
#define OVERCAST_MIPS 9
#define OVERCAST_EVEN_WIDE 32
#define OVERCAST_EVEN_LEVEL 5
#define OVERCAST_BRUSHES 3
#define OVERCAST_COLORS 15
#define OVERCAST_SOURCES ( OVERCAST_MIPS + 1 )
#define OVERCAST_MOVED 0.003f
#define OVERCAST_NEAREST 0.05f

namespace graphics {

	struct overcast_look {

		cloud_layer clouds;
		stock::name picture;
		float toward [ 3 ] = { };
		float colors [ OVERCAST_COLORS ] = { };
		int32_t air = -1;

	};

	struct overcast_sky {

		gpu::device on;
		gpu::shader vertex;
		air_brush brushes [ OVERCAST_BRUSHES ];
		gpu::sampler filter;
		gpu::texture panorama;
		gpu::texture rough;
		gpu::texture even;
		gpu::view levels [ OVERCAST_MIPS ];
		gpu::view roughs [ AIR_ROUGH_LEVELS ];
		gpu::bind_set sources [ OVERCAST_SOURCES ];
		overcast_look shown;
		int32_t paints = 0;
		stock::text problem;

	};

	extern const char* const overcast_source;

	bool overcast_begin ( overcast_sky& sky, gpu::device on );

	bool overcast_pictures_make ( overcast_sky& sky );

	void overcast_end ( overcast_sky& sky );

	bool overcast_wanted ( const scene_view& view );

	void overcast_read ( const mesh_drawer& meshes, const scene_view& view, overcast_look& out );

	bool overcast_changed ( const overcast_look& a, const overcast_look& b );

	bool overcast_spread ( overcast_sky& sky, gpu::commands list );

	bool overcast_paint ( overcast_sky& sky, cloud_drawer& clouds, mesh_drawer& meshes, gpu::commands list, scene_view& view );

}