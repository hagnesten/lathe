#include "tests/navigating_tests/navigating_tests.h"
#include "tests/navigation_tests/navigation_tests.h"
#include "tests/scene_tests/scene_tests.h"
#include "play/navigating/navigating.h"
#include "workshop/wayfinding/wayfinding.h"
#include "workshop/journal/journal.h"
#include "world/scenes/scenes.h"
#include "world/lines/lines.h"
#include "play/drawing/drawing.h"
#include "world/resources/resources.h"
#include "world/store/store.h"
#include "world/snapshots/snapshots.h"
#include "world/links/hierarchy/hierarchy.h"
#include "navigation/meshes/queries/queries.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/strings/writer/writer.h"
#include "os/time/clock/clock.h"
#include "os/process/console/console.h"

void tests::navigating_bench_start ( navigating_bench& bench ) {

	const double step [ 2 ] = { 1.0 / 60.0, 0.0 };

	world::world_start ( bench.game );
	bench.plan = world::schedule ( );
	play::navigating_add ( bench.plan, &bench.game.types );
	world::schedule_build ( bench.plan );
	stock::bytes_copy ( world::resource_add ( bench.game, bench.game.types.tick ), step, 16 );

}

world::entity tests::navigating_box ( world::world& game, double x, double y, double z, float width, float height, float depth ) {

	world::entity one = world::world_create ( game );
	const double at [ 3 ] = { x, y, z };
	const float size [ 3 ] = { width, height, depth };
	lathe::collider_3d collider;

	stock::bytes_copy ( world::world_add ( game, one, game.types.position ), at, 24 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.scale ), size, 12 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.collider_3d ), &collider, sizeof ( collider ) );

	return one;

}

world::entity tests::navigating_mesh ( world::world& game ) {

	world::entity one = world::world_create ( game );
	lathe::nav_mesh_3d made;

	stock::bytes_copy ( world::world_add ( game, one, game.types.nav_mesh_3d ), &made, sizeof ( made ) );

	return one;

}

world::entity tests::navigating_walker ( world::world& game, double x, double z, float to_x, float to_z ) {

	world::entity one = world::world_create ( game );
	const double at [ 3 ] = { x, 0.0, z };
	lathe::nav_agent_3d agent;

	agent.target = { to_x, 0.0f, to_z };
	agent.going = true;
	stock::bytes_copy ( world::world_add ( game, one, game.types.position ), at, 24 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.nav_agent_3d ), &agent, sizeof ( agent ) );

	return one;

}

void tests::navigating_run ( navigating_bench& bench, int32_t ticks ) {

	for ( int32_t i = 0; i < ticks; i++ )
		world::schedule_tick ( bench.plan, bench.game, nullptr );

}

stock::vector3d tests::navigating_where ( const world::world& game, world::entity one ) {

	return play::drawing_place ( game, one ).position;

}

lathe::nav_agent_3d tests::navigating_agent ( const world::world& game, world::entity one ) {

	lathe::nav_agent_3d read;
	const uint8_t* cell = world::world_read ( game, one, game.types.nav_agent_3d );

	if ( cell )
		stock::bytes_copy ( &read, cell, sizeof ( read ) );

	return read;

}

lathe::nav_mesh_3d tests::navigating_baked ( const world::world& game, world::entity one ) {

	lathe::nav_mesh_3d read;

	play::navigating_read_mesh ( game, one, read );

	return read;

}

uint64_t tests::navigating_mesh_hash ( const world::world& game, world::entity one ) {

	lathe::nav_mesh_3d read = navigating_baked ( game, one );
	world::store_handle handle;

	stock::bytes_copy ( &handle, &read.baked, 8 );

	const uint8_t* bytes = world::store_bytes ( game.data, handle );

	return bytes ? stock::hash_bytes ( bytes, world::store_size ( game.data, handle ) ) : 0;

}

uint64_t tests::navigating_hash ( const world::world& game ) {

	uint64_t hash = 0;

	for ( int32_t index = 0; index < game.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( game.entities, static_cast < uint32_t > ( index ) );

		if ( !one.valid ( ) )
			continue;

		const int32_t kinds [ 2 ] = { game.types.position, game.types.rotation };

		for ( int32_t kind : kinds ) {

			const world::type_record* record = world::types_at ( game.types, kind );
			const uint8_t* cell = world::world_read ( game, one, kind );

			if ( record && cell )
				hash = stock::hash_bytes ( cell, record->size, hash );

		}

		if ( world::world_has ( game, one, game.types.nav_agent_3d ) ) {

			stock::list < stock::vector3 > path;

			const uint8_t* cell = world::world_read ( game, one, game.types.nav_agent_3d );

			hash = stock::hash_bytes ( cell, __builtin_offsetof ( lathe::nav_agent_3d, face ) + 1, hash );
			hash = stock::hash_bytes ( cell + __builtin_offsetof ( lathe::nav_agent_3d, speed ), __builtin_offsetof ( lathe::nav_agent_3d, mesh ) - __builtin_offsetof ( lathe::nav_agent_3d, speed ), hash );
			play::navigating_path ( game, one, path );
			hash = stock::hash_bytes ( path.data ( ), static_cast < int64_t > ( path.count ( ) ) * 12, hash );

		}

		if ( world::world_has ( game, one, game.types.nav_mesh_3d ) ) {

			uint64_t baked = navigating_mesh_hash ( game, one );

			hash = stock::hash_bytes ( &baked, 8, hash );

		}

	}

	return hash;

}

