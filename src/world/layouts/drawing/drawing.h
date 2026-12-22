#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr const char* rows_words < lathe::mesh_3d_shape > [ ] = { "cube", "sphere", "plane", "cylinder", "cone" };

	template < >
	inline constexpr const char* rows_words < lathe::light_3d_kind > [ ] = { "sun", "point", "spot" };

	template < >
	inline constexpr const char* rows_words < lathe::post_3d_tone > [ ] = { "none", "neutral", "filmic" };

	template < >
	inline constexpr const char* rows_words < lathe::sprite_3d_facing > [ ] = { "flat", "camera", "upright" };

	template < >
	inline constexpr const char* rows_words < lathe::particles_3d_blend > [ ] = { "alpha", "add" };

	template < >
	inline constexpr field_row rows_fields < lathe::mesh_3d > [ ] = {

		ROWS_FIELD ( lathe::mesh_3d, shape, .names = rows_names < lathe::mesh_3d_shape > ( ) ),
		ROWS_FIELD ( lathe::mesh_3d, color, .color = true ),
		ROWS_FIELD ( lathe::mesh_3d, metal ),
		ROWS_FIELD ( lathe::mesh_3d, rough )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::camera_3d > [ ] = {

		ROWS_FIELD ( lathe::camera_3d, field_y ),
		ROWS_FIELD ( lathe::camera_3d, near ),
		ROWS_FIELD ( lathe::camera_3d, far ),
		ROWS_FIELD ( lathe::camera_3d, background, .color = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::light_3d > [ ] = {

		ROWS_FIELD ( lathe::light_3d, kind, .names = rows_names < lathe::light_3d_kind > ( ) ),
		ROWS_FIELD ( lathe::light_3d, color, .color = true ),
		ROWS_FIELD ( lathe::light_3d, intensity ),
		ROWS_FIELD ( lathe::light_3d, range ),
		ROWS_FIELD ( lathe::light_3d, cone ),
		ROWS_FIELD ( lathe::light_3d, inner ),
		ROWS_FIELD ( lathe::light_3d, shadows )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::model_3d > [ ] = {

		ROWS_FIELD ( lathe::model_3d, path, .asset = TYPES_ASSET_MODEL )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::animation_3d > [ ] = {

		ROWS_FIELD ( lathe::animation_3d, clip ),
		ROWS_FIELD ( lathe::animation_3d, time ),
		ROWS_FIELD ( lathe::animation_3d, speed ),
		ROWS_FIELD ( lathe::animation_3d, start ),
		ROWS_FIELD ( lathe::animation_3d, loop ),
		ROWS_FIELD ( lathe::animation_3d, playing )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::post_3d > [ ] = {

		ROWS_FIELD ( lathe::post_3d, exposure ),
		ROWS_FIELD ( lathe::post_3d, tone, .names = rows_names < lathe::post_3d_tone > ( ) ),
		ROWS_FIELD ( lathe::post_3d, bloom ),
		ROWS_FIELD ( lathe::post_3d, bloom_threshold ),
		ROWS_FIELD ( lathe::post_3d, vignette ),
		ROWS_FIELD ( lathe::post_3d, saturation ),
		ROWS_FIELD ( lathe::post_3d, contrast ),
		ROWS_FIELD ( lathe::post_3d, smoothing )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::sky_3d > [ ] = {

		ROWS_FIELD ( lathe::sky_3d, top, .color = true ),
		ROWS_FIELD ( lathe::sky_3d, horizon, .color = true ),
		ROWS_FIELD ( lathe::sky_3d, ground, .color = true ),
		ROWS_FIELD ( lathe::sky_3d, intensity ),
		ROWS_FIELD ( lathe::sky_3d, sun_size ),
		ROWS_FIELD ( lathe::sky_3d, light ),
		ROWS_FIELD ( lathe::sky_3d, turn ),
		ROWS_FIELD ( lathe::sky_3d, picture, .asset = TYPES_ASSET_PICTURE )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::sprite_3d > [ ] = {

		ROWS_FIELD ( lathe::sprite_3d, picture, .asset = TYPES_ASSET_PICTURE ),
		ROWS_FIELD ( lathe::sprite_3d, color, .color = true ),
		ROWS_FIELD ( lathe::sprite_3d, size ),
		ROWS_FIELD ( lathe::sprite_3d, pivot ),
		ROWS_FIELD ( lathe::sprite_3d, facing, .names = rows_names < lathe::sprite_3d_facing > ( ) ),
		ROWS_FIELD ( lathe::sprite_3d, cutout ),
		ROWS_FIELD ( lathe::sprite_3d, shadows ),
		ROWS_FIELD ( lathe::sprite_3d, smooth ),
		ROWS_FIELD ( lathe::sprite_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::particles_3d > [ ] = {

		ROWS_FIELD ( lathe::particles_3d, picture, .asset = TYPES_ASSET_PICTURE ),
		ROWS_FIELD ( lathe::particles_3d, start, .color = true ),
		ROWS_FIELD ( lathe::particles_3d, end, .color = true ),
		ROWS_FIELD ( lathe::particles_3d, size_start ),
		ROWS_FIELD ( lathe::particles_3d, size_end ),
		ROWS_FIELD ( lathe::particles_3d, rate ),
		ROWS_FIELD ( lathe::particles_3d, life ),
		ROWS_FIELD ( lathe::particles_3d, speed ),
		ROWS_FIELD ( lathe::particles_3d, spread ),
		ROWS_FIELD ( lathe::particles_3d, gravity ),
		ROWS_FIELD ( lathe::particles_3d, blend, .names = rows_names < lathe::particles_3d_blend > ( ) ),
		ROWS_FIELD ( lathe::particles_3d, most ),
		ROWS_FIELD ( lathe::particles_3d, playing ),
		ROWS_FIELD ( lathe::particles_3d, color_over_life ),
		ROWS_FIELD ( lathe::particles_3d, spare, .spare = true )

	};

}