#include "play/navigating/navigating.h"
#include "navigation/building/leaps/leaps.h"
#include "play/attaching/attaching.h"
#include "play/solids/solids.h"
#include "play/sharing/sharing.h"
#include "play/bodies/bodies.h"
#include "play/drawing/drawing.h"
#include "world/queries/queries.h"
#include "world/resources/resources.h"
#include "world/store/store.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "navigation/building/tiles/tiles.h"
#include "navigation/meshes/queries/queries.h"
#include "physics/dynamics/space/space.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"

void play::navigating_add ( world::schedule& plan, const world::type_registry* types ) {

	if ( world::schedule_find ( plan, NAVIGATING_SYSTEM ) >= 0 )
		return;

	world::system_record made;

	made.name = stock::text ( NAVIGATING_SYSTEM );
	made.when = world::phase::TICK;
	made.run = navigating_tick;
	made.module = -1;

	if ( types ) {

		const int32_t reads [ 5 ] = { types->mesh_3d, types->still, types->scene_entry, types->nav_area_3d, types->nav_link_3d };
		const int32_t writes [ 4 ] = { types->position, types->rotation, types->nav_mesh_3d, types->nav_agent_3d };

		sharing_reads ( *types, made.reads );

		for ( int32_t type : reads )
			if ( type >= 0 )
				made.reads.push ( type );

		for ( int32_t type : writes )
			if ( type >= 0 )
				made.writes.push ( type );

	}

	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::navigating_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	const uint8_t* ticked = in.types.tick >= 0 ? world::resource_read ( in, in.types.tick ) : nullptr;
	double step = NAVIGATING_STEP;

	if ( ticked )
		stock::bytes_copy ( &step, ticked, 8 );

	if ( !( step > 0.0 ) )
		return;

	navigating_step ( in, static_cast < float > ( step ) );

}

void play::navigating_step ( world::world& in, float step ) {

	if ( in.types.nav_mesh_3d < 0 || in.types.nav_agent_3d < 0 )
		return;

	stock::list < world::entity > found;
	stock::list < navigating_mesh > meshes;

	navigating_sorted ( in, in.types.nav_mesh_3d, found );

	for ( world::entity one : found ) {

		navigating_mesh made;

		made.one = one;
		made.rebuilt = navigating_build ( in, one, false );
		meshes.push ( made );

	}

	for ( navigating_mesh& one : meshes ) {

		lathe::nav_mesh_3d desc;

		one.usable = navigating_view ( in, one.one, one.view );
		one.around = navigating_read_mesh ( in, one.one, desc ) && desc.around > 0.0f ? desc.around : 0.0f;

	}

	navigating_agents ( in, step, meshes );

}

uint64_t play::navigating_key ( const world::world& in, world::entity one ) {

	return world::scene_key ( in, one );

}

void play::navigating_sorted ( world::world& in, int32_t type, stock::list < world::entity >& out ) {

	stock::list < world::entity > found;
	stock::list < uint64_t > keys;
	stock::list < int32_t > order;

	out.clear ( );

	if ( type < 0 )
		return;

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	world::query_add ( all, type, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			order.push ( found.count ( ) );
			keys.push ( navigating_key ( in, chunk.ids [ r ] ) );
			found.push ( chunk.ids [ r ] );

		}

	}

	stock::sort_by_keys ( keys, order );

	for ( int32_t at : order )
		out.push ( found [ at ] );

}

bool play::navigating_read_mesh ( const world::world& in, world::entity one, lathe::nav_mesh_3d& out ) {

	out = lathe::nav_mesh_3d ( );

	if ( in.types.nav_mesh_3d < 0 || !world::world_has ( in, one, in.types.nav_mesh_3d ) )
		return false;

	stock::bytes_copy ( &out, world::world_read ( in, one, in.types.nav_mesh_3d ), sizeof ( out ) );

	return true;

}

void play::navigating_settings ( const lathe::nav_mesh_3d& from, navigation::mesh_settings& out ) {

	out = navigation::mesh_settings ( );
	out.agent_radius = from.agent_radius;
	out.agent_height = from.agent_height;
	out.climb = from.climb;
	out.slope = from.slope;
	out.cell_size = from.cell_size;
	out.cell_height = from.cell_size * 0.5f;
	out.tile_cells = from.tile_cells;
	navigation::tiles_settle ( out );

}

bool play::navigating_still ( const world::world& in, world::entity one ) {

	const uint8_t* rigid = attaching_rigid ( in, one, false );
	uint32_t kind = TYPES_BODY_DYNAMIC;

	if ( !rigid )
		return true;

	stock::bytes_copy ( &kind, rigid, 4 );

	return kind == TYPES_BODY_STATIC;

}

bool play::navigating_counted ( const world::world& in, const lathe::nav_mesh_3d& desc, world::entity one ) {

	lathe::still still;

	if ( !world::cells_read ( in, one, in.types.still, still ) )
		return desc.from != TYPES_NAV_FROM_STILL;

	return still.paths;

}

bool play::navigating_wanted ( const world::world& in, world::entity mesh, const lathe::nav_mesh_3d& desc, world::entity one ) {

	if ( in.types.nav_agent_3d >= 0 && world::world_has ( in, one, in.types.nav_agent_3d ) )
		return false;

	uint32_t own = world::scene_of ( in, mesh );
	uint32_t theirs = world::scene_of ( in, one );

	if ( own != SCENE_NONE && theirs != SCENE_NONE && own != theirs )
		return false;

	return desc.from != TYPES_NAV_FROM_CHILDREN || one == mesh || world::hierarchy_descends ( in, one, mesh );

}

uint64_t play::navigating_hash_place ( const world::world& in, world::entity one, uint64_t hash ) {

	world::placed_transform placed = drawing_place ( in, one );
	uint64_t key = navigating_key ( in, one );

	hash = stock::hash_bytes ( &key, 8, hash );
	hash = stock::hash_bytes ( &placed.position, 24, hash );
	hash = stock::hash_bytes ( &placed.rotation, 16, hash );

	return stock::hash_bytes ( &placed.scale, 12, hash );

}

