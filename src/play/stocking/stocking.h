#pragma once

#include "stock/strings/text/text.h"
#include "world/world/world.h"

namespace play {

	bool stocking_takes ( const stock::text& name );

	void stocking_offer ( world::world& into, const stock::text& name, const stock::text& letters );

	void stocking_files ( world::world& into, const stock::text& root );

}