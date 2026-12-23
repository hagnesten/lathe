#pragma once

#include "stock/essentials/integers/integers.h"
#include "play/drawing/drawing.h"

#define ZONES_MOST 64

namespace play {

	struct zone_place {

		world::entity one;
		uint64_t key = 0;
		int32_t order = 0;
		float share = 0.0f;

	};

	float zones_share ( const lathe::zone_3d& zone, const world::placed_transform& placed, const stock::vector3d& at );

	int32_t zones_gather ( world::world& in, const stock::vector3d& at, zone_place* out );

	void zones_blend ( world::world& in, world::entity camera, drawing_eye& eye );

	void zones_numbers ( float* from, const float* to, int32_t count, float share );

	void zones_amount ( float& from, float to, float* others, const float* theirs, int32_t count, float share );

	void zones_grading ( graphics::grading_settings& from, const graphics::grading_settings& to, float share );

	void zones_post ( graphics::post_settings& from, const graphics::post_settings& to, float share );

}