uint64_t play::navigating_gather ( world::world& in, world::entity mesh, const lathe::nav_mesh_3d& desc, navigating_inputs& out ) {

	const uint32_t format = MESH_FORMAT;
	stock::list < world::entity > found;
	uint64_t hash = stock::hash_bytes ( &desc, __builtin_offsetof ( lathe::nav_mesh_3d, built ) );

	hash = stock::hash_bytes ( &format, 4, hash );
	out.solids.clear ( );
	out.areas.clear ( );
	out.links.clear ( );
	out.leaping = world::cells_read ( in, mesh, in.types.nav_leaps_3d, out.leaps );

	if ( out.leaping )
		hash = stock::hash_bytes ( &out.leaps, sizeof ( out.leaps ), hash );

	bool still = desc.from == TYPES_NAV_FROM_STILL;

	navigating_sorted ( in, still ? in.types.still : in.types.collider_3d, found );

	for ( world::entity one : found ) {

		const uint8_t* collider = world::world_read ( in, one, in.types.collider_3d );
		uint32_t layer = 0;

		if ( !collider )
			continue;

		stock::bytes_copy ( &layer, collider + __builtin_offsetof ( lathe::collider_3d, layer ), 4 );

		if ( collider [ __builtin_offsetof ( lathe::collider_3d, sensor ) ] != 0 || layer > 31 || ( ( desc.layers >> layer ) & 1u ) == 0 || !navigating_still ( in, one ) || !navigating_counted ( in, desc, one ) || !navigating_wanted ( in, mesh, desc, one ) )
			continue;

		const uint32_t kind = NAVIGATING_SOLID_COLLIDER;
		uint64_t model = bodies_model_hash ( in, one );

		out.solids.push ( one );
		hash = stock::hash_bytes ( &kind, 4, hash );
		hash = stock::hash_bytes ( collider, __builtin_offsetof ( lathe::collider_3d, sensor ) + 1, hash );

		if ( model != 0 )
			hash = stock::hash_bytes ( &model, 8, hash );

		hash = navigating_hash_place ( in, one, hash );

	}

	navigating_sorted ( in, still ? in.types.still : in.types.mesh_3d, found );

	for ( world::entity one : found ) {

		if ( ( desc.layers & 1u ) == 0 || !world::world_has ( in, one, in.types.mesh_3d ) || ( in.types.collider_3d >= 0 && world::world_has ( in, one, in.types.collider_3d ) ) || !navigating_still ( in, one ) || !navigating_counted ( in, desc, one ) || !navigating_wanted ( in, mesh, desc, one ) )
			continue;

		const uint32_t kind = NAVIGATING_SOLID_MESH;

		out.solids.push ( one );
		hash = stock::hash_bytes ( &kind, 4, hash );
		hash = stock::hash_bytes ( world::world_read ( in, one, in.types.mesh_3d ), 4, hash );
		hash = navigating_hash_place ( in, one, hash );

	}

	const int32_t marks [ 2 ] = { in.types.nav_area_3d, in.types.nav_link_3d };

	for ( int32_t side = 0; side < 2; side++ ) {

		navigating_sorted ( in, marks [ side ], found );

		for ( world::entity one : found ) {

			if ( !navigating_wanted ( in, mesh, desc, one ) )
				continue;

			( side == 0 ? out.areas : out.links ).push ( one );
			hash = stock::hash_bytes ( &side, 4, hash );
			hash = stock::hash_bytes ( world::world_read ( in, one, marks [ side ] ), side == 0 ? static_cast < int32_t > ( sizeof ( lathe::nav_area_3d ) ) : NAVIGATING_MARK_BYTES, hash );

			if ( side == 1 )
				hash = stock::hash_bytes ( world::world_read ( in, one, marks [ side ] ) + __builtin_offsetof ( lathe::nav_link_3d, way ), 4, hash );

			hash = navigating_hash_place ( in, one, hash );

		}

	}

	return hash;

}

uint8_t play::navigating_area_of ( const stock::list < navigating_area >& areas, float cost, bool blocked, uint8_t kind ) {

	if ( blocked || !stock::is_finite ( cost ) || !( cost > 0.0f ) )
		return SOURCES_AREA_NONE;

	if ( cost == 1.0f && kind == 0 )
		return SOURCES_AREA_WALK;

	for ( int32_t i = 0; i < areas.count ( ); i++ )
		if ( areas [ i ].cost == cost && areas [ i ].kind == kind )
			return static_cast < uint8_t > ( stock::min ( NAVIGATING_AREA_FIRST + i, SOURCES_AREAS - 1 ) );

	return SOURCES_AREA_WALK;

}

bool play::navigating_costs ( const world::world& in, world::entity one, const navigation::mesh_view& view, float* out ) {

	lathe::nav_costs_3d own;

	if ( !view.costs || !view.kinds || !world::cells_read ( in, one, in.types.nav_costs_3d, own ) )
		return false;

	for ( int32_t i = 0; i < SOURCES_AREAS; i++ ) {

		int32_t kind = view.kinds [ i ];
		float times = kind < LATHE_NAV_KINDS ? own.costs [ kind ] : kind < LATHE_NAV_KINDS + LATHE_NAV_LEAPS ? own.leaps [ kind - LATHE_NAV_KINDS ] : 1.0f;

		out [ i ] = view.costs [ i ] > 0.0f && stock::is_finite ( times ) && times > 0.0f ? view.costs [ i ] * times : MESH_BLOCKED;

	}

	return true;

}

const float* play::navigating_table ( const navigating_walker& walker ) {

	return walker.priced ? walker.costs : nullptr;

}

void play::navigating_sources ( const world::world& in, navigating_inputs& inputs, navigation::source_set& out, float* costs, uint8_t* kinds ) {

	stock::list < navigating_area > distinct;
	physics::space scratch;

	out = navigation::source_set ( );
	navigation::mesh_costs_default ( costs );
	stock::bytes_zero ( kinds, SOURCES_AREAS );

	auto note = [ & ] ( float cost, bool blocked, uint8_t kind ) {

		if ( !blocked && stock::is_finite ( cost ) && cost > 0.0f && navigating_area_of ( distinct, cost, false, kind ) == SOURCES_AREA_WALK && ( cost != 1.0f || kind != 0 ) )
			distinct.push ( { cost, kind } );

	};

	for ( world::entity one : inputs.areas ) {

		lathe::nav_area_3d area;

		stock::bytes_copy ( &area, world::world_read ( in, one, in.types.nav_area_3d ), sizeof ( area ) );
		note ( area.cost, area.blocked, static_cast < uint8_t > ( stock::min < uint32_t > ( area.kind, LATHE_NAV_KINDS - 1 ) ) );

	}

	for ( world::entity one : inputs.links ) {

		lathe::nav_link_3d link;

		stock::bytes_copy ( &link, world::world_read ( in, one, in.types.nav_link_3d ), sizeof ( link ) );
		note ( link.cost, false, 0 );

	}

	for ( int32_t k = 0; inputs.leaping && k < LATHE_NAV_LEAPS; k++ )
		if ( inputs.leaps.kinds [ k ].way != lathe::NAV_WAY_WALK )
			note ( inputs.leaps.kinds [ k ].cost, false, static_cast < uint8_t > ( LATHE_NAV_KINDS + k ) );

	stock::sort_stable ( distinct, [ ] ( const navigating_area& a, const navigating_area& b ) {

		return a.cost < b.cost || ( a.cost == b.cost && a.kind < b.kind );

	} );

	for ( int32_t i = 0; i < distinct.count ( ) && NAVIGATING_AREA_FIRST + i < SOURCES_AREAS; i++ ) {

		costs [ NAVIGATING_AREA_FIRST + i ] = distinct [ i ].cost;
		kinds [ NAVIGATING_AREA_FIRST + i ] = distinct [ i ].kind;

	}

	inputs.found = navigation::leap_set ( );

	if ( inputs.leaping )
		navigating_leaps ( inputs.leaps, distinct, inputs.found );

	for ( world::entity one : inputs.solids ) {

		world::placed_transform placed = drawing_place ( in, one );
		uint64_t key = navigating_key ( in, one );
		physics::pose at;
		physics::shape form;
		stock::list < physics::shape > forms;

		at.position = stock::rough ( placed.position );
		at.rotation = stock::normalize ( placed.rotation );

		if ( in.types.collider_3d >= 0 && world::world_has ( in, one, in.types.collider_3d ) ) {

			bodies_shapes ( in, one, placed.scale, false, scratch, forms );

			for ( const physics::shape& part : forms ) {

				if ( part.kind == physics::shape_kind::MESH )
					navigation::sources_add_mesh ( out, part, scratch.meshes [ part.mesh ], at, SOURCES_AREA_WALK, key );
				else
					navigation::sources_add ( out, part, physics::space_hull_of ( scratch, part ), at, SOURCES_AREA_WALK, key );

			}

			continue;

		}

		uint32_t shape = lathe::MESH_3D_CUBE;

		stock::bytes_copy ( &shape, world::world_read ( in, one, in.types.mesh_3d ), 4 );

		if ( shape == lathe::MESH_3D_CARD )
			continue;

		if ( shape == lathe::MESH_3D_PLANE ) {

			navigation::sources_add_plane ( out, at, stock::abs ( placed.scale.x ), stock::abs ( placed.scale.z ), SOURCES_AREA_WALK, key );

			continue;

		}

		lathe::collider_3d fitted = solids_collider ( shape );
		uint8_t bytes [ TYPES_COLLIDER_3D_SIZE ] = { };

		stock::bytes_copy ( bytes, &fitted, sizeof ( fitted ) );

		if ( bodies_shape_3d ( bytes, placed.scale, scratch, form ) )
			navigation::sources_add ( out, form, physics::space_hull_of ( scratch, form ), at, SOURCES_AREA_WALK, key );

	}

	for ( world::entity one : inputs.areas ) {

		lathe::nav_area_3d area;
		world::placed_transform placed = drawing_place ( in, one );
		physics::pose at;

		stock::bytes_copy ( &area, world::world_read ( in, one, in.types.nav_area_3d ), sizeof ( area ) );
		at.position = stock::rough ( placed.position );
		at.rotation = stock::normalize ( placed.rotation );

		stock::vector3 half = { stock::abs ( area.size.x * placed.scale.x ) * 0.5f, stock::abs ( area.size.y * placed.scale.y ) * 0.5f, stock::abs ( area.size.z * placed.scale.z ) * 0.5f };

		navigation::sources_add_volume ( out, at, half, navigating_area_of ( distinct, area.cost, area.blocked, static_cast < uint8_t > ( stock::min < uint32_t > ( area.kind, LATHE_NAV_KINDS - 1 ) ) ), navigating_key ( in, one ) );

	}

	for ( world::entity one : inputs.links ) {

		lathe::nav_link_3d link;
		world::placed_transform placed = drawing_place ( in, one );

		stock::bytes_copy ( &link, world::world_read ( in, one, in.types.nav_link_3d ), sizeof ( link ) );

		stock::vector3 from = stock::rough ( placed.position );
		stock::vector3 reach = { link.end.x * placed.scale.x, link.end.y * placed.scale.y, link.end.z * placed.scale.z };
		stock::vector3 to = from + stock::rotate ( stock::normalize ( placed.rotation ), reach );

		navigation::sources_add_jump ( out, from, to, link.both_ways, navigating_area_of ( distinct, link.cost, false, 0 ), navigating_key ( in, one ), static_cast < uint8_t > ( stock::min < uint32_t > ( link.way, lathe::NAV_WAY_CLIMB ) ) );

	}

}

