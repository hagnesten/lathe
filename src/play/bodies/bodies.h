#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "world/links/transforms/transforms.h"
#include "physics/dynamics/space/space.h"
#include "sdk/lathe/lathe.h"

#define BODIES_SYSTEM "lathe_physics"
#define BODIES_STEP ( 1.0 / 60.0 )
#define BODIES_ROUND_SIDES 16
#define BODIES_FLAT_DEPTH 0.5f
#define BODIES_SMALLEST 0.001f
#define BODIES_RING_STEPS 32
#define BODIES_CONTACTS_3D 0
#define BODIES_CONTACTS_2D 1
#define BODIES_TILE_KEY 0x8000000000000000ull

namespace play {

	void bodies_add ( world::schedule& plan, const world::type_registry* types = nullptr );

	void bodies_tick ( world::system_context& context );

	void bodies_settings ( const world::world& in, bool flat, physics::space_settings& out );

	uint64_t bodies_key ( world::entity one );

	void bodies_gather ( world::world& in, int32_t body_type, int32_t collider_type, stock::list < world::entity >& out );

	bool bodies_shape_3d ( const uint8_t* collider, stock::vector3 scale, physics::space& into, physics::shape& out );

	bool bodies_shape_2d ( const uint8_t* collider, stock::vector3 scale, physics::shape& out );

	void bodies_define ( const world::world& in, world::entity one, int32_t body_type, bool flat, physics::body_definition& out );

	void bodies_step ( world::world& in, float step, bool flat );

	bool bodies_build ( world::world& in, bool flat, physics::space& space, stock::list < world::entity >& owners, stock::list < uint8_t >& resting );

	bool bodies_ray ( world::world& in, bool flat, const float* from, const float* direction, float distance, uint32_t layers, world::entity ignore, lathe::hit& out );

	void bodies_tiles ( world::world& in, physics::space& space, stock::list < world::entity >& owners, stock::list < uint8_t >& resting );

	bool bodies_tile_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out );

	void bodies_load ( world::world& in, int32_t slot, physics::space& into );

	void bodies_save ( world::world& in, int32_t slot, const physics::space& from );

	void bodies_write_back ( world::world& in, world::entity one, const physics::body& moved, bool flat );

	void bodies_post ( world::world& in, const physics::space& from, const stock::list < world::entity >& owners, bool flat );

	bool bodies_collider_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out );

	void bodies_ring ( const physics::pose& at, stock::vector3 center, float radius, int32_t axis, stock::vector3d origin, stock::list < stock::vector3d >& out );

	void bodies_segment ( const physics::pose& at, stock::vector3 from, stock::vector3 to, stock::vector3d origin, stock::list < stock::vector3d >& out );

}