void tests::navigating_scene ( navigating_bench& bench, int32_t walkers ) {

	world::world& game = bench.game;

	navigating_bench_start ( bench );
	navigating_box ( game, 0.0, -0.5, 0.0, 30.0f, 1.0f, 30.0f );
	navigating_box ( game, -4.0, 1.0, -4.0, 2.0f, 2.0f, 6.0f );
	navigating_box ( game, 5.0, 1.0, 3.0, 6.0f, 2.0f, 1.0f );
	navigating_box ( game, 0.0, 1.0, 8.0, 1.5f, 2.0f, 1.5f );
	navigating_box ( game, 9.0, 0.5, -9.0, 6.0f, 1.0f, 6.0f );

	world::entity ramp = navigating_box ( game, 4.0, 0.2, -9.0, 4.0f, 0.2f, 3.0f );
	stock::quaternion tilt = stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, 0.26f );
	world::entity area = world::world_create ( game );
	world::entity link = world::world_create ( game );
	const double area_at [ 3 ] = { -9.0, 0.0, 6.0 };
	const double link_at [ 3 ] = { -12.0, 0.0, -12.0 };
	lathe::nav_area_3d costly;
	lathe::nav_link_3d jump;

	stock::bytes_copy ( world::world_add ( game, ramp, game.types.rotation ), &tilt, 16 );
	costly.size = { 4.0f, 2.0f, 4.0f };
	costly.cost = 5.0f;
	stock::bytes_copy ( world::world_add ( game, area, game.types.position ), area_at, 24 );
	stock::bytes_copy ( world::world_add ( game, area, game.types.nav_area_3d ), &costly, sizeof ( costly ) );
	jump.end = { 3.0f, 0.0f, 0.0f };
	stock::bytes_copy ( world::world_add ( game, link, game.types.position ), link_at, 24 );
	stock::bytes_copy ( world::world_add ( game, link, game.types.nav_link_3d ), &jump, sizeof ( jump ) );
	navigating_mesh ( game );

	for ( int32_t i = 0; i < walkers; i++ ) {

		float side = static_cast < float > ( i % 4 ) * 6.0f - 9.0f;
		float row = static_cast < float > ( i / 4 ) * 1.2f;
		bool west = i % 2 == 0;

		navigating_walker ( game, west ? -12.0 : 12.0, side + row, west ? 12.0f : -12.0f, -side + row );

	}

}

void tests::navigating_types_match_the_sdk ( check& report ) {

	world::world game;

	world::world_start ( game );

	lathe::nav_mesh_3d mesh;
	lathe::nav_agent_3d agent;
	lathe::nav_area_3d area;
	lathe::nav_link_3d link;
	const int32_t types [ 4 ] = { game.types.nav_mesh_3d, game.types.nav_agent_3d, game.types.nav_area_3d, game.types.nav_link_3d };
	const void* looks [ 4 ] = { &mesh, &agent, &area, &link };
	const int32_t sizes [ 4 ] = { sizeof ( mesh ), sizeof ( agent ), sizeof ( area ), sizeof ( link ) };
	const int32_t used [ 4 ] = { sizeof ( mesh ), __builtin_offsetof ( lathe::nav_agent_3d, face ) + 1, __builtin_offsetof ( lathe::nav_area_3d, blocked ) + 1, __builtin_offsetof ( lathe::nav_link_3d, both_ways ) + 1 };
	bool sized = true;
	bool defaulted = true;

	for ( int32_t t = 0; t < 4; t++ ) {

		const world::type_record* record = world::types_at ( game.types, types [ t ] );

		sized = sized && record && record->size == sizes [ t ] && record->role == world::type_role::COMPONENT && record->clock == world::type_clock::TICK;
		defaulted = defaulted && record && stock::bytes_equal ( record->defaults.data ( ), looks [ t ], used [ t ] );

	}

	const world::type_record* agents = world::types_at ( game.types, game.types.nav_agent_3d );

	defaulted = defaulted && agents && stock::bytes_equal ( agents->defaults.data ( ) + 16, &agent.speed, __builtin_offsetof ( lathe::nav_agent_3d, velocity ) - 16 );
	report.expect ( sized, "navigation meshes, agents, areas and links are components with the SDK's layout" );
	report.expect ( defaulted, "and the SDK's defaults: a 0.4 meter agent two meters tall, walking at 3.5 meters a second" );
	report.expect ( __builtin_offsetof ( lathe::nav_mesh_3d, built ) == 32 && __builtin_offsetof ( lathe::nav_mesh_3d, baked ) == 40 && __builtin_offsetof ( lathe::nav_agent_3d, state ) == 40 && __builtin_offsetof ( lathe::nav_agent_3d, mesh ) == 72 && __builtin_offsetof ( lathe::nav_agent_3d, path ) == 80, "with every field where the engine reads it" );
	report.expect ( agents && agents->holds_handles && world::types_at ( game.types, game.types.nav_mesh_3d )->holds_handles, "the baked mesh and an agent's path are kept in the world's store, so they snapshot with it" );

}