bool play::navigating_build ( world::world& in, world::entity mesh, bool fresh ) {

	lathe::nav_mesh_3d desc;
	navigating_inputs inputs;
	world::store_handle handle;

	if ( !navigating_read_mesh ( in, mesh, desc ) )
		return false;

	uint64_t hash = navigating_gather ( in, mesh, desc, inputs );

	stock::bytes_copy ( &handle, &desc.baked, 8 );

	const uint8_t* baked = world::store_bytes ( in.data, handle );
	int32_t size = world::store_size ( in.data, handle );
	navigation::mesh_view check;
	bool valid = baked && navigation::mesh_view_bytes ( baked, size, check );

	navigation::mesh_settings settings;
	stock::list < navigation::tile_place > places;
	bool near = stock::is_finite ( desc.around ) && desc.around > 0.0f;

	navigating_settings ( desc, settings );

	bool missing = near && navigating_around ( in, mesh, desc, settings, valid && !fresh ? &check : nullptr, places );

	if ( !fresh && valid && desc.built == hash && !missing )
		return false;

	navigation::source_set sources;
	navigation::mesh made;
	navigation::tile_work work;
	stock::list < uint8_t > bytes;
	float costs [ SOURCES_AREAS ];
	uint8_t kinds [ SOURCES_AREAS ];

	navigating_sources ( in, inputs, sources, costs, kinds );

	if ( fresh || !valid || !navigation::mesh_unpack ( baked, size, made ) ) {

		navigation::mesh_clear ( made );
		made.settings.cell_size = 0.0f;

	}

	stock::bytes_copy ( made.kinds, kinds, SOURCES_AREAS );
	navigation::tiles_update ( settings, costs, sources, made, work, &inputs.found, near ? &places : nullptr );
	navigation::mesh_pack ( made, bytes );

	bool same = valid && size == bytes.count ( ) && stock::bytes_equal ( baked, bytes.data ( ), size );

	if ( !same && !world::store_put ( in.data, handle, bytes.data ( ), bytes.count ( ) ) )
		return false;

	uint8_t* cell = world::world_write ( in, mesh, in.types.nav_mesh_3d );

	if ( !cell )
		return false;

	stock::bytes_copy ( cell + __builtin_offsetof ( lathe::nav_mesh_3d, built ), &hash, 8 );
	stock::bytes_copy ( cell + __builtin_offsetof ( lathe::nav_mesh_3d, baked ), &handle, 8 );

	return !same;

}

int64_t play::navigating_tile ( double at, float width ) {

	return static_cast < int64_t > ( stock::floor ( stock::clamp ( at / static_cast < double > ( width ), -1000000.0, 1000000.0 ) ) );

}

