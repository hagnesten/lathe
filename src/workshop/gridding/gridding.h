#pragma once

#include "stock/essentials/integers/integers.h"
#include "maps/map/map.h"

namespace workshop {

	struct gridding_layout {

		uint32_t grid = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t pad_x = 0;
		int32_t pad_y = 0;
		double cell [ 2 ] = { };
		double x = 0.0;
		double y = 0.0;

	};

	gridding_layout gridding_of ( const maps::map_document& map, const maps::map_layer& layer );

	int64_t gridding_at ( const gridding_layout& from, int32_t column, int32_t row );

	void gridding_corner ( const maps::map_document& map, const maps::map_layer& layer, int32_t column, int32_t row, double& left, double& bottom );

	void gridding_project ( const maps::map_document& map, double x, double y, double& across, double& down );

	maps::map_object gridding_object ( const maps::map_document& map, const maps::map_object& object );

}