void tests::navigating_mesh_builds_from_static_solids ( check& report ) {

	navigating_bench bench;
	world::world& game = bench.game;
	lathe::rigid_body_3d body;
	lathe::nav_agent_3d idle;
	lathe::mesh_3d pillar;

	navigating_bench_start ( bench );
	navigating_box ( game, 0.0, -0.5, 0.0, 20.0f, 1.0f, 20.0f );
	navigating_box ( game, 0.0, 1.0, 0.0, 2.0f, 2.0f, 2.0f );

	world::entity solid = world::world_create ( game );
	world::entity crate = navigating_box ( game, -5.0, 0.5, -5.0, 1.0f, 1.0f, 1.0f );
	world::entity walker = navigating_box ( game, 5.0, 0.5, -5.0, 1.0f, 1.0f, 1.0f );
	world::entity sensor = navigating_box ( game, -5.0, 0.5, 5.0, 1.0f, 1.0f, 1.0f );
	const double pillar_at [ 3 ] = { 5.0, 0.5, 5.0 };
	const float pillar_size [ 3 ] = { 1.2f, 1.0f, 1.2f };

	stock::bytes_copy ( world::world_add ( game, solid, game.types.position ), pillar_at, 24 );
	stock::bytes_copy ( world::world_add ( game, solid, game.types.scale ), pillar_size, 12 );
	stock::bytes_copy ( world::world_add ( game, solid, game.types.mesh_3d ), &pillar, sizeof ( pillar ) );
	stock::bytes_copy ( world::world_add ( game, crate, game.types.rigid_body_3d ), &body, sizeof ( body ) );
	stock::bytes_copy ( world::world_add ( game, walker, game.types.nav_agent_3d ), &idle, sizeof ( idle ) );
	world::world_write ( game, sensor, game.types.collider_3d ) [ 48 ] = 1;

	world::entity mesh = navigating_mesh ( game );
	int32_t system = world::schedule_find ( bench.plan, NAVIGATING_SYSTEM );

	report.expect ( system >= 0 && bench.plan.systems [ system ].when == world::phase::TICK && bench.plan.systems [ system ].writes.has ( game.types.position ) && bench.plan.systems [ system ].writes.has ( game.types.nav_mesh_3d ) && bench.plan.systems [ system ].reads.has ( game.types.collider_3d ), "navigation is one engine system on the tick that says what it reads and writes" );
	navigating_run ( bench, 1 );

	navigation::mesh_view view;
	float height = 0.0f;

	if ( !report.expect ( play::navigating_view ( game, mesh, view ) && view.polygon_count > 0 && navigating_baked ( game, mesh ).built != 0, "the first tick bakes the scene into the nav_mesh_3d, read in place from its buffer" ) )
		return;

	report.expect ( navigation_on ( view, 3.0f, 0.0f, 3.0f, height ) && stock::abs ( height ) < 0.06f && !navigation_on ( view, 0.0f, 0.0f, 0.0f, height ), "the ground is walkable and a static collider on it is not" );
	report.expect ( !navigation_on ( view, 5.0f, 0.0f, 5.0f, height ), "a mesh_3d solid with no collider and no body stands in the way too" );
	report.expect ( navigation_on ( view, -5.0f, 0.0f, -5.0f, height ) && navigation_on ( view, 5.0f, 0.0f, -5.0f, height ) && navigation_on ( view, -5.0f, 0.0f, 5.0f, height ), "but a dynamic body, an agent and a sensor do not" );
	report.expect ( navigation_on ( view, 0.0f, 2.0f, 0.0f, height ) && stock::abs ( height - 2.0f ) < 0.06f, "and the top of the static box is walkable at its height" );

}

void tests::navigating_mesh_rebuilds_only_when_the_scene_changes ( check& report ) {

	navigating_bench bench;
	navigating_bench moved;
	world::world& game = bench.game;

	navigating_bench_start ( bench );
	navigating_bench_start ( moved );
	navigating_box ( game, 0.0, -0.5, 0.0, 40.0f, 1.0f, 40.0f );
	navigating_box ( moved.game, 0.0, -0.5, 0.0, 40.0f, 1.0f, 40.0f );

	world::entity crate = navigating_box ( game, 3.0, 1.0, 3.0, 2.0f, 2.0f, 2.0f );

	navigating_box ( moved.game, 3.0, 1.0, 9.0, 2.0f, 2.0f, 2.0f );

	world::entity mesh = navigating_mesh ( game );

	navigating_mesh ( moved.game );
	navigating_run ( bench, 1 );

	uint64_t built = navigating_baked ( game, mesh ).built;
	uint64_t bytes = navigating_mesh_hash ( game, mesh );

	navigating_run ( bench, 10 );
	report.expect ( navigating_baked ( game, mesh ).built == built && navigating_mesh_hash ( game, mesh ) == bytes, "nothing is built again while the scene stands still" );

	const double away [ 3 ] = { 3.0, 1.0, 9.0 };

	stock::bytes_copy ( world::world_write ( game, crate, game.types.position ), away, 24 );
	navigating_run ( bench, 1 );
	navigating_run ( moved, 1 );

	navigation::mesh_view view;
	float height = 0.0f;
	bool rebuilt = navigating_baked ( game, mesh ).built != built && navigating_mesh_hash ( game, mesh ) != bytes;

	play::navigating_view ( game, mesh, view );
	report.expect ( rebuilt && navigation_on ( view, 3.0f, 0.0f, 3.0f, height ) && !navigation_on ( view, 3.0f, 0.0f, 9.0f, height ), "moving a collider builds the mesh again on the next tick, open where it stood and closed where it went" );

	stock::list < world::entity > meshes;

	play::navigating_sorted ( moved.game, moved.game.types.nav_mesh_3d, meshes );
	report.expect ( meshes.count ( ) == 1 && navigating_mesh_hash ( game, mesh ) == navigating_mesh_hash ( moved.game, meshes [ 0 ] ), "rebuilding only the touched tiles gives the same bytes as baking the moved scene from nothing" );

	float radius = 1.0f;
	bool near_before = navigation_on ( view, 3.0f, 0.0f, 7.3f, height );

	stock::bytes_copy ( world::world_write ( game, mesh, game.types.nav_mesh_3d ), &radius, 4 );
	navigating_run ( bench, 1 );
	play::navigating_view ( game, mesh, view );
	report.expect ( view.settings.agent_radius == 1.0f && near_before && !navigation_on ( view, 3.0f, 0.0f, 7.3f, height ), "and a wider agent radius builds it again, keeping a wider berth" );

}

