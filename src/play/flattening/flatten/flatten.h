#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "physics/dynamics/space/space.h"
#include "play/flattening/silhouettes/silhouettes.h"
#include "sdk/lathe/lathe.h"

#define FLATTEN_SYSTEM "lathe_flatten"
#define FLATTEN_STEP ( 1.0 / 60.0 )
#define FLATTEN_REACH 0.05f
#define FLATTEN_CONTACTS 72

namespace play {

	void flatten_add ( world::schedule& plan, const world::type_registry* types = nullptr );

	void flatten_tick ( world::system_context& context );

	world::entity flatten_find ( const world::world& in );

	bool flatten_read ( const world::world& in, world::entity one, lathe::flatten_3d& out );

	void flatten_write ( world::world& in, world::entity one, const lathe::flatten_3d& from );

	bool flatten_turn ( lathe::flatten_3d& settings, int32_t steps );

	float flatten_eased ( const lathe::flatten_3d& settings );

	void flatten_step ( world::world& in, world::entity level, float step, jobs::pool* workers );

	bool flatten_lives_flat ( const world::world& in, world::entity one );

	void flatten_bodies ( const world::world& in, stock::list < world::entity >& out );

	void flatten_leave_out ( const world::world& in, stock::list < world::entity >& owners );

	world::entity flatten_camera ( const world::world& in, world::entity level );

	void flatten_drive ( world::world& in, world::entity level, const lathe::flatten_3d& settings );

	void flatten_place ( world::world& in, world::entity one, const stock::vector3d& position, const stock::quaternion& rotation );

	bool flatten_build ( world::world& in, const lathe::flatten_3d& settings, const flat_shapes& sources, physics::space& space, stock::list < world::entity >& owners, int32_t& bodies, const stock::list < world::moved_transform >* moved = nullptr );

	float flatten_roll ( const stock::quaternion& rotation );

	float flatten_bottom ( const world::world& in, world::entity one, stock::vector2& middle );

	bool flatten_settle ( world::world& in, const flat_view& view, const flat_shapes& sources, world::entity one, bool touching );

	void flatten_write_back ( world::world& in, world::entity one, const physics::body& moved, const flat_view& view, float eased, stock::vector2 before );

	void flatten_hold ( world::world& in, const stock::list < world::entity >& bodies, float eased );

	void flatten_load ( world::world& in, world::entity level, physics::space& into );

	void flatten_save ( world::world& in, world::entity level, const physics::space& from, bool forget );

	bool flatten_space ( world::world& in, physics::space& space, stock::list < world::entity >& owners, const stock::list < world::moved_transform >* moved = nullptr );

	bool flatten_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out );

	double flatten_pivot_depth ( const world::world& in, world::entity one, const lathe::flatten_3d& settings, const flat_view& view );

	bool flatten_lens ( const world::world& in, world::entity camera, float& height );

}