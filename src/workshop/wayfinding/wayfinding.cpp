#include "workshop/wayfinding/wayfinding.h"
#include "navigation/building/leaps/leaps.h"
#include "workshop/journal/journal.h"
#include "play/sensing/sensing.h"
#include "play/winging/winging.h"
#include "world/cells/cells.h"
#include "play/navigating/navigating.h"
#include "play/drawing/drawing.h"
#include "navigation/meshes/queries/queries.h"
#include "navigation/finding/paths/paths.h"
#include "world/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void workshop::wayfinding_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "navigation_create",
			.title = "Create navigation mesh",
			.description = "Makes an entity named Navigation mesh with a nav_mesh_3d for agents 0.4 meters wide and two meters tall, and bakes it from the scene's static colliders and solids so the walkable ground shows in the scene view at once. It is selected and is one step.",
			.menu = "Entity/Navigation/Navigation mesh",
			.keywords = "navigation navmesh nav mesh path pathfinding agent walkable ground ai bake add new",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = wayfinding_create,
			.arguments = { { .name = "parent", .kind = argument_kind::ENTITY, .tip = "The entity to make it under, as @id; none for the top", .fallback = "none" } }
		},
		{
			.name = "navigation_bake",
			.title = "Bake navigation mesh",
			.description = "Builds a nav_mesh_3d again from the scene as it stands, or every one in the scene, so the mesh in the scene view and the one the game starts with fit the scene. It is one step.",
			.menu = "Entity/Navigation/Bake navigation",
			.keywords = "navigation navmesh nav mesh bake build rebuild update walkable",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = wayfinding_bake,
			.arguments = { { .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the nav_mesh_3d, as @id; none bakes every one in the scene", .fallback = "none" } }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::wayfinding_create ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t parent = actions_id ( given.get ( "parent" ) );
	uint64_t id = journal_create ( *at.doc );

	if ( !journal_set ( *at.doc, id, "name.value", "\"Navigation mesh\"" ) || !journal_add ( *at.doc, id, "nav_mesh_3d" ) )
		return false;

	if ( parent && !journal_move ( *at.doc, id, parent, 0 ) )
		return false;

	int32_t polygons = wayfinding_bake_one ( *at.doc, journal_entity ( *at.doc, id ) );

	if ( polygons < 0 ) {

		out.message = stock::text ( "the navigation mesh could not be baked" );

		return false;

	}

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "made a navigation mesh of " ).number ( polygons ).add ( polygons == 1 ? " polygon" : " polygons" ).get ( ) );

	return true;

}

bool workshop::wayfinding_bake ( action_context& at, const action_values& given, action_result& out ) {

	world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	stock::list < world::entity > meshes;
	int32_t total = 0;

	if ( id ) {

		world::entity one = journal_entity ( *at.doc, id );

		if ( !one.valid ( ) || in.types.nav_mesh_3d < 0 || !world::world_has ( in, one, in.types.nav_mesh_3d ) ) {

			out.message = stock::text ( "the entity has no nav_mesh_3d" );

			return false;

		}

		meshes.push ( one );

	} else {

		wayfinding_meshes ( in, journal_span ( *at.doc ), meshes );

	}

	if ( meshes.empty ( ) ) {

		out.message = stock::text ( "there is no nav_mesh_3d in the scene; Entity, Navigation mesh makes one" );

		return false;

	}

	for ( world::entity one : meshes ) {

		int32_t made = wayfinding_bake_one ( *at.doc, one );

		if ( made < 0 ) {

			out.message = stock::text ( "a navigation mesh could not be baked" );

			return false;

		}

		total += made;

	}

	stock::writer said;

	said.add ( "baked " ).number ( meshes.count ( ) ).add ( meshes.count ( ) == 1 ? " navigation mesh, " : " navigation meshes, " ).number ( total ).add ( total == 1 ? " polygon" : " polygons" );
	out.message = stock::text ( said.get ( ) );

	return true;

}

