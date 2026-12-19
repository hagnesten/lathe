#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "play/flattening/silhouettes/silhouettes.h"
#include "sdk/lathe/lathe.h"

#define HANDOVER_SYSTEM "lathe_handover"

namespace play {

	void handover_add ( world::schedule& plan, const world::type_registry* types = nullptr );

	void handover_tick ( world::system_context& context );

	void handover_all ( world::world& in );

	bool handover_read ( const world::world& in, world::entity one, lathe::handover_2d& out );

	void handover_write ( world::world& in, world::entity one, const lathe::handover_2d& from );

	bool handover_free ( const world::world& in, world::entity one );

	void handover_leave_out ( const world::world& in, stock::list < world::entity >& owners, bool flat );

	stock::vector3 handover_across ( stock::vector3 normal );

	void handover_leave ( world::world& in, world::entity one, lathe::handover_2d& state, bool viewed, const flat_view& view );

	bool handover_return ( world::world& in, world::entity one, lathe::handover_2d& state, bool viewed, const flat_view& view );

	void handover_solid ( const world::world& in, world::entity one, lathe::collider_3d& out );

	void handover_body ( const world::world& in, world::entity one, stock::vector3 velocity, stock::vector3 spin, lathe::rigid_body_3d& out );

	bool handover_plane ( const world::world& in, world::entity one, stock::vector3& normal, bool& spin );

}