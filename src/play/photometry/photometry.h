#pragma once

#include "sdk/lathe/lathe.h"
#include "graphics/meshes/meshes.h"
#include "stock/math/vectors/vectors.h"

#define PHOTOMETRY_FULL 1.2f
#define PHOTOMETRY_AREA_LEAST 0.000001f

namespace play {

	float photometry_shown ( const lathe::photo_3d& photo );

	float photometry_strength ( const lathe::light_3d& light, const graphics::mesh_lamp& lamp, float shown );

	stock::vector3 photometry_tint ( float kelvin );

	void photometry_light ( const lathe::light_3d& light, const graphics::mesh_lamp& lamp, float shown, float* out );

}