int32_t workshop::wayfinding_bake_one ( document& doc, world::entity one ) {

	world::world& in = *doc.in;
	stock::text before = journal_capture ( in, one, in.types.nav_mesh_3d );
	navigation::mesh_view view;

	play::navigating_build ( in, one, true );
	journal_record ( doc, world::scene_key ( in, one ), in.types.nav_mesh_3d, before, "Bake navigation mesh" );

	if ( !play::navigating_view ( in, one, view ) )
		return -1;

	int32_t ground = 0;

	for ( int32_t p = 0; p < view.polygon_count; p++ )
		if ( view.polygons [ p ].kind == MESH_POLYGON_GROUND )
			ground++;

	return ground;

}

void workshop::wayfinding_meshes ( const world::world& in, uint32_t scene, stock::list < world::entity >& out ) {

	out.clear ( );

	if ( in.types.nav_mesh_3d < 0 )
		return;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) && world::world_has ( in, one, in.types.nav_mesh_3d ) && world::scene_within ( in, one, scene ) )
			out.push ( one );

	}

}

void workshop::wayfinding_overlay ( const world::world& in, world::entity chosen, const double* eye, float distance, stock::list < graphics::mesh_line >& lines, stock::list < graphics::mesh_line >& over ) {

	navigation::mesh_view view;

	if ( !chosen.valid ( ) )
		return;

	if ( in.types.nav_agent_3d >= 0 && world::world_has ( in, chosen, in.types.nav_agent_3d ) )
		wayfinding_path ( in, chosen, eye, over );

	wayfinding_senses ( in, chosen, eye, over );

	stock::list < stock::vector3 > flown;
	lathe::nav_flyer_3d flyer;

	if ( play::winging_path ( in, chosen, flown ) && world::cells_read ( in, chosen, in.types.nav_flyer_3d, flyer ) && flyer.going ) {

		const float color [ 4 ] = { 1.0f, 0.82f, 0.3f, 0.95f };
		stock::vector3 last = stock::rough ( play::drawing_place ( in, chosen ).position );

		for ( int32_t i = stock::max ( flyer.corner, 0 ); i < flown.count ( ); i++ ) {

			wayfinding_segment ( over, eye, last, flown [ i ], 0.0f, color );
			last = flown [ i ];

		}

	}

	if ( in.types.nav_mesh_3d < 0 || !world::world_has ( in, chosen, in.types.nav_mesh_3d ) || !play::navigating_view ( in, chosen, view ) )
		return;

	wayfinding_mesh ( view, eye, wayfinding_spacing ( view, distance ), lines );

	int32_t drawn = 0;

	for ( int32_t index = 0; in.types.nav_agent_3d >= 0 && index < in.entities.slots.count ( ) && drawn < WAYFINDING_PATHS_MOST; index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		lathe::nav_agent_3d agent;
		world::entity named;

		if ( !one.valid ( ) || !world::world_has ( in, one, in.types.nav_agent_3d ) )
			continue;

		stock::bytes_copy ( &agent, world::world_read ( in, one, in.types.nav_agent_3d ), sizeof ( agent ) );
		stock::bytes_copy ( &named, &agent.mesh, 8 );

		if ( !( ( named.valid ( ) ? named : wayfinding_mesh_of ( in, agent ) ) == chosen ) )
			continue;

		wayfinding_path ( in, one, eye, over );
		drawn++;

	}

}

void workshop::wayfinding_arc ( stock::list < graphics::mesh_line >& out, const double* eye, stock::vector3 at, stock::vector3 ahead, stock::vector3 side, float radius, float half, const float* color ) {

	stock::vector3 last = at + ( ahead * stock::cos ( -half ) + side * stock::sin ( -half ) ) * radius;

	for ( int32_t i = 1; i <= WAYFINDING_ARC_STEPS; i++ ) {

		float turn = half * ( 2.0f * static_cast < float > ( i ) / static_cast < float > ( WAYFINDING_ARC_STEPS ) - 1.0f );
		stock::vector3 next = at + ( ahead * stock::cos ( turn ) + side * stock::sin ( turn ) ) * radius;

		wayfinding_segment ( out, eye, last, next, 0.0, color );
		last = next;

	}

}

