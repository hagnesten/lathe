#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "stock/math/quaternions/quaternions.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "world/links/transforms/transforms.h"
#include "navigation/building/sources/sources.h"
#include "navigation/meshes/mesh/mesh.h"
#include "navigation/finding/paths/paths.h"
#include "navigation/finding/routes/routes.h"
#include "navigation/building/tiles/tiles.h"
#include "sdk/lathe/lathe.h"

#define NAVIGATING_SYSTEM "lathe_navigation"
#define NAVIGATING_STEP ( 1.0 / 60.0 )
#define NAVIGATING_REACH 4.0f
#define NAVIGATING_CLOSE 0.01f
#define NAVIGATING_TURN_LEAST 0.05f
#define NAVIGATING_JUMP_NEAR 0.02f
#define NAVIGATING_FALL 19.62f
#define NAVIGATING_RINGS_MOST 16
#define NAVIGATING_TOWARD_TRIES 8
#define NAVIGATING_TOWARD_REACH 1000.0f
#define NAVIGATING_CLIMB_PACE 0.5f
#define NAVIGATING_PLAN_AGAIN 0xFFFFFFFEu
#define NAVIGATING_AREA_FIRST 2
#define NAVIGATING_CROWD_SLACK 0.05f
#define NAVIGATING_SIDESTEP 0.25f
#define NAVIGATING_AHEAD_MOST 5.0f
#define NAVIGATING_AHEAD_PACE 0.6f
#define NAVIGATING_SIZE_SLACK 0.001f
#define NAVIGATING_APART 0.0001f
#define NAVIGATING_PATH_MOST 4096
#define NAVIGATING_SOLID_COLLIDER 1u
#define NAVIGATING_SOLID_MESH 2u
#define NAVIGATING_MARK_BYTES 17

namespace play {

	struct navigating_inputs {

		stock::list < world::entity > solids;
		stock::list < world::entity > areas;
		stock::list < world::entity > links;
		lathe::nav_leaps_3d leaps;
		bool leaping = false;
		navigation::leap_set found;

	};

	struct navigating_area {

		float cost = 1.0f;
		uint8_t kind = 0;

	};

	struct navigating_mesh {

		world::entity one;
		navigation::mesh_view view;
		bool usable = false;
		bool rebuilt = false;
		float around = 0.0f;

	};

	struct navigating_walker {

		world::entity one;
		lathe::nav_agent_3d agent;
		stock::vector3 at;
		stock::vector3 began;
		int32_t mesh = -1;
		int32_t polygon = -1;
		float costs [ SOURCES_AREAS ] = { };
		bool priced = false;
		uint32_t leaping = 0;
		const uint8_t* stored = nullptr;
		int32_t stored_count = 0;
		stock::list < stock::vector3 > path;
		bool path_changed = false;
		bool placed = false;
		stock::vector3 push;
		float crowd = 0.0f;
		bool queued = false;

	};

	void navigating_add ( world::schedule& plan, const world::type_registry* types = nullptr );

	void navigating_tick ( world::system_context& context );

	void navigating_step ( world::world& in, float step );

	uint64_t navigating_key ( const world::world& in, world::entity one );

	void navigating_sorted ( world::world& in, int32_t type, stock::list < world::entity >& out );

	bool navigating_read_mesh ( const world::world& in, world::entity one, lathe::nav_mesh_3d& out );

	void navigating_settings ( const lathe::nav_mesh_3d& from, navigation::mesh_settings& out );

	bool navigating_still ( const world::world& in, world::entity one );

	bool navigating_counted ( const world::world& in, const lathe::nav_mesh_3d& desc, world::entity one );

	bool navigating_wanted ( const world::world& in, world::entity mesh, const lathe::nav_mesh_3d& desc, world::entity one );

	uint64_t navigating_hash_place ( const world::world& in, world::entity one, uint64_t hash );

	uint64_t navigating_gather ( world::world& in, world::entity mesh, const lathe::nav_mesh_3d& desc, navigating_inputs& out );

	uint8_t navigating_area_of ( const stock::list < navigating_area >& areas, float cost, bool blocked, uint8_t kind );

	bool navigating_costs ( const world::world& in, world::entity one, const navigation::mesh_view& view, float* out );

	const float* navigating_table ( const navigating_walker& walker );

	void navigating_sources ( const world::world& in, navigating_inputs& inputs, navigation::source_set& out, float* costs, uint8_t* kinds );

	bool navigating_around ( world::world& in, world::entity mesh, const lathe::nav_mesh_3d& desc, const navigation::mesh_settings& settings, const navigation::mesh_view* now, stock::list < navigation::tile_place >& out );

	int64_t navigating_tile ( double at, float width );

	bool navigating_toward ( const navigation::mesh_view& view, navigation::route_search& search, const navigating_walker& walker, float around, navigation::path_result& out );

	bool navigating_build ( world::world& in, world::entity mesh, bool fresh );

	bool navigating_view ( const world::world& in, world::entity mesh, navigation::mesh_view& out );

	void navigating_agents ( world::world& in, float step, const stock::list < navigating_mesh >& meshes );

	bool navigating_fits ( const lathe::nav_agent_3d& agent, const navigation::mesh_settings& tried, const navigation::mesh_settings* best );

	int32_t navigating_mesh_of ( const lathe::nav_agent_3d& agent, const stock::list < navigating_mesh >& meshes );

	stock::vector3 navigating_corner ( const navigating_walker& walker, int32_t index );

	int32_t navigating_corners ( const navigating_walker& walker );

	bool navigating_place_on ( const navigation::mesh_view& view, navigating_walker& walker );

	void navigating_plan ( const navigation::mesh_view& view, navigation::route_search& search, navigating_walker& walker, float around = 0.0f );

	bool navigating_onward ( const navigation::mesh_view& view, const navigating_walker& walker );

	int32_t navigating_jump ( const navigation::mesh_view& view, stock::vector3 from, stock::vector3 to );

	bool navigating_leap ( uint32_t way, stock::vector3 from, stock::vector3 to, float step, stock::vector3& at, float& budget );

	void navigating_leaps ( const lathe::nav_leaps_3d& from, const stock::list < navigating_area >& areas, navigation::leap_set& out );

	float navigating_left ( const navigating_walker& walker );

	void navigating_walk ( const navigation::mesh_view& view, navigating_walker& walker, float step );

	void navigating_brake ( const navigation::mesh_view& view, navigating_walker& walker, float step );

	void navigating_separate ( const stock::list < navigating_mesh >& meshes, stock::list < navigating_walker >& walkers );

	void navigating_ahead ( const stock::list < navigating_mesh >& meshes, stock::list < navigating_walker >& walkers, float step );

	void navigating_dodge ( navigating_walker& walker, const navigating_walker& other, float step );

	stock::vector3 navigating_right ( lathe::vector3 velocity );

	void navigating_settle ( const navigation::mesh_view& view, navigating_walker& walker );

	void navigating_write ( world::world& in, navigating_walker& walker );

	void navigating_place ( world::world& in, world::entity one, stock::vector3d at, const stock::quaternion* turn );

	bool navigating_path ( const world::world& in, world::entity agent, stock::list < stock::vector3 >& out );

}