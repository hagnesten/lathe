#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"

#define AIR_GROUND 6360.0f
#define AIR_THICK 100.0f
#define AIR_WIDE 128
#define AIR_THROUGH_ROWS 32
#define AIR_MANY_SIDE 24
#define AIR_ROWS ( AIR_THROUGH_ROWS + AIR_MANY_SIDE )
#define AIR_STEPS 32
#define AIR_SUN_WIDE 0.0047f
#define AIR_HAZE_FORWARD 0.8f

namespace graphics {

	struct air_settings {

		float blue = 1.0f;
		float haze = 1.0f;
		float ozone = 1.0f;
		float ground [ 3 ] = { 0.1f, 0.1f, 0.1f };

	};

	struct air_look {

		bool on = false;
		air_settings of;
		float height = 0.0f;
		float sun [ 3 ] = { };

	};

	struct air_mix {

		stock::vector3 blue;
		float haze = 0.0f;
		stock::vector3 lost;

	};

	struct air_stride {

		air_mix mixed;
		stock::vector3 faded;
		stock::vector3 share;
		float along = 0.0f;
		float height = 0.0f;

	};

	struct air_tables {

		air_settings of;
		stock::list < float > cells;

	};

	air_mix air_mixed ( const air_settings& of, float height );

	bool air_way ( float height, float rise, float& length );

	float air_height ( float height, float rise, float along );

	stock::vector3 air_faded ( const stock::vector3& lost, float length );

	air_stride air_stride_at ( const air_settings& of, float height, float rise, float length, int32_t at, int32_t steps );

	float air_rise ( float height, float rise, float facing, float along, float now );

	stock::vector3 air_through ( const air_settings& of, float height, float rise );

	float air_sun_shown ( float height, float rise );

	void air_through_cell ( int32_t x, int32_t y, float& height, float& rise );

	void air_through_place ( float height, float rise, float& x, float& y );

	stock::vector3 air_read ( const air_tables& from, float x, float y );

	void air_tables_make ( const air_settings& of, air_tables& out );

	stock::vector3 air_many_make ( const air_tables& from, float height, float sun_rise );

	stock::vector3 air_many ( const air_tables& from, float height, float sun_rise );

	stock::vector3 air_grounded ( const air_tables& from, float sun_rise );

	stock::vector3 air_sunlight ( const air_tables& from, float height, float rise );

	stock::vector3 air_light ( const air_tables& from, float height, const stock::vector3& look, const stock::vector3& sun );

}