bool play::navigating_around ( world::world& in, world::entity mesh, const lathe::nav_mesh_3d& desc, const navigation::mesh_settings& settings, const navigation::mesh_view* now, stock::list < navigation::tile_place >& out ) {

	const float width = navigation::mesh_tile_width ( settings );
	const int64_t rings = stock::clamp ( stock::floor_to_int32 ( stock::min ( desc.around / width, 1000.0f ) ) + 1, 1, NAVIGATING_RINGS_MOST );
	const int32_t most = stock::max ( desc.a_tick, 1 );
	stock::list < world::entity > found;
	stock::list < uint64_t > centers;
	stock::list < uint64_t > near;
	stock::list < uint64_t > kept;
	uint32_t own = world::scene_of ( in, mesh );

	auto key = [ ] ( int64_t x, int64_t z ) {

		return static_cast < uint64_t > ( z + 0x7FFFFFFF ) << 32 | static_cast < uint64_t > ( x + 0x7FFFFFFF );

	};

	auto x_of = [ ] ( uint64_t from ) {

		return static_cast < int64_t > ( from & 0xFFFFFFFFull ) - 0x7FFFFFFF;

	};

	auto z_of = [ ] ( uint64_t from ) {

		return static_cast < int64_t > ( from >> 32 ) - 0x7FFFFFFF;

	};

	auto once = [ ] ( stock::list < uint64_t >& all ) {

		stock::list < uint64_t > single;

		stock::sort_stable ( all, [ ] ( uint64_t a, uint64_t b ) { return a < b; } );

		for ( uint64_t one : all )
			if ( single.empty ( ) || single.back ( ) != one )
				single.push ( one );

		all = stock::move ( single );

	};

	out.clear ( );
	navigating_sorted ( in, in.types.nav_agent_3d, found );

	for ( world::entity one : found ) {

		lathe::nav_agent_3d agent;
		uint32_t theirs = world::scene_of ( in, one );

		if ( !world::cells_read ( in, one, in.types.nav_agent_3d, agent ) || ( own != SCENE_NONE && theirs != SCENE_NONE && own != theirs ) )
			continue;

		world::entity named = world::cells_link ( in, agent.mesh );

		if ( named.valid ( ) && !( named == mesh ) )
			continue;

		world::placed_transform placed = drawing_place ( in, one );

		if ( stock::is_finite ( placed.position.x ) && stock::is_finite ( placed.position.z ) )
			centers.push ( key ( navigating_tile ( placed.position.x, width ), navigating_tile ( placed.position.z, width ) ) );

	}

	once ( centers );

	auto away = [ & ] ( int64_t x, int64_t z ) {

		int64_t least = 0x7FFFFFFF;

		for ( uint64_t one : centers )
			least = stock::min ( least, stock::max ( stock::abs ( x_of ( one ) - x ), stock::abs ( z_of ( one ) - z ) ) );

		return least;

	};

	for ( uint64_t one : centers )
		for ( int64_t z = -rings; z <= rings; z++ )
			for ( int64_t x = -rings; x <= rings; x++ )
				near.push ( key ( x_of ( one ) + x, z_of ( one ) + z ) );

	once ( near );

	bool missing = false;
	int32_t made = 0;

	for ( int64_t ring = 0; ring <= rings; ring++ ) {

		for ( uint64_t one : near ) {

			int32_t x = static_cast < int32_t > ( x_of ( one ) );
			int32_t z = static_cast < int32_t > ( z_of ( one ) );

			if ( kept.count ( ) >= TILES_MOST || away ( x, z ) != ring )
				continue;

			if ( !now || navigation::mesh_find_range ( *now, x, z ) == MESH_NONE ) {

				missing = true;

				if ( now && ring > 0 && made >= most )
					continue;

				made++;

			}

			kept.push ( one );

		}

	}

	for ( int32_t i = 0; now && i < now->range_count && kept.count ( ) < TILES_MOST; i++ ) {

		const navigation::mesh_range& one = now->ranges [ i ];

		if ( centers.empty ( ) || away ( one.x, one.z ) == rings + 1 )
			kept.push ( key ( one.x, one.z ) );

	}

	once ( kept );

	for ( uint64_t one : kept )
		out.push ( { static_cast < int32_t > ( x_of ( one ) ), static_cast < int32_t > ( z_of ( one ) ) } );

	return missing;

}

bool play::navigating_toward ( const navigation::mesh_view& view, navigation::route_search& search, const navigating_walker& walker, float around, navigation::path_result& out ) {

	const float width = navigation::mesh_tile_width ( view.settings );
	const stock::vector3 target = { walker.agent.target.x, walker.agent.target.y, walker.agent.target.z };
	const stock::vector3 along = target - walker.at;
	const float far = stock::length ( along );
	const float most = stock::min ( around + width, far );
	const stock::vector3 reach = { width * 0.5f, NAVIGATING_TOWARD_REACH, width * 0.5f };
	bool more = false;

	if ( !( far > 0.0f ) )
		return false;

	for ( int32_t i = NAVIGATING_TOWARD_TRIES; i > 0; i-- ) {

		stock::vector3 aim = walker.at + along * ( most / far * static_cast < float > ( i ) / NAVIGATING_TOWARD_TRIES );
		navigation::closest_hit hit;

		if ( !navigation::queries_closest ( view, aim, reach, navigating_table ( walker ), hit ) || stock::length ( target - hit.point ) >= far )
			continue;

		if ( navigation::routes_find ( view, search, walker.at, hit.point, { NAVIGATING_REACH, view.settings.agent_height, NAVIGATING_REACH }, navigating_table ( walker ), out, more ) )
			return true;

	}

	return false;

}

bool play::navigating_view ( const world::world& in, world::entity mesh, navigation::mesh_view& out ) {

	lathe::nav_mesh_3d desc;
	world::store_handle handle;

	out = navigation::mesh_view ( );

	if ( !navigating_read_mesh ( in, mesh, desc ) )
		return false;

	stock::bytes_copy ( &handle, &desc.baked, 8 );

	const uint8_t* bytes = world::store_bytes ( in.data, handle );

	return bytes && navigation::mesh_view_bytes ( bytes, world::store_size ( in.data, handle ), out );

}

bool play::navigating_fits ( const lathe::nav_agent_3d& agent, const navigation::mesh_settings& tried, const navigation::mesh_settings* best ) {

	auto room = [ & ] ( const navigation::mesh_settings& of ) {

		return of.agent_radius + NAVIGATING_SIZE_SLACK >= agent.radius && of.agent_height + NAVIGATING_SIZE_SLACK >= agent.height;

	};

	if ( !best )
		return true;

	if ( room ( tried ) != room ( *best ) )
		return room ( tried );

	if ( tried.agent_radius != best->agent_radius )
		return ( tried.agent_radius < best->agent_radius ) == room ( tried );

	return tried.agent_height != best->agent_height && ( tried.agent_height < best->agent_height ) == room ( tried );

}

int32_t play::navigating_mesh_of ( const lathe::nav_agent_3d& agent, const stock::list < navigating_mesh >& meshes ) {

	world::entity named;

	stock::bytes_copy ( &named, &agent.mesh, 8 );

	int32_t best = -1;

	for ( int32_t i = 0; i < meshes.count ( ); i++ ) {

		if ( !meshes [ i ].usable || ( named.valid ( ) && !( meshes [ i ].one == named ) ) )
			continue;

		if ( named.valid ( ) )
			return i;

		if ( navigating_fits ( agent, meshes [ i ].view.settings, best >= 0 ? &meshes [ best ].view.settings : nullptr ) )
			best = i;

	}

	return best;

}

int32_t play::navigating_corners ( const navigating_walker& walker ) {

	return walker.path_changed ? walker.path.count ( ) : walker.stored_count;

}

stock::vector3 play::navigating_corner ( const navigating_walker& walker, int32_t index ) {

	stock::vector3 corner;

	if ( walker.path_changed )
		return walker.path [ index ];

	stock::bytes_copy ( &corner, walker.stored + static_cast < int64_t > ( index ) * 12, 12 );

	return corner;

}

bool play::navigating_place_on ( const navigation::mesh_view& view, navigating_walker& walker ) {

	float reach = view.settings.agent_height;

	walker.polygon = navigation::queries_locate ( view, walker.at, reach, reach );

	if ( walker.polygon >= 0 ) {

		walker.at.y = navigation::queries_height ( view, walker.polygon, walker.at );

		return true;

	}

	navigation::closest_hit closest;
	const stock::vector3 around = { NAVIGATING_REACH, reach, NAVIGATING_REACH };

	if ( !navigation::queries_closest ( view, walker.at, around, nullptr, closest ) )
		return false;

	walker.polygon = closest.polygon;
	walker.at = closest.point;

	return true;

}

bool play::navigating_onward ( const navigation::mesh_view& view, const navigating_walker& walker ) {

	const lathe::nav_agent_3d& agent = walker.agent;

	if ( !agent.more || agent.state != lathe::NAV_AGENT_MOVING )
		return false;

	float speed = stock::is_finite ( agent.speed ) ? stock::max ( agent.speed, 0.0f ) : 0.0f;
	float brakes = stock::is_finite ( agent.acceleration ) && agent.acceleration > 0.0f ? speed * speed / agent.acceleration : 0.0f;

	return navigating_left ( walker ) < stock::max ( navigation::mesh_tile_width ( view.settings ), brakes );

}