void workshop::wayfinding_senses ( const world::world& in, world::entity chosen, const double* eye, stock::list < graphics::mesh_line >& out ) {

	const float sight [ 4 ] = { 0.45f, 0.8f, 1.0f, 0.8f };
	const float near [ 4 ] = { 0.45f, 0.8f, 1.0f, 0.4f };
	const float kept [ 4 ] = { 1.0f, 0.6f, 0.2f, 0.9f };
	const float free [ 4 ] = { 0.4f, 0.9f, 0.5f, 0.9f };
	world::placed_transform placed = play::drawing_place ( in, chosen );
	stock::vector3 at = stock::rough ( placed.position );
	lathe::nav_spot spot;
	lathe::senses senses;

	if ( world::cells_read ( in, chosen, in.types.nav_spot, spot ) )
		wayfinding_arc ( out, eye, at, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, spot.radius, SENSING_TURN * 0.5f, spot.free ( ) ? free : kept );

	if ( !world::cells_read ( in, chosen, in.types.senses, senses ) )
		return;

	stock::vector3 ahead = stock::rotate ( placed.rotation, senses.flat ? stock::vector3 { 1.0f, 0.0f, 0.0f } : stock::vector3 { 0.0f, 0.0f, -1.0f } );
	stock::vector3 side = stock::rotate ( placed.rotation, senses.flat ? stock::vector3 { 0.0f, 1.0f, 0.0f } : stock::vector3 { 1.0f, 0.0f, 0.0f } );
	stock::vector3 eyes = at + stock::vector3 { 0.0f, senses.height, 0.0f };
	float half = stock::clamp ( senses.angle * 0.5f, 0.0f, SENSING_TURN * 0.5f );
	stock::list < lathe::sensed > known;

	wayfinding_arc ( out, eye, eyes, ahead, side, senses.sight, half, sight );
	wayfinding_arc ( out, eye, at, ahead, side, senses.around, SENSING_TURN * 0.5f, near );

	if ( half < SENSING_TURN * 0.5f ) {

		wayfinding_segment ( out, eye, eyes, eyes + ( ahead * stock::cos ( half ) + side * stock::sin ( half ) ) * senses.sight, 0.0, sight );
		wayfinding_segment ( out, eye, eyes, eyes + ( ahead * stock::cos ( half ) - side * stock::sin ( half ) ) * senses.sight, 0.0, sight );

	}

	play::sensing_known ( in, chosen, known );

	for ( const lathe::sensed& one : known )
		wayfinding_segment ( out, eye, eyes, { one.place.x, one.place.y, one.place.z }, 0.0, one.how == lathe::SENSE_SEEN ? free : kept );

}

float workshop::wayfinding_spacing ( const navigation::mesh_view& view, float distance ) {

	float spacing = view.settings.cell_size > 0.0f ? view.settings.cell_size : 0.2f;
	float wanted = distance * WAYFINDING_FILL_PIXELS;
	double reach = 0.0;

	for ( int32_t p = 0; p < view.polygon_count; p++ ) {

		const navigation::mesh_polygon& one = view.polygons [ p ];
		float least = 0.0f;
		float most = 0.0f;

		if ( one.kind != MESH_POLYGON_GROUND || one.count < 3 )
			continue;

		for ( int32_t c = 0; c < one.count; c++ ) {

			float z = navigation::queries_corner ( view, p, c ).z;

			least = c == 0 ? z : stock::min ( least, z );
			most = c == 0 ? z : stock::max ( most, z );

		}

		reach += static_cast < double > ( most - least );

	}

	while ( spacing < WAYFINDING_SPACING_MOST && ( spacing < wanted || reach / static_cast < double > ( spacing ) > WAYFINDING_FILL_MOST ) )
		spacing *= 2.0f;

	return spacing;

}