void tests::navigating_agents_reach_their_targets_and_stop ( check& report ) {

	navigating_bench bench;
	world::world& game = bench.game;

	navigating_bench_start ( bench );
	navigating_box ( game, 0.0, -0.5, 0.0, 20.0f, 1.0f, 20.0f );
	navigating_box ( game, 0.0, 1.0, 0.0, 1.0f, 2.0f, 10.0f );
	navigating_mesh ( game );

	world::entity walker = navigating_walker ( game, -5.0, 0.0, 5.0f, 0.0f );
	bool clear = true;
	bool turned = false;
	float fastest = 0.0f;
	int32_t ticks = 0;

	for ( ; ticks < 900 && navigating_agent ( game, walker ).state != lathe::NAV_AGENT_ARRIVED; ticks++ ) {

		navigating_run ( bench, 1 );

		stock::vector3d at = navigating_where ( game, walker );
		lathe::nav_agent_3d agent = navigating_agent ( game, walker );

		clear = clear && !( stock::abs ( at.x ) < 0.5 + 0.15 && stock::abs ( at.z ) < 5.0 + 0.15 );
		fastest = stock::max ( fastest, stock::sqrt ( agent.velocity.x * agent.velocity.x + agent.velocity.z * agent.velocity.z ) );
		turned = turned || world::world_has ( game, walker, game.types.rotation );

	}

	lathe::nav_agent_3d agent = navigating_agent ( game, walker );
	stock::vector3d at = navigating_where ( game, walker );
	double gap = stock::sqrt ( ( at.x - 5.0 ) * ( at.x - 5.0 ) + at.z * at.z );
	stock::writer line;

	line.add ( "an agent walks around a wall to its target and arrives, after " ).number ( ticks ).add ( " ticks, " ).real ( gap ).add ( " meters short" );
	report.expect ( agent.state == lathe::NAV_AGENT_ARRIVED && gap <= agent.stopping + 0.02 && stock::abs ( at.y ) < 0.06, line.get ( ) );
	report.expect ( ticks > 200 && ticks < 400 && clear, "going around the wall's end, never through it, in about the time its path takes at its speed" );
	report.expect ( fastest <= agent.speed + 0.001f && fastest > agent.speed * 0.95f && turned, "no faster than its speed, and turned to face the way it walks" );

	navigating_run ( bench, 60 );
	report.expect ( navigating_where ( game, walker ) == at && navigating_agent ( game, walker ).velocity.x == 0.0f, "once there it stays, still" );

	stock::list < stock::vector3 > path;

	report.expect ( play::navigating_path ( game, walker, path ) && path.count ( ) >= 3 && stock::abs ( path.back ( ).x - 5.0f ) < 0.01f, "its path is kept in the component, from where it began past the wall's corner to the target" );

	lathe::nav_agent_3d sent = navigating_agent ( game, walker );

	sent.target = { -5.0f, 0.0f, 20.0f };
	stock::bytes_copy ( world::world_write ( game, walker, game.types.nav_agent_3d ), &sent, sizeof ( sent ) );
	navigating_run ( bench, 1 );
	report.expect ( navigating_agent ( game, walker ).state == lathe::NAV_AGENT_BLOCKED, "a target off the mesh and out of reach leaves it blocked" );

	sent.target = { -5.0f, 0.0f, -3.0f };
	stock::bytes_copy ( world::world_write ( game, walker, game.types.nav_agent_3d ), &sent, sizeof ( sent ) );
	navigating_run ( bench, 30 );
	report.expect ( navigating_agent ( game, walker ).state == lathe::NAV_AGENT_MOVING, "a new target sets it moving again" );

	sent = navigating_agent ( game, walker );
	sent.going = false;
	stock::bytes_copy ( world::world_write ( game, walker, game.types.nav_agent_3d ), &sent, sizeof ( sent ) );
	navigating_run ( bench, 60 );

	stock::vector3d stopped = navigating_where ( game, walker );

	navigating_run ( bench, 10 );
	report.expect ( navigating_agent ( game, walker ).state == lathe::NAV_AGENT_IDLE && navigating_where ( game, walker ) == stopped, "and clearing going slows it to a stop where it is, idle" );

}

void tests::navigating_agents_climb_a_ramp_onto_a_platform ( check& report ) {

	navigating_bench bench;
	world::world& game = bench.game;
	const stock::quaternion tilt = { 0.0f, 0.0f, -0.12218f, 0.99251f };

	navigating_bench_start ( bench );
	navigating_box ( game, 0.0, -0.5, 0.0, 30.0f, 1.0f, 30.0f );
	navigating_box ( game, -7.0, 0.5, 0.0, 6.0f, 1.0f, 6.0f );

	world::entity ramp = navigating_box ( game, -2.0243, 0.403, 0.0, 4.1231f, 0.2f, 3.0f );

	stock::bytes_copy ( world::world_add ( game, ramp, game.types.rotation ), &tilt, 16 );
	navigating_mesh ( game );

	world::entity walker = navigating_walker ( game, 6.0, 0.0, -7.0f, 0.0f );
	lathe::nav_agent_3d sent = navigating_agent ( game, walker );
	bool climbing = false;
	bool smooth = true;
	double last = 0.0;

	sent.target = { -7.0f, 1.0f, 0.0f };
	stock::bytes_copy ( world::world_write ( game, walker, game.types.nav_agent_3d ), &sent, sizeof ( sent ) );

	for ( int32_t tick = 0; tick < 600 && navigating_agent ( game, walker ).state != lathe::NAV_AGENT_ARRIVED; tick++ ) {

		navigating_run ( bench, 1 );

		stock::vector3d at = navigating_where ( game, walker );

		climbing = climbing || ( at.x > -3.5 && at.x < -0.5 && at.y > 0.2 && at.y < 0.8 );
		smooth = smooth && stock::abs ( at.y - last ) < 0.1;
		last = at.y;

	}

	stock::vector3d at = navigating_where ( game, walker );
	stock::writer line;

	line.add ( "an agent sent onto a platform walks up the ramp and stands on top of it, at " ).real ( at.x ).letter ( ' ' ).real ( at.y ).letter ( ' ' ).real ( at.z );
	report.expect ( navigating_agent ( game, walker ).state == lathe::NAV_AGENT_ARRIVED && stock::abs ( at.x + 7.0 ) < 0.15 && stock::abs ( at.y - 1.0 ) < 0.08, line.get ( ) );
	report.expect ( climbing && smooth, "rising with the ramp on the way, never jumping up or down" );

}