void play::navigating_plan ( const navigation::mesh_view& view, navigation::route_search& search, navigating_walker& walker, float around ) {

	navigation::path_result found;
	const stock::vector3 reach = { NAVIGATING_REACH, view.settings.agent_height, NAVIGATING_REACH };
	const stock::vector3 target = { walker.agent.target.x, walker.agent.target.y, walker.agent.target.z };

	walker.agent.planned = walker.agent.target;
	walker.agent.corner = 0;
	walker.path.clear ( );
	walker.path_changed = true;

	bool more = false;
	bool way = navigation::routes_find ( view, search, walker.at, target, reach, navigating_table ( walker ), found, more );

	if ( !way && around > 0.0f ) {

		way = navigating_toward ( view, search, walker, around, found );
		more = true;

	}

	walker.agent.more = way && more;

	if ( !way || found.corners.empty ( ) ) {

		walker.agent.state = lathe::NAV_AGENT_BLOCKED;
		walker.agent.velocity = lathe::vector3 ( );

		return;

	}

	int32_t count = stock::min ( found.corners.count ( ), NAVIGATING_PATH_MOST );

	if ( walker.polygon < 0 ) {

		walker.polygon = found.start;
		walker.at = found.from;

	}

	walker.path.add ( found.corners.data ( ), count );
	walker.agent.corner = count > 1 ? 1 : 0;
	walker.agent.state = lathe::NAV_AGENT_MOVING;

}

int32_t play::navigating_jump ( const navigation::mesh_view& view, stock::vector3 from, stock::vector3 to ) {

	const stock::vector3 nudge = { NAVIGATING_JUMP_NEAR, 0.0f, NAVIGATING_JUMP_NEAR };
	stock::list < int32_t > near_by;

	auto same = [ ] ( stock::vector3 a, stock::vector3 b ) {

		return stock::abs ( a.x - b.x ) <= NAVIGATING_JUMP_NEAR && stock::abs ( a.y - b.y ) <= NAVIGATING_JUMP_NEAR && stock::abs ( a.z - b.z ) <= NAVIGATING_JUMP_NEAR;

	};

	navigation::queries_polygons_in_tiles ( view, from - nudge, from + nudge, near_by );

	for ( int32_t p : near_by ) {

		const navigation::mesh_polygon& one = view.polygons [ p ];

		for ( int32_t l = 0; l < one.links_count; l++ ) {

			const navigation::mesh_link& link = view.links [ one.links_first + l ];

			if ( link.kind != MESH_LINK_JUMP || !same ( link.left, from ) || link.to < 0 || link.to >= view.polygon_count )
				continue;

			if ( same ( to, navigation::queries_corner ( view, link.to, 0 ) ) || same ( to, navigation::queries_corner ( view, link.to, 1 ) ) )
				return link.to;

		}

	}

	return -1;

}

bool play::navigating_leap ( uint32_t way, stock::vector3 from, stock::vector3 to, float step, stock::vector3& at, float& budget ) {

	const stock::vector3 across = { to.x - from.x, 0.0f, to.z - from.z };
	const float flat = stock::length ( across );
	const float high = stock::abs ( to.y - from.y );
	const float over = flat > NAVIGATING_CLOSE ? stock::clamp ( ( ( at.x - from.x ) * across.x + ( at.z - from.z ) * across.z ) / flat, 0.0f, flat ) : 0.0f;
	const float raised = stock::clamp ( stock::abs ( at.y - from.y ), 0.0f, high );
	bool jumps = way == lathe::NAV_WAY_JUMP;
	float whole = jumps ? stock::length ( to - from ) : flat + high;
	float gone = jumps ? ( flat > NAVIGATING_CLOSE ? over / flat * whole : whole ) : over + raised;
	bool falls = way == lathe::NAV_WAY_DROP && over >= flat - NAVIGATING_CLOSE;
	bool climbs = way == lathe::NAV_WAY_CLIMB && raised < high - NAVIGATING_CLOSE;

	if ( falls )
		budget += stock::sqrt ( NAVIGATING_FALL * raised ) * step;

	if ( climbs )
		budget *= NAVIGATING_CLIMB_PACE;

	float left = whole - gone;

	if ( budget >= left || !( whole > NAVIGATING_CLOSE ) ) {

		budget = stock::max ( budget - left, 0.0f );
		at = to;

		return true;

	}

	at = navigation::leaps_at ( way, from, to, ( gone + budget ) / whole );
	budget = 0.0f;

	return false;

}

void play::navigating_leaps ( const lathe::nav_leaps_3d& from, const stock::list < navigating_area >& areas, navigation::leap_set& out ) {

	auto sane = [ ] ( float value ) {

		return stock::is_finite ( value ) ? stock::clamp ( value, 0.0f, 100.0f ) : 0.0f;

	};

	for ( int32_t k = 0; k < LATHE_NAV_LEAPS && k < SOURCES_LEAPS; k++ ) {

		const lathe::nav_leap& one = from.kinds [ k ];
		navigation::leap_kind& made = out.kinds [ k ];

		if ( one.way == lathe::NAV_WAY_WALK || one.way > lathe::NAV_WAY_CLIMB )
			continue;

		made.way = one.way;
		made.across = sane ( one.across );
		made.up = sane ( one.up );
		made.down = sane ( one.down );
		made.every = stock::max ( sane ( one.every ), 0.1f );
		made.area = navigating_area_of ( areas, one.cost, false, static_cast < uint8_t > ( LATHE_NAV_KINDS + k ) );

	}

}

float play::navigating_left ( const navigating_walker& walker ) {

	int32_t count = navigating_corners ( walker );
	float total = 0.0f;
	stock::vector3 from = walker.at;

	for ( int32_t i = stock::max ( walker.agent.corner, 0 ); i < count; i++ ) {

		stock::vector3 next = navigating_corner ( walker, i );

		total += stock::length ( next - from );
		from = next;

	}

	return total;

}

