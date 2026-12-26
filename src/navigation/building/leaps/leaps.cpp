#include "navigation/building/leaps/leaps.h"
#include "navigation/meshes/queries/queries.h"
#include "stock/math/scalar/scalar.h"

bool navigation::leaps_find ( mesh& of, const source_set& sources, const physics::tree& index, const stock::list < leap_place >& dirty, bool all, const stock::list < jump >& before ) {

	mesh_view view = mesh_view_of ( of );
	stock::list < jump > made;
	leap_work work;
	int32_t margin = leaps_margin ( of.settings, of.leaps );

	if ( margin < 0 )
		return false;

	work.view = &view;
	work.sources = &sources;
	work.index = &index;
	work.faces.resize ( sources.solids.count ( ) );

	for ( const mesh_range& range : of.ranges ) {

		uint64_t key = leaps_key ( range.x, range.z );
		bool again = all;

		for ( const leap_place& one : dirty )
			again = again || ( stock::abs ( one.x - range.x ) <= margin && stock::abs ( one.z - range.z ) <= margin );

		for ( int32_t i = 0; i < before.count ( ) && !again; i++ )
			if ( before [ i ].key == key )
				made.push ( before [ i ] );

		if ( again )
			leaps_tile ( work, of.leaps, range, made );

	}

	of.jumps.add ( made.data ( ), made.count ( ) );

	return !made.empty ( );

}

uint64_t navigation::leaps_key ( int32_t x, int32_t z ) {

	return static_cast < uint64_t > ( static_cast < uint32_t > ( x ) ) << 32 | static_cast < uint32_t > ( z );

}

float navigation::leaps_reach ( const leap_kind& kind, float radius ) {

	return kind.across + radius * 2.0f + stock::max ( kind.up, kind.down );

}

int32_t navigation::leaps_margin ( const mesh_settings& settings, const leap_set& kinds ) {

	float width = mesh_tile_width ( settings );
	float most = -1.0f;

	for ( const leap_kind& kind : kinds.kinds )
		if ( kind.way != SOURCES_WAY_WALK )
			most = stock::max ( most, leaps_reach ( kind, settings.agent_radius ) * ( LEAPS_WORTH + 1.0f ) );

	return most > 0.0f && width > 0.0f ? stock::floor_to_int32 ( most / width ) + 1 : -1;

}

void navigation::leaps_tile ( leap_work& work, const leap_set& kinds, const mesh_range& range, stock::list < jump >& out ) {

	int32_t first = out.count ( );

	for ( int32_t p = range.first; p < range.first + range.count; p++ ) {

		const mesh_polygon& one = work.view->polygons [ p ];
		uint32_t joined = 0;

		for ( int32_t l = 0; l < one.links_count; l++ ) {

			const mesh_link& link = work.view->links [ one.links_first + l ];

			if ( link.kind != MESH_LINK_JUMP && link.edge >= 0 && link.edge < 32 )
				joined |= 1u << link.edge;

		}

		for ( int32_t e = 0; e < one.count; e++ )
			if ( ( joined >> e & 1u ) == 0 )
				leaps_edge ( work, kinds, range, p, e, first, out );

	}

}

void navigation::leaps_edge ( leap_work& work, const leap_set& kinds, const mesh_range& range, int32_t polygon, int32_t edge, int32_t first, stock::list < jump >& out ) {

	const mesh_view& view = *work.view;
	const mesh_polygon& one = view.polygons [ polygon ];
	stock::vector3 a = queries_corner ( view, polygon, edge );
	stock::vector3 b = queries_corner ( view, polygon, ( edge + 1 ) % one.count );
	stock::vector3 along = { b.x - a.x, 0.0f, b.z - a.z };
	float wide = stock::length ( along );

	if ( wide < view.settings.cell_size * 2.0f )
		return;

	stock::vector3 outward = { along.z / wide, 0.0f, -along.x / wide };
	stock::vector3 middle = one.middle - a;

	if ( outward.x * middle.x + outward.z * middle.z > 0.0f )
		outward = outward * -1.0f;

	for ( int32_t k = 0; k < SOURCES_LEAPS; k++ ) {

		const leap_kind& kind = kinds.kinds [ k ];

		if ( kind.way == SOURCES_WAY_WALK || kind.area == SOURCES_AREA_NONE )
			continue;

		float every = stock::max ( kind.every, view.settings.cell_size );
		int32_t count = stock::max ( stock::floor_to_int32 ( wide / every ), 1 );

		for ( int32_t i = 0; i < count; i++ ) {

			stock::vector3 from = a + ( b - a ) * ( ( static_cast < float > ( i ) + 0.5f ) / static_cast < float > ( count ) );
			stock::vector3 to;
			bool near = false;

			from.y = queries_height ( view, polygon, from );

			if ( !leaps_try ( work, kind, polygon, from, outward, to ) )
				continue;

			jump made;

			made.from = kind.way == SOURCES_WAY_CLIMB ? to : from;
			made.to = kind.way == SOURCES_WAY_CLIMB ? from : to;
			made.both_ways = false;
			made.area = static_cast < uint8_t > ( kind.area );
			made.key = leaps_key ( range.x, range.z );
			made.kind = static_cast < uint8_t > ( k + 1 );
			made.way = static_cast < uint8_t > ( kind.way );

			for ( int32_t j = first; j < out.count ( ) && !near; j++ )
				near = out [ j ].kind == made.kind && stock::length ( out [ j ].from - made.from ) < every * LEAPS_APART && stock::length ( out [ j ].to - made.to ) < every * LEAPS_APART;

			if ( !near )
				out.push ( made );

		}

	}

}