void tests::navigating_agents_keep_apart ( check& report ) {

	navigating_bench bench;
	world::world& game = bench.game;
	stock::list < world::entity > walkers;

	navigating_bench_start ( bench );
	navigating_box ( game, 0.0, -0.5, 0.0, 30.0f, 1.0f, 30.0f );
	navigating_mesh ( game );

	for ( int32_t i = 0; i < 5; i++ ) {

		walkers.push ( navigating_walker ( game, -8.0, i * 1.0 - 2.0, 8.0f, static_cast < float > ( i ) - 2.0f ) );
		walkers.push ( navigating_walker ( game, 8.0, i * 1.0 - 1.5, -8.0f, static_cast < float > ( i ) - 1.5f ) );

	}

	float closest = 100.0f;

	for ( int32_t tick = 0; tick < 900; tick++ ) {

		navigating_run ( bench, 1 );

		if ( tick < 30 )
			continue;

		for ( int32_t a = 0; a < walkers.count ( ); a++ ) {

			for ( int32_t b = a + 1; b < walkers.count ( ); b++ ) {

				stock::vector3d one = navigating_where ( game, walkers [ a ] );
				stock::vector3d two = navigating_where ( game, walkers [ b ] );

				closest = stock::min ( closest, static_cast < float > ( stock::sqrt ( ( one.x - two.x ) * ( one.x - two.x ) + ( one.z - two.z ) * ( one.z - two.z ) ) ) );

			}

		}

	}

	int32_t arrived = 0;

	for ( world::entity one : walkers )
		if ( navigating_agent ( game, one ).state == lathe::NAV_AGENT_ARRIVED )
			arrived++;

	stock::writer line;

	line.add ( "ten agents crossing a floor in two lines pass through each other's line without overlapping, the closest two 0.8 meters apart less a little: " ).real ( closest );
	report.expect ( closest > 0.55f, line.get ( ) );
	report.expect ( arrived == 10, "and every one of them arrives" );

	navigating_bench crowd;
	stock::list < world::entity > queue;

	navigating_bench_start ( crowd );
	navigating_box ( crowd.game, 0.0, -0.5, 0.0, 30.0f, 1.0f, 30.0f );
	navigating_mesh ( crowd.game );

	for ( int32_t i = 0; i < 4; i++ )
		queue.push ( navigating_walker ( crowd.game, -8.0, i * 1.5 - 2.25, 6.0f, 0.0f ) );

	navigating_run ( crowd, 600 );
	arrived = 0;

	for ( world::entity one : queue )
		if ( navigating_agent ( crowd.game, one ).state == lathe::NAV_AGENT_ARRIVED )
			arrived++;

	report.expect ( arrived == 4, "four agents sent to one spot all settle around it, arrived, instead of pushing at each other for ever" );

}

