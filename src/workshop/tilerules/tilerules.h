#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "maps/map/map.h"
#include "play/tilework/tilework.h"

#define TILERULES_NEAR 0.001f
#define TILERULES_ROUND 8
#define TILERULES_BEAT_LEAST 5

namespace workshop {

	bool tilerules_make ( const maps::map_tileset& set, const double* cell, double aside, play::tilework_rules& out, bool& rough );

	stock::text tilerules_name ( const stock::text& given );

	bool tilerules_shaped ( const maps::map_tile& tile );

	bool tilerules_solid ( const maps::map_tileset& set, const stock::list < uint32_t >& cells );

	void tilerules_points ( const maps::map_object& shape, stock::list < maps::map_point >& out );

	void tilerules_clip ( stock::list < stock::vector2 >& points, int32_t axis, bool over );

	void tilerules_around ( stock::list < stock::vector2 >& points );

	double tilerules_turn ( stock::vector2 a, stock::vector2 b, stock::vector2 c );

	double tilerules_area ( const stock::list < stock::vector2 >& points );

	void tilerules_thin ( stock::list < stock::vector2 >& points );

	bool tilerules_form ( const maps::map_tileset& set, const maps::map_tile& tile, const double* cell, double aside, play::tilework_form& out, bool& rough );

	bool tilerules_whole ( const play::tilework_form& form );

	void tilerules_steps ( const maps::map_tileset& set, const maps::map_tile& tile, play::tilework_rules& out );

}