bool navigation::leaps_try ( leap_work& work, const leap_kind& kind, int32_t polygon, stock::vector3 from, stock::vector3 outward, stock::vector3& landing ) {

	const mesh_view& view = *work.view;
	const mesh_settings& settings = view.settings;
	const float climb = settings.climb + settings.cell_height;
	const float highest = kind.way == SOURCES_WAY_JUMP ? kind.up : -climb;
	const float lowest = kind.way == SOURCES_WAY_CLIMB ? -kind.up : -kind.down;
	const float most = kind.across + settings.agent_radius * 2.0f;
	const float step = stock::max ( settings.cell_size, 0.01f );
	stock::vector3 nudge = { MESH_TOUCH, 0.0f, MESH_TOUCH };

	for ( float away = stock::max ( settings.agent_radius, step ); away <= most; away += step ) {

		stock::vector3 at = from + outward * away;
		int32_t end = QUERIES_NONE;
		float best = 0.0f;

		queries_polygons_in_tiles ( view, at - nudge, at + nudge, work.near_by );

		for ( int32_t tried : work.near_by ) {

			if ( tried == polygon || !queries_inside ( view, tried, at ) )
				continue;

			float height = queries_height ( view, tried, at );
			float rise = height - from.y;

			if ( rise > highest || rise < lowest || ( end != QUERIES_NONE && height <= best ) )
				continue;

			end = tried;
			best = height;

		}

		if ( end == QUERIES_NONE )
			continue;

		landing = { at.x, best, at.z };

		bool rising = kind.way == SOURCES_WAY_CLIMB;
		stock::vector3 start = rising ? landing : from;
		stock::vector3 finish = rising ? from : landing;

		if ( leaps_walks ( work, rising ? end : polygon, start, rising ? polygon : end, finish, stock::length ( landing - from ) * LEAPS_WORTH ) )
			return false;

		if ( leaps_clear ( work, kind.way, start, finish ) )
			return true;

	}

	return false;

}

bool navigation::leaps_walks ( leap_work& work, int32_t start, stock::vector3 from, int32_t end, stock::vector3 to, float most ) {

	const mesh_view& view = *work.view;
	path_search& search = work.search;

	if ( start == end )
		return true;

	if ( search.nodes.count ( ) < view.polygon_count )
		search.nodes.resize ( view.polygon_count );

	search.stamp++;

	auto before = [ ] ( const path_open& a, const path_open& b ) {

		return a.total < b.total || ( a.total == b.total && a.polygon < b.polygon );

	};

	path_node& first = search.nodes [ start ];

	first.cost = 0.0f;
	first.stamp = search.stamp;
	first.closed = false;
	first.at = from;
	search.open.clear ( );
	search.open.push ( path_open { 0.0f, start }, before );

	while ( !search.open.empty ( ) ) {

		path_open top = search.open.pop ( before );
		path_node& here = search.nodes [ top.polygon ];
		const mesh_polygon& one = view.polygons [ top.polygon ];

		if ( here.closed )
			continue;

		here.closed = true;

		if ( top.polygon == end && here.cost + stock::length ( to - here.at ) <= most )
			return true;

		for ( int32_t l = 0; l < one.links_count; l++ ) {

			const mesh_link& link = view.links [ one.links_first + l ];
			stock::vector3 at = queries_on_segment ( here.at, link.left, link.right );
			float reached = here.cost + stock::length ( at - here.at );

			if ( link.to < 0 || link.to >= view.polygon_count || reached > most )
				continue;

			path_node& there = search.nodes [ link.to ];

			if ( there.stamp == search.stamp && ( there.closed || reached >= there.cost ) )
				continue;

			there.cost = reached;
			there.stamp = search.stamp;
			there.closed = false;
			there.at = at;
			search.open.push ( path_open { reached, link.to }, before );

		}

	}

	return false;

}

uint32_t navigation::leaps_way ( uint32_t way, stock::vector3 from, stock::vector3 to ) {

	if ( way != SOURCES_WAY_DROP && way != SOURCES_WAY_CLIMB )
		return way;

	return to.y > from.y ? SOURCES_WAY_CLIMB : SOURCES_WAY_DROP;

}