void tests::navigating_areas_and_links_steer_agents ( check& report ) {

	navigating_bench costly;
	world::world& game = costly.game;

	navigating_bench_start ( costly );
	navigating_box ( game, 0.0, -0.5, 0.0, 20.0f, 1.0f, 20.0f );

	world::entity area = world::world_create ( game );
	const double area_at [ 3 ] = { 0.0, 0.0, -2.0 };
	lathe::nav_area_3d mud;

	mud.size = { 2.0f, 2.0f, 16.0f };
	mud.cost = 10.0f;
	stock::bytes_copy ( world::world_add ( game, area, game.types.position ), area_at, 24 );
	stock::bytes_copy ( world::world_add ( game, area, game.types.nav_area_3d ), &mud, sizeof ( mud ) );
	navigating_mesh ( game );

	world::entity walker = navigating_walker ( game, -5.0, 0.0, 5.0f, 0.0f );
	stock::list < stock::vector3 > path;
	float widest = 0.0f;

	navigating_run ( costly, 1 );
	play::navigating_path ( game, walker, path );

	for ( const stock::vector3& corner : path )
		widest = stock::max ( widest, corner.z );

	report.expect ( path.count ( ) >= 3 && widest > 5.5f, "a path goes around an area that costs ten times as much to cross" );

	mud.blocked = true;
	mud.size = { 2.0f, 2.0f, 30.0f };
	stock::bytes_copy ( world::world_write ( game, area, game.types.nav_area_3d ), &mud, sizeof ( mud ) );
	navigating_run ( costly, 1 );
	report.expect ( navigating_agent ( game, walker ).state == lathe::NAV_AGENT_BLOCKED, "and a blocked area right across the floor leaves no way through" );

	navigating_bench gap;
	world::world& split = gap.game;

	navigating_bench_start ( gap );
	navigating_box ( split, -5.5, -0.5, 0.0, 9.0f, 1.0f, 10.0f );
	navigating_box ( split, 5.5, -0.5, 0.0, 9.0f, 1.0f, 10.0f );
	navigating_mesh ( split );

	world::entity jumper = navigating_walker ( split, -5.0, 0.0, 5.0f, 0.0f );

	navigating_run ( gap, 1 );
	report.expect ( navigating_agent ( split, jumper ).state == lathe::NAV_AGENT_BLOCKED, "an agent cannot cross a gap between two floors" );

	world::entity link = world::world_create ( split );
	const double link_at [ 3 ] = { -1.6, 0.0, 0.0 };
	lathe::nav_link_3d hop;

	hop.end = { 3.2f, 0.0f, 0.0f };
	hop.both_ways = false;
	stock::bytes_copy ( world::world_add ( split, link, split.types.position ), link_at, 24 );
	stock::bytes_copy ( world::world_add ( split, link, split.types.nav_link_3d ), &hop, sizeof ( hop ) );

	bool crossed = false;

	for ( int32_t tick = 0; tick < 400 && navigating_agent ( split, jumper ).state != lathe::NAV_AGENT_ARRIVED; tick++ ) {

		navigating_run ( gap, 1 );

		stock::vector3d at = navigating_where ( split, jumper );

		crossed = crossed || ( at.x > -0.5 && at.x < 0.5 );

	}

	stock::vector3d landed = navigating_where ( split, jumper );

	report.expect ( navigating_agent ( split, jumper ).state == lathe::NAV_AGENT_ARRIVED && crossed && stock::abs ( landed.x - 5.0 ) < 0.2, "a nav_link_3d over the gap carries it across to its target" );

	lathe::nav_agent_3d back = navigating_agent ( split, jumper );

	back.target = { -5.0f, 0.0f, 0.0f };
	stock::bytes_copy ( world::world_write ( split, jumper, split.types.nav_agent_3d ), &back, sizeof ( back ) );
	navigating_run ( gap, 1 );
	report.expect ( navigating_agent ( split, jumper ).state == lathe::NAV_AGENT_BLOCKED, "but a one-way link does not carry it back" );

}

void tests::navigating_agents_under_a_parent_and_lifted ( check& report ) {

	navigating_bench bench;
	world::world& game = bench.game;

	navigating_bench_start ( bench );
	navigating_box ( game, 0.0, -0.5, 0.0, 20.0f, 1.0f, 20.0f );
	navigating_mesh ( game );

	world::entity holder = world::world_create ( game );
	const double holder_at [ 3 ] = { 2.0, 0.0, 0.0 };
	stock::quaternion turned = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, 0.5f * stock::pi_float );

	stock::bytes_copy ( world::world_add ( game, holder, game.types.position ), holder_at, 24 );
	stock::bytes_copy ( world::world_add ( game, holder, game.types.rotation ), &turned, 16 );

	world::entity walker = navigating_walker ( game, 0.0, -3.0, 4.0f, 4.0f );
	lathe::nav_agent_3d agent = navigating_agent ( game, walker );
	const double local [ 3 ] = { 0.0, 0.5, -3.0 };

	agent.lift = 0.5f;
	stock::bytes_copy ( world::world_write ( game, walker, game.types.nav_agent_3d ), &agent, sizeof ( agent ) );
	stock::bytes_copy ( world::world_write ( game, walker, game.types.position ), local, 24 );
	world::hierarchy_set_parent ( game, walker, holder, 0 );
	navigating_run ( bench, 300 );

	stock::vector3d at = navigating_where ( game, walker );
	stock::vector3d own;
	stock::writer line;

	stock::bytes_copy ( &own, world::world_read ( game, walker, game.types.position ), 24 );
	line.add ( "an agent under a moved and turned parent walks to its target in the world, standing its lift above the mesh, at " ).real ( at.x ).letter ( ' ' ).real ( at.y ).letter ( ' ' ).real ( at.z );
	report.expect ( navigating_agent ( game, walker ).state == lathe::NAV_AGENT_ARRIVED && stock::abs ( at.x - 4.0 ) < 0.15 && stock::abs ( at.z - 4.0 ) < 0.15 && stock::abs ( at.y - 0.5 ) < 0.06, line.get ( ) );
	report.expect ( stock::abs ( own.x + 4.0 ) < 0.15 && stock::abs ( own.z - 2.0 ) < 0.15 && stock::abs ( own.y - 0.5 ) < 0.06, "keeping its own position in the parent's frame" );

}

void tests::navigating_rewind_replays_the_same_bits ( check& report ) {

	navigating_bench first;
	navigating_bench second;
	world::snapshot mark;

	navigating_scene ( first, 8 );
	navigating_scene ( second, 8 );
	navigating_run ( first, 30 );
	world::snapshot_take ( first.game, mark );
	navigating_run ( first, 90 );

	uint64_t ran = world::snapshot_hash ( first.game );

	report.expect ( world::snapshot_restore ( first.game, mark ), "the world rewinds to a snapshot" );
	navigating_run ( first, 90 );

	uint64_t again = world::snapshot_hash ( first.game );

	navigating_run ( second, 120 );
	report.expect ( ran == again, "running the same ticks again after a rewind gives the same bits, paths and the baked mesh included" );
	report.expect ( ran == world::snapshot_hash ( second.game ), "and so does running a fresh copy of the scene straight through" );

}

