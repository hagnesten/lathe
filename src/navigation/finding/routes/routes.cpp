#include "navigation/finding/routes/routes.h"
#include "navigation/meshes/queries/queries.h"
#include "stock/math/scalar/scalar.h"

bool navigation::routes_find ( const mesh_view& in, route_search& search, stock::vector3 from, stock::vector3 to, stock::vector3 reach, const float* costs, path_result& out, bool& more ) {

	const float width = mesh_tile_width ( in.settings );
	closest_hit start;
	closest_hit end;

	more = false;

	if ( stock::length ( to - from ) < width * ROUTES_FAR || in.room_count == 0 )
		return paths_find ( in, search.near, from, to, reach, costs, out );

	out.found = false;
	out.cost = 0.0f;
	out.corridor.clear ( );
	out.corners.clear ( );

	if ( !queries_closest ( in, from, reach, nullptr, start ) || !queries_closest ( in, to, reach, costs, end ) )
		return false;

	if ( !routes_rooms ( in, search, start.polygon, start.point, end.polygon, end.point, costs ) )
		return false;

	int32_t goal = end.polygon;
	stock::vector3 aim = end.point;
	stock::vector3 last = start.point;
	float gone = 0.0f;

	search.rooms.fill ( in.room_count, 0 );
	routes_allow ( in, in.polygons [ start.polygon ].room, search.rooms );

	for ( int32_t d : search.doors ) {

		const mesh_door& door = in.doors [ d ];

		gone += stock::length ( door.at - last );
		last = door.at;

		if ( gone >= width * ROUTES_STEP && in.polygons [ door.polygon ].kind == MESH_POLYGON_GROUND ) {

			goal = door.polygon;
			aim = door.at;
			more = true;

			break;

		}

		routes_allow ( in, door.to, search.rooms );

	}

	out.start = start.polygon;
	out.end = goal;
	out.from = start.point;
	out.to = aim;

	if ( !paths_corridor ( in, search.near, start.polygon, start.point, goal, aim, costs, out.corridor, out.cost, search.rooms.data ( ) ) )
		return false;

	paths_pull ( in, start.point, aim, out.corridor, out.corners );
	out.found = true;

	return true;

}

void navigation::routes_allow ( const mesh_view& in, int32_t room, stock::list < uint8_t >& out ) {

	if ( room < 0 || room >= in.room_count )
		return;

	const mesh_room& one = in.rooms [ room ];

	out [ room ] = 1;

	for ( int32_t d = 0; d < one.count; d++ )
		out [ in.doors [ one.first + d ].to ] = 1;

}

bool navigation::routes_rooms ( const mesh_view& in, route_search& search, int32_t start, stock::vector3 from, int32_t end, stock::vector3 to, const float* costs ) {

	path_search& far = search.far;
	int32_t first = in.polygons [ start ].room;
	int32_t last = in.polygons [ end ].room;
	float least = paths_least_cost ( in, costs );

	search.doors.clear ( );

	if ( first == last )
		return true;

	if ( far.nodes.count ( ) < in.room_count )
		far.nodes.resize ( in.room_count );

	if ( search.entered.count ( ) < in.room_count )
		search.entered.resize ( in.room_count );

	far.stamp++;

	auto before = [ ] ( const path_open& a, const path_open& b ) {

		return a.total < b.total || ( a.total == b.total && a.polygon < b.polygon );

	};

	path_node& begin = far.nodes [ first ];

	begin.cost = 0.0f;
	begin.parent = PATHS_NONE;
	begin.stamp = far.stamp;
	begin.closed = false;
	begin.at = from;
	search.entered [ first ] = MESH_NONE;
	far.open.clear ( );
	far.open.push ( path_open { stock::length ( to - from ) * least, first }, before );

	while ( !far.open.empty ( ) ) {

		path_open top = far.open.pop ( before );
		path_node& here = far.nodes [ top.polygon ];
		const mesh_room& room = in.rooms [ top.polygon ];

		if ( top.polygon == last )
			break;

		if ( here.closed )
			continue;

		here.closed = true;

		float own = stock::max ( paths_cost_of ( in, costs, room.polygon ), least );

		for ( int32_t d = 0; d < room.count; d++ ) {

			const mesh_door& door = in.doors [ room.first + d ];

			if ( paths_cost_of ( in, costs, in.rooms [ door.to ].polygon ) <= 0.0f )
				continue;

			path_node& there = far.nodes [ door.to ];
			float reached = here.cost + stock::length ( door.at - here.at ) * own;

			if ( there.stamp == far.stamp && reached >= there.cost )
				continue;

			there.cost = reached;
			there.parent = top.polygon;
			there.stamp = far.stamp;
			there.closed = false;
			there.at = door.at;
			search.entered [ door.to ] = room.first + d;
			far.open.push ( path_open { reached + stock::length ( to - door.at ) * least, door.to }, before );

		}

	}

	if ( far.nodes [ last ].stamp != far.stamp )
		return false;

	for ( int32_t at = last; at != first && search.doors.count ( ) <= in.room_count; at = far.nodes [ at ].parent )
		search.doors.push ( search.entered [ at ] );

	for ( int32_t i = 0, j = search.doors.count ( ) - 1; i < j; i++, j-- )
		stock::swap ( search.doors [ i ], search.doors [ j ] );

	return true;

}