stock::vector3 navigation::leaps_at ( uint32_t way, stock::vector3 from, stock::vector3 to, float share ) {

	stock::vector3 across = { to.x - from.x, 0.0f, to.z - from.z };
	float flat = stock::length ( across );
	float rise = to.y - from.y;
	float high = stock::abs ( rise );
	float gone = stock::clamp ( share, 0.0f, 1.0f );

	if ( way == SOURCES_WAY_JUMP ) {

		float hop = flat * LEAPS_HOP + high * 0.5f;

		return from + ( to - from ) * gone + stock::vector3 { 0.0f, 4.0f * hop * gone * ( 1.0f - gone ), 0.0f };

	}

	if ( ( way != SOURCES_WAY_DROP && way != SOURCES_WAY_CLIMB ) || !( flat + high > LEAPS_FLAT ) )
		return from + ( to - from ) * gone;

	float passed = gone * ( flat + high );
	float first = way == SOURCES_WAY_DROP ? flat : high;
	float over = stock::min ( passed, first ) / stock::max ( first, LEAPS_FLAT );
	float after = stock::max ( passed - first, 0.0f ) / stock::max ( flat + high - first, LEAPS_FLAT );
	float side = way == SOURCES_WAY_DROP ? over : after;
	float up = way == SOURCES_WAY_DROP ? after : over;

	return { from.x + across.x * side, from.y + rise * up, from.z + across.z * side };

}

bool navigation::leaps_clear ( leap_work& work, uint32_t way, stock::vector3 from, stock::vector3 to ) {

	const mesh_settings& settings = work.view->settings;
	stock::vector3 across = { to.x - from.x, 0.0f, to.z - from.z };
	float flat = stock::length ( across );
	float radius = settings.agent_radius * LEAPS_WIDE;
	float low = settings.climb + settings.cell_height + LEAPS_LIFT;
	float high = stock::max ( settings.agent_height - LEAPS_LIFT, low );
	stock::vector3 side = flat > LEAPS_FLAT ? stock::vector3 { across.z / flat * radius, 0.0f, -across.x / flat * radius } : stock::vector3 { radius, 0.0f, 0.0f };
	stock::vector3 tall = { 0.0f, stock::max ( high, low ), 0.0f };
	physics::bounds room;

	for ( int32_t i = 0; i <= LEAPS_STEPS; i++ ) {

		stock::vector3 at = leaps_at ( way, from, to, static_cast < float > ( i ) / LEAPS_STEPS );

		room = physics::bounds_add ( room, at - stock::vector3 { radius, 0.0f, radius } );
		room = physics::bounds_add ( room, at + stock::vector3 { radius, 0.0f, radius } + tall );

	}

	work.solids.clear ( );
	physics::tree_query ( *work.index, room, work.solids );

	if ( work.solids.empty ( ) )
		return true;

	stock::vector3 last = from;

	for ( int32_t i = 1; i <= LEAPS_STEPS; i++ ) {

		stock::vector3 next = leaps_at ( way, from, to, static_cast < float > ( i ) / LEAPS_STEPS );

		for ( int32_t l = 0; l < LEAPS_LINES * LEAPS_LINES; l++ ) {

			float up = low + ( high - low ) * static_cast < float > ( l % LEAPS_LINES ) / static_cast < float > ( LEAPS_LINES - 1 );
			stock::vector3 shift = side * static_cast < float > ( l / LEAPS_LINES - 1 ) + stock::vector3 { 0.0f, up, 0.0f };

			if ( !leaps_line_clear ( work, last + shift, next + shift ) )
				return false;

		}

		if ( !leaps_line_clear ( work, next + stock::vector3 { 0.0f, low, 0.0f }, next + stock::vector3 { 0.0f, high, 0.0f } ) )
			return false;

		last = next;

	}

	return true;

}

bool navigation::leaps_line_clear ( leap_work& work, stock::vector3 from, stock::vector3 to ) {

	physics::bounds room = physics::bounds_add ( physics::bounds_add ( physics::bounds ( ), from ), to );

	for ( int32_t i : work.solids ) {

		const source& one = work.sources->solids [ i ];

		if ( !physics::bounds_overlap ( one.box, room ) )
			continue;

		leap_faces& faces = work.faces [ i ];

		if ( !faces.read )
			sources_triangles ( *work.sources, one, faces.corners );

		faces.read = true;

		for ( int32_t c = 0; c + 2 < faces.corners.count ( ); c += 3 )
			if ( leaps_crosses ( from, to, faces.corners [ c ], faces.corners [ c + 1 ], faces.corners [ c + 2 ] ) )
				return false;

	}

	return true;

}

bool navigation::leaps_crosses ( stock::vector3 from, stock::vector3 to, stock::vector3 a, stock::vector3 b, stock::vector3 c ) {

	stock::vector3 along = to - from;
	stock::vector3 first = b - a;
	stock::vector3 second = c - a;
	stock::vector3 over = stock::cross ( along, second );
	float facing = stock::dot ( first, over );

	if ( stock::abs ( facing ) < 1.0e-12f )
		return false;

	stock::vector3 start = from - a;
	float u = stock::dot ( start, over ) / facing;

	if ( u < 0.0f || u > 1.0f )
		return false;

	stock::vector3 across = stock::cross ( start, first );
	float v = stock::dot ( along, across ) / facing;

	if ( v < 0.0f || u + v > 1.0f )
		return false;

	float share = stock::dot ( second, across ) / facing;

	return share >= 0.0f && share <= 1.0f;

}