void play::navigating_walk ( const navigation::mesh_view& view, navigating_walker& walker, float step ) {

	lathe::nav_agent_3d& agent = walker.agent;
	int32_t count = navigating_corners ( walker );
	float stopping = stock::is_finite ( agent.stopping ) ? stock::max ( agent.stopping, 0.0f ) : 0.0f;
	float left = navigating_left ( walker ) - stopping;

	auto arrive = [ & ] ( ) {

		agent.state = agent.more ? lathe::NAV_AGENT_BLOCKED : lathe::NAV_AGENT_ARRIVED;
		agent.velocity = lathe::vector3 ( );

	};

	if ( count == 0 || agent.corner < 0 || agent.corner >= count || !( left > NAVIGATING_CLOSE ) ) {

		arrive ( );

		return;

	}

	float speed = stock::is_finite ( agent.speed ) ? stock::max ( agent.speed, 0.0f ) : 0.0f;
	float push = stock::is_finite ( agent.acceleration ) ? stock::max ( agent.acceleration, 0.0f ) : 0.0f;
	stock::vector3 moving = { agent.velocity.x, agent.velocity.y, agent.velocity.z };
	float now = stock::is_finite ( stock::length_squared ( moving ) ) ? stock::length ( moving ) : 0.0f;

	if ( push > 0.0f ) {

		float wanted = stock::min ( speed, stock::sqrt ( 2.0f * push * left ) );
		float change = push * step;

		now = stock::max ( stock::clamp ( wanted, now - change, now + change ), 0.0f );

	} else {

		now = speed;

	}

	float budget = stock::min ( now * step, left );
	stock::vector3 from = walker.at;
	bool leaps = false;

	while ( budget > 0.0f && agent.corner < count ) {

		stock::vector3 aim = navigating_corner ( walker, agent.corner );
		stock::vector3 gap = aim - walker.at;
		float apart = stock::length ( gap );
		bool reached = apart <= budget;
		stock::vector3 next = reached ? aim : walker.at + gap * ( budget / apart );
		int32_t crossed = agent.corner > 0 ? navigating_jump ( view, navigating_corner ( walker, agent.corner - 1 ), aim ) : -1;
		uint32_t way = crossed >= 0 ? navigation::leaps_way ( view.polygons [ crossed ].way, navigating_corner ( walker, agent.corner - 1 ), aim ) : lathe::NAV_WAY_WALK;

		if ( crossed >= 0 ) {

			if ( way != lathe::NAV_WAY_WALK ) {

				agent.leap = way;
				leaps = true;
				reached = navigating_leap ( way, navigating_corner ( walker, agent.corner - 1 ), aim, step, walker.at, budget );
				apart = 0.0f;

			} else {

				walker.at = next;

			}

			if ( reached ) {

				int32_t landed = navigation::queries_locate ( view, walker.at, view.settings.climb + view.settings.cell_height, view.settings.climb + view.settings.cell_height );

				walker.polygon = landed >= 0 ? landed : walker.polygon;

			}

		} else {

			stock::vector3 ended;
			int32_t polygon = navigation::queries_move ( view, walker.polygon, walker.at, next, navigating_table ( walker ), ended );

			if ( polygon >= 0 ) {

				walker.polygon = polygon;
				walker.at = ended;

			}

		}

		if ( !reached )
			break;

		budget -= apart;

		if ( agent.corner + 1 >= count )
			break;

		agent.corner++;

	}

	stock::vector3 moved = ( walker.at - from ) / step;
	float ran = stock::length ( moved );

	if ( leaps && ran > 0.0f )
		moved = moved * ( now / ran );

	agent.velocity = { moved.x, moved.y, moved.z };

	if ( !( navigating_left ( walker ) - stopping > NAVIGATING_CLOSE ) )
		arrive ( );

}

void play::navigating_brake ( const navigation::mesh_view& view, navigating_walker& walker, float step ) {

	lathe::nav_agent_3d& agent = walker.agent;
	stock::vector3 moving = { agent.velocity.x, agent.velocity.y, agent.velocity.z };
	float push = stock::is_finite ( agent.acceleration ) ? stock::max ( agent.acceleration, 0.0f ) : 0.0f;
	float now = stock::is_finite ( stock::length_squared ( moving ) ) ? stock::length ( moving ) : 0.0f;
	float slower = stock::max ( now - push * step, 0.0f );

	agent.velocity = lathe::vector3 ( );

	if ( !( slower > 0.0f ) || !( now > 0.0f ) )
		return;

	stock::vector3 next = walker.at + moving * ( slower / now * step );
	stock::vector3 ended;
	stock::vector3 from = walker.at;
	int32_t polygon = navigation::queries_move ( view, walker.polygon, walker.at, next, navigating_table ( walker ), ended );

	if ( polygon < 0 )
		return;

	walker.polygon = polygon;
	walker.at = ended;

	stock::vector3 moved = ( walker.at - from ) / step;

	agent.velocity = { moved.x, moved.y, moved.z };

}

void play::navigating_separate ( const stock::list < navigating_mesh >& meshes, stock::list < navigating_walker >& walkers ) {

	stock::list < uint64_t > keys;
	stock::list < int32_t > order;
	float widest = 0.0f;

	for ( int32_t i = 0; i < walkers.count ( ); i++ ) {

		const navigating_walker& one = walkers [ i ];

		if ( !one.placed || one.mesh < 0 )
			continue;

		uint32_t bits = stock::float_bits ( one.at.x );
		uint32_t sortable = ( bits & 0x80000000u ) ? ~bits : bits | 0x80000000u;

		keys.push ( ( static_cast < uint64_t > ( one.mesh ) << 32 ) | sortable );
		order.push ( i );
		widest = stock::max ( widest, stock::max ( one.agent.radius, 0.0f ) );

	}

	stock::sort_by_keys ( keys, order );

	for ( int32_t a = 0; a < order.count ( ); a++ ) {

		navigating_walker& first = walkers [ order [ a ] ];
		float first_radius = stock::max ( first.agent.radius, 0.0f );

		for ( int32_t b = a + 1; b < order.count ( ); b++ ) {

			navigating_walker& second = walkers [ order [ b ] ];

			if ( second.mesh != first.mesh || second.at.x - first.at.x >= first_radius + widest )
				break;

			float dx = second.at.x - first.at.x;
			float dz = second.at.z - first.at.z;
			float dy = second.at.y - first.at.y;
			float both = first_radius + stock::max ( second.agent.radius, 0.0f );

			if ( stock::abs ( dy ) >= stock::max ( first.agent.height, second.agent.height ) || dx * dx + dz * dz >= both * both )
				continue;

			float apart = stock::sqrt ( dx * dx + dz * dz );
			float overlap = both - apart;
			stock::vector3 away = apart > NAVIGATING_APART ? stock::vector3 { dx / apart, 0.0f, dz / apart } : stock::vector3 { 1.0f, 0.0f, 0.0f };
			bool first_going = first.agent.state == lathe::NAV_AGENT_MOVING;
			bool second_going = second.agent.state == lathe::NAV_AGENT_MOVING;
			float first_share = first_going == second_going ? 0.5f : first_going ? 1.0f : 0.0f;
			float second_share = 1.0f - first_share;

			first.push = first.push - away * ( overlap * first_share );
			second.push = second.push + away * ( overlap * second_share );

			if ( first_going && second_going && first.agent.velocity.x * second.agent.velocity.x + first.agent.velocity.z * second.agent.velocity.z < 0.0f ) {

				first.push = first.push + navigating_right ( first.agent.velocity ) * ( overlap * NAVIGATING_SIDESTEP );
				second.push = second.push + navigating_right ( second.agent.velocity ) * ( overlap * NAVIGATING_SIDESTEP );

			}

			bool shared = stock::bytes_equal ( &first.agent.target, &second.agent.target, sizeof ( first.agent.target ) );

			first.crowd = stock::max ( first.crowd, both );
			second.crowd = stock::max ( second.crowd, both );
			first.queued = first.queued || ( first_going && shared && second.agent.state == lathe::NAV_AGENT_ARRIVED );
			second.queued = second.queued || ( second_going && shared && first.agent.state == lathe::NAV_AGENT_ARRIVED );

		}

	}

	for ( navigating_walker& one : walkers ) {

		if ( !one.placed || one.mesh < 0 || one.agent.leap != lathe::NAV_WAY_WALK || ( one.push.x == 0.0f && one.push.z == 0.0f ) )
			continue;

		stock::vector3 ended;
		int32_t polygon = navigation::queries_move ( meshes [ one.mesh ].view, one.polygon, one.at, one.at + one.push, navigating_table ( one ), ended );

		if ( polygon >= 0 ) {

			one.polygon = polygon;
			one.at = ended;

		}

		navigating_settle ( meshes [ one.mesh ].view, one );

	}

}

