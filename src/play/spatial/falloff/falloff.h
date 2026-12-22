#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "sdk/lathe/lathe.h"

#define FALLOFF_FADE_FROM 0.8f
#define FALLOFF_NEAR_LEAST 0.001f

namespace play {

	float falloff_level ( const lathe::sound_3d& one, float distance );

	float falloff_edge ( float distance, float far );

	float falloff_cone ( const lathe::sound_3d& one, stock::vector3 facing, stock::vector3 toward_listener );

}