void tests::navigating_scene_ends_in_fixed_bits ( check& report ) {

	navigating_bench bench;
	navigating_bench twin;
	stock::list < world::entity > meshes;
	stock::writer line;

	navigating_scene ( bench, 12 );
	navigating_scene ( twin, 12 );
	navigating_run ( bench, 1 );
	navigating_run ( twin, 1 );
	play::navigating_sorted ( bench.game, bench.game.types.nav_mesh_3d, meshes );

	uint64_t baked = meshes.empty ( ) ? 0 : navigating_mesh_hash ( bench.game, meshes [ 0 ] );

	play::navigating_sorted ( twin.game, twin.game.types.nav_mesh_3d, meshes );
	report.expect ( !meshes.empty ( ) && baked == navigating_mesh_hash ( twin.game, meshes [ 0 ] ), "the same scene baked twice gives the same bytes" );
	line.add ( "a scene of boxes, a ramp, a costly area and a link bakes to the bytes this test fixes for every system and build, got 0x" ).hex ( baked, 16 );
	report.expect ( baked == NAVIGATING_SCENE_MESH_HASH, line.get ( ) );

	navigating_run ( bench, 999 );

	uint64_t hash = navigating_hash ( bench.game );

	line.clear ( );
	line.add ( "twelve agents crossing it for 1000 ticks end in the bits this test fixes, got 0x" ).hex ( hash, 16 );
	report.expect ( hash == NAVIGATING_SCENE_HASH, line.get ( ) );

}

void tests::navigating_builds_and_steps_within_budget ( check& report ) {

	navigating_bench bench;
	world::world& game = bench.game;
	stock::list < int64_t > times;

	navigating_bench_start ( bench );
	navigating_box ( game, 0.0, -0.5, 0.0, 100.0f, 1.0f, 100.0f );

	for ( int32_t i = 0; i < 50; i++ ) {

		double x = static_cast < double > ( ( i * 37 ) % 90 ) - 45.0;
		double z = static_cast < double > ( ( i * 53 ) % 90 ) - 45.0;
		float wide = 1.0f + static_cast < float > ( i % 4 );

		navigating_box ( game, x, 1.0, z, wide, 2.0f, 5.0f - wide );

	}

	world::entity mesh = navigating_mesh ( game );
	int64_t began = os::clock_now ( );

	play::navigating_build ( game, mesh, true );

	double building = static_cast < double > ( os::clock_now ( ) - began ) / 1.0e6;

	for ( int32_t i = 0; i < 500; i++ ) {

		double x = static_cast < double > ( i % 25 ) * 3.6 - 44.0;
		double z = static_cast < double > ( i / 25 ) * 4.4 - 44.0;

		navigating_walker ( game, x, z, static_cast < float > ( -x ), static_cast < float > ( z * 0.5 ) );

	}

	began = os::clock_now ( );
	navigating_run ( bench, 1 );

	double planning = static_cast < double > ( os::clock_now ( ) - began ) / 1.0e6;

	for ( int32_t tick = 0; tick < 60; tick++ ) {

		int64_t start = os::clock_now ( );

		navigating_run ( bench, 1 );
		times.push ( os::clock_now ( ) - start );

	}

	stock::sort_stable ( times, [ ] ( int64_t a, int64_t b ) {

		return a < b;

	} );

	double middle = static_cast < double > ( times [ times.count ( ) / 2 ] ) / 1.0e6;
	int32_t moving = 0;
	int32_t blocked = 0;
	stock::list < world::entity > agents;

	play::navigating_sorted ( game, game.types.nav_agent_3d, agents );

	for ( world::entity one : agents ) {

		uint32_t state = navigating_agent ( game, one ).state;

		moving += state == lathe::NAV_AGENT_MOVING || state == lathe::NAV_AGENT_ARRIVED ? 1 : 0;
		blocked += state == lathe::NAV_AGENT_BLOCKED ? 1 : 0;

	}

#if defined ( LATHE_CHECKS )
	double build_budget = 4000.0;
	double step_budget = 60.0;
#else
	double build_budget = 300.0;
	double step_budget = 4.0;
#endif

	stock::writer line;
	stock::writer note;

	line.add ( "a 100 by 100 meter scene with 50 boxes bakes in under " ).fixed ( build_budget, 0 ).add ( " ms and 500 agents step in under " ).fixed ( step_budget, 1 ).add ( " ms a tick; it baked in " ).fixed ( building, 1 ).add ( " ms, the agents planned in " ).fixed ( planning, 2 ).add ( " ms and the median tick took " ).fixed ( middle, 2 ).add ( " ms, " ).number ( moving ).add ( " walking or there, " ).number ( blocked ).add ( " blocked" );
	note.add ( "  " ).add ( line.get ( ) ).letter ( '\n' );
	os::console_write ( note.get ( ), note.size ( ) );
	report.expect ( building < build_budget && middle < step_budget && moving > 450, line.get ( ) );

}

