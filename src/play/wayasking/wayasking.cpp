#include "play/wayasking/wayasking.h"
#include "jobs/gang/gang.h"
#include "navigation/meshes/queries/queries.h"
#include "play/navigating/navigating.h"
#include "stock/math/scalar/scalar.h"
#include "world/cells/cells.h"

void play::wayasking_ways ( world::world& in, const lathe::way_ask* list, int32_t count, lathe::way_found* out, lathe::vector3* corners, int32_t most, jobs::pool* workers ) {

	stock::list < world::entity > all;
	stock::list < wayasking_mesh > meshes;
	navigation::route_search searches [ GANG_MOST ];
	jobs::gang gang;

	if ( in.types.nav_mesh_3d < 0 || count <= 0 )
		return;

	navigating_sorted ( in, in.types.nav_mesh_3d, all );

	for ( world::entity one : all ) {

		wayasking_mesh made;

		made.one = one;

		if ( navigating_view ( in, one, made.view ) )
			meshes.push ( made );

	}

	if ( meshes.empty ( ) )
		return;

	jobs::gang_add ( gang, count, WAYASKING_GRAIN );
	jobs::gang_run ( gang, workers, [ & ] ( int32_t, int32_t block, int32_t who ) {

		int32_t end = stock::min ( ( block + 1 ) * WAYASKING_GRAIN, count );

		for ( int32_t i = block * WAYASKING_GRAIN; i < end; i++ ) {

			int32_t mesh = wayasking_mesh_of ( in, meshes, list [ i ] );

			if ( mesh >= 0 )
				wayasking_one ( in, meshes [ mesh ].view, searches [ who ], list [ i ], out [ i ], count == 1 ? corners : nullptr, most );

		}

	} );

}

int32_t play::wayasking_mesh_of ( const world::world& in, const stock::list < wayasking_mesh >& meshes, const lathe::way_ask& ask ) {

	world::entity named = world::cells_link ( in, ask.mesh );
	lathe::nav_agent_3d agent;
	int32_t best = -1;

	if ( !world::cells_read ( in, world::cells_link ( in, ask.who ), in.types.nav_agent_3d, agent ) ) {

		agent.radius = ask.radius;
		agent.height = ask.height;

	}

	named = named.valid ( ) ? named : world::cells_link ( in, agent.mesh );

	for ( int32_t i = 0; i < meshes.count ( ); i++ ) {

		if ( named.valid ( ) && meshes [ i ].one == named )
			return i;

		if ( navigating_fits ( agent, meshes [ i ].view.settings, best >= 0 ? &meshes [ best ].view.settings : nullptr ) )
			best = i;

	}

	return named.valid ( ) ? -1 : best;

}

void play::wayasking_one ( const world::world& in, const navigation::mesh_view& view, navigation::route_search& search, const lathe::way_ask& ask, lathe::way_found& out, lathe::vector3* corners, int32_t most ) {

	const stock::vector3 reach = { NAVIGATING_REACH, view.settings.agent_height, NAVIGATING_REACH };
	const stock::vector3 from = { ask.from.x, ask.from.y, ask.from.z };
	const stock::vector3 to = { ask.to.x, ask.to.y, ask.to.z };
	float own [ SOURCES_AREAS ];
	const float* costs = navigating_costs ( in, world::cells_link ( in, ask.who ), view, own ) ? own : view.costs;
	navigation::closest_hit start;

	if ( ask.kind == lathe::way_kind::NEAREST ) {

		out.found = navigation::queries_closest ( view, from, reach, costs, start );
		out.at = { start.point.x, start.point.y, start.point.z };
		out.length = stock::length ( start.point - from );

		return;

	}

	if ( !navigation::queries_closest ( view, from, reach, nullptr, start ) )
		return;

	if ( ask.kind == lathe::way_kind::STRAIGHT ) {

		navigation::surface_hit hit;

		if ( !navigation::queries_ray ( view, start.polygon, start.point, to, costs, hit ) )
			return;

		stock::vector3 stopped = hit.hit ? hit.point : to;

		if ( hit.polygon >= 0 )
			stopped.y = navigation::queries_height ( view, hit.polygon, stopped );

		out.found = !hit.hit;
		out.at = { stopped.x, stopped.y, stopped.z };
		out.length = stock::length ( stopped - start.point );

		return;

	}

	navigation::closest_hit end;
	navigation::path_result found;

	if ( !navigation::queries_closest ( view, to, reach, costs, end ) || !navigation::routes_rooms ( view, search, start.polygon, start.point, end.polygon, end.point, costs ) )
		return;

	if ( !navigation::paths_find ( view, search.near, from, to, reach, costs, found ) )
		return;

	out.found = true;
	out.corners = found.corners.count ( );
	out.at = { found.to.x, found.to.y, found.to.z };

	for ( int32_t i = 0; i < found.corners.count ( ); i++ ) {

		const stock::vector3& corner = found.corners [ i ];

		if ( i > 0 )
			out.length += stock::length ( corner - found.corners [ i - 1 ] );

		if ( corners && i < most )
			corners [ i ] = { corner.x, corner.y, corner.z };

	}

}