void workshop::wayfinding_mesh ( const navigation::mesh_view& view, const double* eye, float spacing, stock::list < graphics::mesh_line >& out ) {

	const float fill [ 4 ] = { 0.2f, 0.62f, 0.95f, 0.4f };
	const float inner [ 4 ] = { 0.24f, 0.66f, 0.98f, 0.55f };
	const float outer [ 4 ] = { 0.45f, 0.84f, 1.0f, 1.0f };
	const float jumps [ 4 ] = { 0.98f, 0.62f, 0.22f, 0.95f };

	for ( int32_t p = 0; p < view.polygon_count; p++ ) {

		const navigation::mesh_polygon& one = view.polygons [ p ];

		if ( one.kind == MESH_POLYGON_JUMP ) {

			wayfinding_jump ( view, p, eye, jumps, out );

			continue;

		}

		if ( one.count < 3 )
			continue;

		wayfinding_hatch ( view, p, eye, spacing, fill, out );

		for ( int32_t c = 0; c < one.count; c++ ) {

			int32_t neighbor = MESH_NONE;

			for ( int32_t l = 0; l < one.links_count; l++ ) {

				const navigation::mesh_link& link = view.links [ one.links_first + l ];

				if ( link.kind != MESH_LINK_JUMP && link.edge == c )
					neighbor = link.to;

			}

			if ( neighbor != MESH_NONE && neighbor < p )
				continue;

			wayfinding_segment ( out, eye, navigation::queries_corner ( view, p, c ), navigation::queries_corner ( view, p, ( c + 1 ) % one.count ), WAYFINDING_LIFT, neighbor == MESH_NONE ? outer : inner );

		}

	}

}

void workshop::wayfinding_hatch ( const navigation::mesh_view& view, int32_t polygon, const double* eye, float spacing, const float* color, stock::list < graphics::mesh_line >& out ) {

	const navigation::mesh_polygon& one = view.polygons [ polygon ];
	float least = 0.0f;
	float most = 0.0f;

	for ( int32_t c = 0; c < one.count; c++ ) {

		float z = navigation::queries_corner ( view, polygon, c ).z;

		least = c == 0 ? z : stock::min ( least, z );
		most = c == 0 ? z : stock::max ( most, z );

	}

	int64_t first = stock::ceil_to_int64 ( least / spacing );
	int64_t last = stock::floor_to_int64 ( most / spacing );

	for ( int64_t row = first; row <= last; row++ ) {

		float z = static_cast < float > ( row ) * spacing;
		stock::vector3 ends [ 2 ];
		int32_t found = 0;

		for ( int32_t c = 0; c < one.count && found < 2; c++ ) {

			stock::vector3 a = navigation::queries_corner ( view, polygon, c );
			stock::vector3 b = navigation::queries_corner ( view, polygon, ( c + 1 ) % one.count );
			bool crosses = ( a.z <= z && z < b.z ) || ( b.z <= z && z < a.z );

			if ( !crosses )
				continue;

			float t = ( z - a.z ) / ( b.z - a.z );

			ends [ found ] = { a.x + ( b.x - a.x ) * t, a.y + ( b.y - a.y ) * t, z };
			found++;

		}

		if ( found == 2 && ends [ 0 ].x != ends [ 1 ].x )
			wayfinding_segment ( out, eye, ends [ 0 ], ends [ 1 ], WAYFINDING_LIFT, color );

	}

}

void workshop::wayfinding_jump ( const navigation::mesh_view& view, int32_t polygon, const double* eye, const float* color, stock::list < graphics::mesh_line >& out ) {

	if ( view.polygons [ polygon ].count < 2 )
		return;

	stock::vector3 from = navigation::queries_corner ( view, polygon, 0 );
	stock::vector3 to = navigation::queries_corner ( view, polygon, 1 );
	float rise = stock::max ( WAYFINDING_JUMP_RISE, stock::length ( to - from ) * 0.25f );
	uint32_t way = navigation::leaps_way ( view.polygons [ polygon ].way, from, to );
	stock::vector3 last = from;

	for ( int32_t i = 1; i <= WAYFINDING_JUMP_STEPS; i++ ) {

		float t = static_cast < float > ( i ) / static_cast < float > ( WAYFINDING_JUMP_STEPS );
		stock::vector3 next = navigation::leaps_at ( way, from, to, t );

		if ( way == lathe::NAV_WAY_WALK )
			next.y += rise * 4.0f * t * ( 1.0f - t );

		wayfinding_segment ( out, eye, last, next, WAYFINDING_LIFT, color );
		last = next;

	}

}