void play::navigating_ahead ( const stock::list < navigating_mesh >& meshes, stock::list < navigating_walker >& walkers, float step ) {

	stock::list < uint64_t > keys;
	stock::list < int32_t > order;
	float widest = 0.0f;
	float fastest = 0.0f;
	float farthest = 0.0f;

	for ( const navigating_walker& one : walkers ) {

		if ( !one.placed || one.mesh < 0 )
			continue;

		const lathe::vector3& moving = one.agent.velocity;

		widest = stock::max ( widest, one.agent.radius + stock::max ( one.agent.room, 0.0f ) );
		fastest = stock::max ( fastest, stock::sqrt ( moving.x * moving.x + moving.z * moving.z ) );
		farthest = stock::max ( farthest, one.agent.ahead );

	}

	if ( !( farthest > 0.0f ) || !( fastest > 0.0f ) )
		return;

	float cell = widest * 2.0f + fastest * 2.0f * stock::min ( farthest, NAVIGATING_AHEAD_MOST );

	if ( !stock::is_finite ( cell ) || !( cell > 0.0f ) )
		return;

	auto place = [ & ] ( float at ) {

		return static_cast < int64_t > ( stock::floor ( stock::clamp ( at / cell, -4000000.0f, 4000000.0f ) ) ) + 4194304;

	};

	auto key = [ & ] ( int32_t mesh, int64_t z, int64_t x ) {

		return ( static_cast < uint64_t > ( mesh & 0xFFFF ) << 48 ) | ( static_cast < uint64_t > ( z ) << 24 ) | static_cast < uint64_t > ( x );

	};

	for ( int32_t i = 0; i < walkers.count ( ); i++ ) {

		if ( !walkers [ i ].placed || walkers [ i ].mesh < 0 )
			continue;

		keys.push ( key ( walkers [ i ].mesh, place ( walkers [ i ].at.z ), place ( walkers [ i ].at.x ) ) );
		order.push ( i );

	}

	stock::sort_by_keys ( keys, order );

	for ( int32_t i = 0; i < order.count ( ); i++ )
		keys [ i ] = key ( walkers [ order [ i ] ].mesh, place ( walkers [ order [ i ] ].at.z ), place ( walkers [ order [ i ] ].at.x ) );

	for ( navigating_walker& one : walkers ) {

		int32_t count = navigating_corners ( one );

		if ( !one.placed || one.mesh < 0 || !( one.agent.ahead > 0.0f ) || one.agent.state != lathe::NAV_AGENT_MOVING || one.agent.corner >= count )
			continue;

		if ( one.agent.corner > 0 && navigating_jump ( meshes [ one.mesh ].view, navigating_corner ( one, one.agent.corner - 1 ), navigating_corner ( one, one.agent.corner ) ) >= 0 )
			continue;

		int64_t x = place ( one.at.x );
		int64_t z = place ( one.at.z );

		for ( int64_t row = z - 1; row <= z + 1; row++ ) {

			uint64_t last = key ( one.mesh, row, x + 1 );
			uint64_t first = key ( one.mesh, row, x - 1 );
			int32_t low = 0;
			int32_t high = keys.count ( );

			while ( low < high ) {

				int32_t middle = ( low + high ) / 2;

				if ( keys [ middle ] < first )
					low = middle + 1;
				else
					high = middle;

			}

			for ( int32_t i = low; i < keys.count ( ) && keys [ i ] <= last; i++ )
				if ( &walkers [ order [ i ] ] != &one )
					navigating_dodge ( one, walkers [ order [ i ] ], step );

		}

		float size = stock::length ( one.push );
		float most = stock::max ( one.agent.speed, 0.0f ) * NAVIGATING_AHEAD_PACE * step;

		if ( size > most )
			one.push = one.push * ( most / size );

	}

}

void play::navigating_dodge ( navigating_walker& walker, const navigating_walker& other, float step ) {

	const lathe::vector3& mine = walker.agent.velocity;
	const lathe::vector3& theirs = other.agent.velocity;
	float px = other.at.x - walker.at.x;
	float pz = other.at.z - walker.at.z;
	float vx = mine.x - theirs.x;
	float vz = mine.z - theirs.z;
	float pace = vx * vx + vz * vz;
	float own = mine.x * mine.x + mine.z * mine.z;
	float room = stock::max ( walker.agent.radius, 0.0f ) + stock::max ( other.agent.radius, 0.0f ) + stock::max ( walker.agent.room, 0.0f );
	bool moves = other.agent.state == lathe::NAV_AGENT_MOVING;
	bool shared = stock::bytes_equal ( &walker.agent.target, &other.agent.target, sizeof ( walker.agent.target ) );

	if ( !( pace > NAVIGATING_APART ) || !( own > NAVIGATING_APART ) || stock::abs ( other.at.y - walker.at.y ) >= stock::max ( walker.agent.height, other.agent.height ) || ( shared && !moves ) )
		return;

	float when = ( px * vx + pz * vz ) / pace;

	if ( !( when > 0.0f ) || when > stock::min ( walker.agent.ahead, NAVIGATING_AHEAD_MOST ) )
		return;

	float cx = px - vx * when;
	float cz = pz - vz * when;
	float near = stock::sqrt ( cx * cx + cz * cz );

	if ( !( near < room ) )
		return;

	stock::vector3 right = navigating_right ( mine );
	float side = cx * right.x + cz * right.z;
	float turn = side > room * 0.1f ? -1.0f : 1.0f;
	float share = moves && other.agent.ahead > 0.0f ? 0.5f : 1.0f;

	walker.push = walker.push + right * ( turn * share * ( room - near ) * step / stock::max ( when, step * 4.0f ) );

}

stock::vector3 play::navigating_right ( lathe::vector3 velocity ) {

	float size = stock::sqrt ( velocity.x * velocity.x + velocity.z * velocity.z );

	if ( !( size > 0.0f ) )
		return stock::vector3 ( );

	return { -velocity.z / size, 0.0f, velocity.x / size };

}

void play::navigating_settle ( const navigation::mesh_view& view, navigating_walker& walker ) {

	lathe::nav_agent_3d& agent = walker.agent;
	int32_t count = navigating_corners ( walker );

	if ( agent.more || agent.state != lathe::NAV_AGENT_MOVING || walker.crowd <= 0.0f || count == 0 || view.polygon_count == 0 )
		return;

	stock::vector3 last = navigating_corner ( walker, count - 1 );
	float dx = last.x - walker.at.x;
	float dz = last.z - walker.at.z;
	float enough = stock::max ( agent.stopping, 0.0f ) + walker.crowd + NAVIGATING_CROWD_SLACK;

	if ( !walker.queued && dx * dx + dz * dz > enough * enough )
		return;

	agent.state = lathe::NAV_AGENT_ARRIVED;
	agent.velocity = lathe::vector3 ( );

}

