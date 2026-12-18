#pragma once

#include "parts/parts.h"

namespace ember {

	[[lathe::system ( input )]]
	void pilot_steer ( lathe::query < const body&, const player& > players, lathe::query < const body&, const spark& > sparks, lathe::query < const body&, const drifter& > drifters, const arena_state& state, pilot_state& pilot, lathe::input& given );

}