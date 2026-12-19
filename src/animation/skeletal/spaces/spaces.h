#pragma once

#include "stock/essentials/integers/integers.h"
#include "animation/skeletal/machines/machines.h"

namespace animation {

	void spaces_weights ( const machine_state& state, float x, float y, float* out );

	void spaces_line ( const machine_state& state, float x, float* out );

	void spaces_plane ( const machine_state& state, float x, float y, float* out );

}