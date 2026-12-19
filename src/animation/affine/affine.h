#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/quaternions/quaternions.h"
#include "world/links/transforms/transforms.h"

namespace animation {

	struct affine_2d {

		float m [ 4 ] = { 1.0f, 0.0f, 0.0f, 1.0f };
		double x = 0.0;
		double y = 0.0;

	};

	float affine_turn ( const stock::quaternion& rotation );

	affine_2d affine_make ( double x, double y, float angle, float scale_x, float scale_y );

	affine_2d affine_placed ( const world::placed_transform& placed );

	affine_2d affine_then ( const affine_2d& outer, const affine_2d& inner );

	bool affine_invert ( const affine_2d& of, affine_2d& out );

	void affine_point ( const affine_2d& by, double x, double y, double& out_x, double& out_y );

	void affine_relative ( const affine_2d& by, float x, float y, float& out_x, float& out_y );

	float affine_wrap ( float angle );

}