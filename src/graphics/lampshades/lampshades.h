#pragma once

#include "gpu/frames/frames.h"
#include "image/picture/picture.h"
#include "stock/strings/names/names.h"
#include "stock/strings/text/text.h"

#define LAMPSHADES_MOST 64
#define LAMPSHADES_ROOM 4
#define LAMPSHADES_SIDE 512
#define LAMPSHADES_LEVELS 10

namespace graphics {

	struct mesh_drawer;
	struct mesh_lamp;
	struct mesh_light;

	struct lampshade {

		stock::name path;
		bool profile = false;
		bool wanted = false;
		bool loaded = false;
		bool live = false;
		float mean = 0.0f;
		float ahead = 0.0f;
		stock::list < float > tilts;
		stock::list < float > shares;
		stock::text problem;

	};

	void lampshades_want ( mesh_drawer& drawer, stock::name path );

	void lampshades_gather ( mesh_drawer& drawer, const mesh_light& light );

	bool lampshades_read ( const stock::text& path, lampshade& into, image::picture& out );

	bool lampshades_room ( mesh_drawer& drawer );

	bool lampshades_load ( mesh_drawer& drawer, gpu::commands list );

	int32_t lampshades_reload ( mesh_drawer& drawer, const stock::text& path );

	int32_t lampshades_find ( const mesh_drawer& drawer, stock::name path );

	void lampshades_lamp ( const mesh_drawer& drawer, const mesh_lamp& lamp, float* row );

	float lampshades_sun ( const mesh_drawer& drawer, const mesh_light& light, float* head );

	void lampshades_end ( mesh_drawer& drawer );

}