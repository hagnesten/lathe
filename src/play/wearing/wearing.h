#pragma once

#include "stock/essentials/integers/integers.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"
#include "models/outfits/listing/listing.h"
#include "models/outfits/wearing/wearing.h"

namespace play {

	void wearing_tick ( world::world& in );

	void wearing_spare ( world::world& in );

	bool wearing_apply ( const models::outfit& of, const lathe::wear_3d& from, models::outfit_worn& into );

	bool wearing_choice ( const models::outfit_slot& of, uint32_t value, int32_t& out );

}