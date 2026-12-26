#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/names/names.h"
#include "models/materials/materials.h"
#include "models/model/model.h"
#include "sdk/lathe/lathe.h"

#define WATERS_CODE "built-in water.shade"
#define WATERS_MOVING "built-in waves.shade"
#define WATERS_GRID "built-in water grid"
#define WATERS_LOOK "built-in water "
#define WATERS_SIDE 64
#define WATERS_CELL 0.5f
#define WATERS_RINGS 12
#define WATERS_WAVED 8

namespace graphics {

	struct mesh_drawer;

	extern const char* const waters_source;

	extern const char* const waters_moving_source;

	struct water_item {

		stock::name look;
		lathe::water_3d settings;
		float place [ 2 ] = { };

	};

	bool waters_code ( const stock::text& path, stock::text& source );

	bool waters_grid_is ( stock::name path );

	bool waters_look_is ( stock::name path );

	void waters_point ( models::model& into, float x, float z );

	void waters_grid ( models::model& into );

	void waters_knob ( models::material& into, const char* name, float a, float b, float c, float d );

	void waters_look ( const water_item& from, models::material& out );

	void waters_show ( mesh_drawer& drawer, const stock::list < water_item >& all );

}