void tests::navigating_editor_bakes_and_draws_the_mesh ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	navigation::mesh_view view;
	float height = 0.0f;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	workshop::action_result ground = workshop::actions_command ( registry, at, "entity_create_3d kind=plane" );
	int32_t steps = bench.doc.at;
	workshop::action_result made = workshop::actions_command ( registry, at, "navigation_create" );
	world::entity mesh = workshop::journal_entity ( bench.doc, workshop::actions_id ( made.value.get ( ) ) );

	report.expect ( ground.fine && made.fine && mesh.valid ( ) && bench.doc.at == steps + 1 && bench.doc.steps [ steps ].title == "Create navigation mesh", made.message.empty ( ) ? "Entity, Navigation mesh makes a named entity as one step" : made.message.get ( ) );
	report.expect ( play::navigating_view ( bench.game, mesh, view ) && view.polygon_count > 0 && navigation_on ( view, 2.0f, 0.0f, 2.0f, height ), "and bakes its nav_mesh_3d from the scene at once, the ground plane walkable" );

	uint64_t before = navigating_mesh_hash ( bench.game, mesh );
	workshop::action_result cube = workshop::actions_command ( registry, at, "entity_create_3d kind=cube" );
	workshop::action_result baked = workshop::actions_command ( registry, at, "navigation_bake" );

	play::navigating_view ( bench.game, mesh, view );
	report.expect ( cube.fine && baked.fine && baked.message.find ( "baked 1 navigation mesh" ) >= 0 && navigating_mesh_hash ( bench.game, mesh ) != before && !navigation_on ( view, 0.0f, 0.0f, 0.0f, height ) && navigation_on ( view, 2.0f, 0.0f, 2.0f, height ), "baking again after a cube is placed on the ground closes the ground under it" );

	workshop::actions_command ( registry, at, "edit_undo" );
	report.expect ( navigating_mesh_hash ( bench.game, mesh ) == before, "undoing the bake brings back the mesh it replaced" );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "navigation_bake id=" ).add ( cube.value ).get ( ) ).fine, "and baking an entity with no nav_mesh_3d is refused" );

	stock::list < graphics::mesh_line > lines;
	stock::list < graphics::mesh_line > over;
	const double eye [ 3 ] = { 0.0, 8.0, 8.0 };

	workshop::wayfinding_overlay ( bench.game, mesh, eye, 12.0f, lines, over );
	report.expect ( lines.count ( ) > 20 && over.empty ( ), "the 3D scene view tints a selected mesh and outlines its edges" );

	uint64_t walker = workshop::journal_create ( bench.doc );
	world::entity one = workshop::journal_entity ( bench.doc, walker );

	workshop::journal_set ( bench.doc, walker, "position.value", "4 0 4" );
	workshop::journal_set ( bench.doc, walker, "nav_agent_3d.target", "-4 0 -4" );
	workshop::journal_set ( bench.doc, walker, "nav_agent_3d.going", "true" );
	lines.clear ( );
	workshop::wayfinding_overlay ( bench.game, one, eye, 12.0f, lines, over );
	report.expect ( lines.empty ( ) && over.count ( ) >= 3, "a selected agent shows the path it would take, before the game is played" );

	over.clear ( );
	workshop::wayfinding_overlay ( bench.game, mesh, eye, 12.0f, lines, over );
	report.expect ( over.count ( ) >= 3, "and so does every agent on a selected mesh" );

}

void tests::navigating_baked_mesh_survives_a_scene_round_trip ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	world::world copy;
	world::scene_set loaded;
	stock::lines_writer written;
	stock::text why;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	workshop::actions_command ( registry, at, "entity_create_3d kind=plane" );
	workshop::actions_command ( registry, at, "entity_create_3d kind=cube" );

	workshop::action_result made = workshop::actions_command ( registry, at, "navigation_create" );
	uint64_t id = workshop::actions_id ( made.value.get ( ) );
	world::entity mesh = workshop::journal_entity ( bench.doc, id );

	world::scenes_save ( bench.game, bench.scene, written );
	scene_test_register ( copy );
	world::scenes_start ( loaded, 12 );

	uint32_t scene = world::scenes_load ( copy, loaded, "level", written.out.get ( ), written.out.size ( ), why );
	world::entity again = world::scenes_find ( copy, id );

	if ( !report.expect ( scene != SCENE_NONE && again.valid ( ), why.empty ( ) ? "a scene with a baked navigation mesh saves and loads" : why.get ( ) ) )
		return;

	lathe::nav_mesh_3d desc = navigating_baked ( copy, again );
	play::navigating_inputs inputs;

	report.expect ( navigating_mesh_hash ( copy, again ) == navigating_mesh_hash ( bench.game, mesh ) && desc.built == navigating_baked ( bench.game, mesh ).built, "with the baked bytes and the hash of what they were built from unchanged" );
	report.expect ( play::navigating_gather ( copy, again, desc, inputs ) == desc.built && inputs.solids.count ( ) == 2, "so the game uses the mesh baked in the editor as it is, building nothing on its first tick" );

}

void tests::navigating_tests ( suite& into ) {

	into.add ( "navigating_types_match_the_sdk", navigating_types_match_the_sdk );
	into.add ( "navigating_mesh_builds_from_static_solids", navigating_mesh_builds_from_static_solids );
	into.add ( "navigating_mesh_rebuilds_only_when_the_scene_changes", navigating_mesh_rebuilds_only_when_the_scene_changes );
	into.add ( "navigating_agents_reach_their_targets_and_stop", navigating_agents_reach_their_targets_and_stop );
	into.add ( "navigating_agents_climb_a_ramp_onto_a_platform", navigating_agents_climb_a_ramp_onto_a_platform );
	into.add ( "navigating_agents_keep_apart", navigating_agents_keep_apart );
	into.add ( "navigating_areas_and_links_steer_agents", navigating_areas_and_links_steer_agents );
	into.add ( "navigating_agents_under_a_parent_and_lifted", navigating_agents_under_a_parent_and_lifted );
	into.add ( "navigating_rewind_replays_the_same_bits", navigating_rewind_replays_the_same_bits );
	into.add ( "navigating_scene_ends_in_fixed_bits", navigating_scene_ends_in_fixed_bits );
	into.add ( "navigating_builds_and_steps_within_budget", navigating_builds_and_steps_within_budget );
	into.add ( "navigating_editor_bakes_and_draws_the_mesh", navigating_editor_bakes_and_draws_the_mesh );
	into.add ( "navigating_baked_mesh_survives_a_scene_round_trip", navigating_baked_mesh_survives_a_scene_round_trip );

}