void play::navigating_agents ( world::world& in, float step, const stock::list < navigating_mesh >& meshes ) {

	stock::list < world::entity > found;
	stock::list < navigating_walker > walkers;
	navigation::route_search search;

	navigating_sorted ( in, in.types.nav_agent_3d, found );

	if ( found.empty ( ) )
		return;

	walkers.resize ( found.count ( ) );

	for ( int32_t i = 0; i < found.count ( ); i++ ) {

		navigating_walker& walker = walkers [ i ];
		lathe::nav_agent_3d& agent = walker.agent;
		world::store_handle handle;

		walker.one = found [ i ];
		stock::bytes_copy ( &agent, world::world_read ( in, walker.one, in.types.nav_agent_3d ), sizeof ( agent ) );
		walker.at = stock::rough ( drawing_place ( in, walker.one ).position );
		walker.at.y -= stock::is_finite ( agent.lift ) ? agent.lift : 0.0f;
		walker.began = walker.at;
		walker.mesh = navigating_mesh_of ( agent, meshes );
		stock::bytes_copy ( &handle, &agent.path, 8 );
		walker.stored = world::store_bytes ( in.data, handle );
		walker.stored_count = walker.stored ? world::store_size ( in.data, handle ) / 12 : 0;

		if ( walker.mesh >= 0 ) {

			const navigation::mesh_view& view = meshes [ walker.mesh ].view;
			int32_t count = navigating_corners ( walker );
			bool between = agent.state == lathe::NAV_AGENT_MOVING && agent.corner > 0 && agent.corner < count;
			int32_t crossed = between ? navigating_jump ( view, navigating_corner ( walker, agent.corner - 1 ), navigating_corner ( walker, agent.corner ) ) : -1;

			walker.leaping = crossed >= 0 && agent.leap != lathe::NAV_WAY_WALK ? view.polygons [ crossed ].way : lathe::NAV_WAY_WALK;

			bool flying = crossed >= 0 && ( agent.going || walker.leaping != lathe::NAV_WAY_WALK );

			agent.leap = lathe::NAV_WAY_WALK;

			walker.priced = navigating_costs ( in, walker.one, view, walker.costs );
			walker.placed = flying || navigating_place_on ( view, walker );

		}

		if ( !walker.placed ) {

			agent.velocity = lathe::vector3 ( );
			agent.state = agent.going ? lathe::NAV_AGENT_BLOCKED : lathe::NAV_AGENT_IDLE;

			continue;

		}

		const navigation::mesh_view& view = meshes [ walker.mesh ].view;

		if ( walker.leaping != lathe::NAV_WAY_WALK ) {

			agent.priced = meshes [ walker.mesh ].rebuilt ? NAVIGATING_PLAN_AGAIN : agent.priced;
			navigating_walk ( view, walker, step );

			continue;

		}

		if ( !agent.going ) {

			agent.state = lathe::NAV_AGENT_IDLE;
			navigating_brake ( view, walker, step );

			continue;

		}

		uint32_t priced = walker.priced ? static_cast < uint32_t > ( stock::hash_bytes ( walker.costs, sizeof ( walker.costs ) ) ) | 1u : 0;
		bool stale = !stock::bytes_equal ( &agent.target, &agent.planned, sizeof ( agent.target ) ) || priced != agent.priced;

		agent.priced = priced;
		bool lost = agent.state == lathe::NAV_AGENT_MOVING && navigating_corners ( walker ) == 0;

		if ( meshes [ walker.mesh ].rebuilt || agent.state == lathe::NAV_AGENT_IDLE || stale || lost || navigating_onward ( view, walker ) )
			navigating_plan ( view, search, walker, meshes [ walker.mesh ].around );

		if ( agent.state == lathe::NAV_AGENT_MOVING )
			navigating_walk ( view, walker, step );
		else
			navigating_brake ( view, walker, step );

	}

	navigating_ahead ( meshes, walkers, step );
	navigating_separate ( meshes, walkers );

	for ( navigating_walker& walker : walkers )
		navigating_write ( in, walker );

}

void play::navigating_write ( world::world& in, navigating_walker& walker ) {

	lathe::nav_agent_3d& agent = walker.agent;

	if ( walker.path_changed ) {

		world::store_handle handle;

		stock::bytes_copy ( &handle, &agent.path, 8 );
		world::store_put ( in.data, handle, walker.path.data ( ), walker.path.count ( ) * 12 );
		stock::bytes_copy ( &agent.path, &handle, 8 );

	}

	uint8_t* cell = world::world_write ( in, walker.one, in.types.nav_agent_3d );

	if ( cell )
		stock::bytes_copy ( cell, &agent, sizeof ( agent ) );

	if ( !walker.placed )
		return;

	float flat = agent.velocity.x * agent.velocity.x + agent.velocity.z * agent.velocity.z;
	bool turning = agent.face && flat > NAVIGATING_TURN_LEAST * NAVIGATING_TURN_LEAST;

	if ( walker.at == walker.began && !turning )
		return;

	float lift = stock::is_finite ( agent.lift ) ? agent.lift : 0.0f;
	stock::vector3d at = { static_cast < double > ( walker.at.x ), static_cast < double > ( walker.at.y ) + static_cast < double > ( lift ), static_cast < double > ( walker.at.z ) };
	float half = 0.5f * stock::atan2 ( agent.velocity.x, agent.velocity.z );
	stock::quaternion turn = { 0.0f, stock::sin ( half ), 0.0f, stock::cos ( half ) };

	navigating_place ( in, walker.one, at, turning ? &turn : nullptr );

}

void play::navigating_place ( world::world& in, world::entity one, stock::vector3d at, const stock::quaternion* turn ) {

	world::entity above = world::hierarchy_parent ( in, one );
	stock::vector3d position = at;
	stock::quaternion rotation = turn ? *turn : stock::quaternion ( );

	if ( above.valid ( ) ) {

		world::placed_transform parent = drawing_place ( in, above );
		stock::quaternion back = stock::conjugate ( parent.rotation );
		stock::vector3 offset = stock::rotate ( back, stock::relative ( at, parent.position ) );
		stock::vector3 sizes = { parent.scale.x != 0.0f ? parent.scale.x : 1.0f, parent.scale.y != 0.0f ? parent.scale.y : 1.0f, parent.scale.z != 0.0f ? parent.scale.z : 1.0f };

		position = stock::precise ( stock::vector3 { offset.x / sizes.x, offset.y / sizes.y, offset.z / sizes.z } );
		rotation = stock::normalize ( back * rotation );

	}

	uint8_t* cell = world::world_has ( in, one, in.types.position ) ? world::world_write ( in, one, in.types.position ) : world::world_add ( in, one, in.types.position );

	if ( cell )
		stock::bytes_copy ( cell, &position, 24 );

	if ( !turn )
		return;

	cell = world::world_has ( in, one, in.types.rotation ) ? world::world_write ( in, one, in.types.rotation ) : world::world_add ( in, one, in.types.rotation );

	if ( cell )
		stock::bytes_copy ( cell, &rotation, 16 );

}

bool play::navigating_path ( const world::world& in, world::entity agent, stock::list < stock::vector3 >& out ) {

	lathe::nav_agent_3d read;
	world::store_handle handle;

	out.clear ( );

	if ( in.types.nav_agent_3d < 0 || !world::world_has ( in, agent, in.types.nav_agent_3d ) )
		return false;

	stock::bytes_copy ( &read, world::world_read ( in, agent, in.types.nav_agent_3d ), sizeof ( read ) );
	stock::bytes_copy ( &handle, &read.path, 8 );

	const uint8_t* bytes = world::store_bytes ( in.data, handle );
	int32_t count = bytes ? world::store_size ( in.data, handle ) / 12 : 0;

	out.resize ( count );

	if ( count > 0 )
		stock::bytes_copy ( out.data ( ), bytes, count * 12 );

	return count > 0;

}