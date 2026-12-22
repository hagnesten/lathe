#pragma once

#include "stock/essentials/integers/integers.h"
#include "sdk/lathe/lathe.h"

namespace world {

	struct own_physics_state {

		lathe::buffer < uint8_t > contacts_3d;
		lathe::buffer < uint8_t > contacts_2d;

	};

}