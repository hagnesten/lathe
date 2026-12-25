#pragma once

#include "stock/essentials/integers/integers.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"

#define PARTING_SYSTEM "lathe_parting"
#define PARTING_CATCH 3.0f
#define PARTING_CLOSE 0.001f

namespace play {

	void parting_add ( world::schedule& plan, const world::type_registry* types );

	void parting_tick ( world::system_context& context );

	float parting_wanted ( const lathe::parting& one, double away );

	void parting_views ( float line, bool stacked, lathe::vector4& first, lathe::vector4& other );

	bool parting_view ( world::world& in, world::entity camera, const lathe::vector4& view );

	void parting_one ( world::world& in, world::entity one, float step );

}