void workshop::wayfinding_path ( const world::world& in, world::entity one, const double* eye, stock::list < graphics::mesh_line >& out ) {

	const float color [ 4 ] = { 1.0f, 0.82f, 0.3f, 0.95f };
	lathe::nav_agent_3d agent;
	stock::list < stock::vector3 > corners;
	int32_t from = 0;

	stock::bytes_copy ( &agent, world::world_read ( in, one, in.types.nav_agent_3d ), sizeof ( agent ) );

	stock::vector3 feet = stock::rough ( play::drawing_place ( in, one ).position );

	feet.y -= stock::is_finite ( agent.lift ) ? agent.lift : 0.0f;

	if ( play::navigating_path ( in, one, corners ) ) {

		from = stock::min ( stock::max ( agent.corner, 0 ), corners.count ( ) - 1 );

	} else if ( agent.going ) {

		navigation::mesh_view view;
		navigation::path_search search;
		navigation::path_result found;
		const stock::vector3 target = { agent.target.x, agent.target.y, agent.target.z };
		world::entity mesh = wayfinding_mesh_of ( in, agent );

		if ( mesh.valid ( ) && play::navigating_view ( in, mesh, view ) ) {

			const stock::vector3 reach = { NAVIGATING_REACH, view.settings.agent_height, NAVIGATING_REACH };

			if ( navigation::paths_find ( view, search, feet, target, reach, nullptr, found ) )
				corners.add ( found.corners.data ( ), found.corners.count ( ) );

		}

		from = corners.count ( ) > 1 ? 1 : 0;

	}

	if ( corners.empty ( ) )
		return;

	stock::vector3 last = feet;

	for ( int32_t i = from; i < corners.count ( ); i++ ) {

		wayfinding_segment ( out, eye, last, corners [ i ], WAYFINDING_LIFT, color );
		last = corners [ i ];

	}

	const stock::vector3 marks [ 2 ] = { { WAYFINDING_MARK, 0.0f, WAYFINDING_MARK }, { WAYFINDING_MARK, 0.0f, -WAYFINDING_MARK } };

	for ( const stock::vector3& mark : marks )
		wayfinding_segment ( out, eye, last - mark, last + mark, WAYFINDING_LIFT, color );

}

world::entity workshop::wayfinding_mesh_of ( const world::world& in, const lathe::nav_agent_3d& agent ) {

	world::entity named;
	world::entity best;
	uint64_t best_key = 0;
	navigation::mesh_settings held;
	navigation::mesh_view view;

	stock::bytes_copy ( &named, &agent.mesh, 8 );

	if ( in.types.nav_mesh_3d < 0 )
		return best;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( !one.valid ( ) || !world::world_has ( in, one, in.types.nav_mesh_3d ) || ( named.valid ( ) && !( one == named ) ) || !play::navigating_view ( in, one, view ) )
			continue;

		uint64_t key = world::scene_key ( in, one );

		bool fits = play::navigating_fits ( agent, view.settings, best.valid ( ) ? &held : nullptr );
		bool same = best.valid ( ) && !fits && !play::navigating_fits ( agent, held, &view.settings );

		if ( fits || ( same && key < best_key ) ) {

			best = one;
			best_key = key;
			held = view.settings;

		}

	}

	return best;

}

void workshop::wayfinding_segment ( stock::list < graphics::mesh_line >& out, const double* eye, stock::vector3 from, stock::vector3 to, double lift, const float* color ) {

	graphics::mesh_line made;
	const double starts [ 3 ] = { static_cast < double > ( from.x ), static_cast < double > ( from.y ) + lift, static_cast < double > ( from.z ) };
	const double ends [ 3 ] = { static_cast < double > ( to.x ), static_cast < double > ( to.y ) + lift, static_cast < double > ( to.z ) };

	for ( int32_t i = 0; i < 3; i++ ) {

		made.from [ i ] = static_cast < float > ( starts [ i ] - eye [ i ] );
		made.to [ i ] = static_cast < float > ( ends [ i ] - eye [ i ] );

	}

	for ( int32_t i = 0; i < 4; i++ )
		made.color [ i ] = color [ i ];

	out.push ( made );

}