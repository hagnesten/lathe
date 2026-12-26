#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "world/links/transforms/transforms.h"
#include "physics/dynamics/space/space.h"
#include "play/forming/forming.h"
#include "play/sharing/sharing.h"
#include "play/tiling/tiling.h"
#include "sdk/lathe/lathe.h"

#define BODIES_SYSTEM "lathe_physics"
#define BODIES_STEP ( 1.0 / 60.0 )
#define BODIES_ROUND_SIDES 16
#define BODIES_FLAT_DEPTH 0.5f
#define BODIES_SMALLEST 0.001f
#define BODIES_OUTLINE_COSINE 0.9998f
#define BODIES_RING_STEPS 32
#define BODIES_CONTACTS_3D 0
#define BODIES_CONTACTS_2D 1
#define BODIES_JOINTS_3D 2
#define BODIES_JOINTS_2D 3
#define BODIES_ZONES_3D 4
#define BODIES_ZONES_2D 5
#define BODIES_ROPES_3D 6
#define BODIES_ROPES_2D 7
#define BODIES_CLOTHS 8
#define BODIES_LIQUIDS 9
#define BODIES_FRAMES_3D 10
#define BODIES_FRAMES_2D 11
#define BODIES_TILE_KEY 0x8000000000000000ull

namespace play {

	struct bodies_tile_hull {

		const tiling_solid* like = nullptr;
		int32_t hull = 0;

	};

	void bodies_add ( world::schedule& plan, const world::type_registry* types = nullptr );

	void bodies_tick ( world::system_context& context );

	void bodies_settings ( const world::world& in, bool flat, physics::space_settings& out );

	bool bodies_scene_physics ( const world::world& in, lathe::scene_physics& out );

	uint64_t bodies_key ( world::entity one );

	void bodies_gather ( world::world& in, int32_t body_type, int32_t collider_type, stock::list < world::entity >& out );

	bool bodies_solids ( const world::world& in, world::entity one, stock::vector3 scale, physics::space& into, stock::list < physics::shape >& out );

	const char* bodies_model_of ( const world::world& in, world::entity one, const lathe::collider_3d& collider );

	forming_want bodies_wanted ( const world::world& in, world::entity one, const lathe::collider_3d& collider );

	uint64_t bodies_model_hash ( const world::world& in, world::entity one );

	bool bodies_shapes ( const world::world& in, world::entity one, stock::vector3 scale, bool flat, physics::space& into, stock::list < physics::shape >& out );

	void bodies_fit ( const world::world& in, world::entity one, stock::vector3 scale, bool flat, physics::space& into, physics::body_definition& out );

	void bodies_give ( const physics::shape& form, physics::body_definition& out );

	bool bodies_extent ( const world::world& in, world::entity one, stock::vector3 scale, bool flat, physics::bounds& out );

	bool bodies_shape_3d ( const uint8_t* collider, stock::vector3 scale, physics::space& into, physics::shape& out );

	bool bodies_shape_2d ( const uint8_t* collider, stock::vector3 scale, physics::shape& out );

	void bodies_define ( const world::world& in, world::entity one, const world::placed_transform& placed, int32_t body_type, bool flat, physics::body_definition& out );

	void bodies_step ( world::world& in, float step, bool flat, jobs::pool* workers );

	bool bodies_ray ( world::world& in, bool flat, const float* from, const float* direction, float distance, uint32_t layers, world::entity ignore, lathe::hit& out );

	void bodies_tiles ( world::world& in, shared_space& of );

	bool bodies_tile_shape ( const tiling_solid& solid, stock::vector3 scale, physics::space& into, stock::list < bodies_tile_hull >& hulls, physics::shape& out );

	bool bodies_tile_ground ( const tiling_map& map, stock::vector3 scale, physics::space& into, physics::shape& out );

	bool bodies_tile_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out );

	const uint8_t* bodies_saved ( const world::world& in, int32_t slot, int32_t& size );

	void bodies_save ( world::world& in, int32_t slot, const stock::list < uint8_t >& bytes );

	void bodies_into_parent ( const world::world& in, world::entity above, stock::vector3d& position, stock::quaternion& rotation );

	void bodies_put_place ( world::world& in, world::entity one, const stock::vector3d& position, stock::quaternion rotation );

	void bodies_write_back ( world::world& in, world::entity one, const physics::body& moved, bool flat );

	void bodies_post ( world::world& in, const physics::space& from, const stock::list < world::entity >& owners, bool flat );

	bool bodies_shape_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out );

	void bodies_form_lines ( const physics::space& scratch, const physics::shape& form, const physics::pose& body, stock::vector3d origin, stock::list < stock::vector3d >& out );

	bool bodies_collider_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out );

	void bodies_capsule ( const physics::pose& at, float r, float h, bool flat, stock::vector3d origin, stock::list < stock::vector3d >& out );

	void bodies_ring ( const physics::pose& at, stock::vector3 center, float radius, int32_t axis, stock::vector3d origin, stock::list < stock::vector3d >& out );

	void bodies_segment ( const physics::pose& at, stock::vector3 from, stock::vector3 to, stock::vector3d origin, stock::list < stock::vector3d >& out );

}