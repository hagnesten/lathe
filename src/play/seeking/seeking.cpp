#include "play/seeking/seeking.h"
#include "play/characters/characters.h"
#include "play/navigating/navigating.h"
#include "play/sensing/sensing.h"
#include "play/tilewalking/tilewalking.h"
#include "navigation/finding/reaches/reaches.h"
#include "navigation/meshes/queries/queries.h"
#include "stock/math/positions/positions.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "world/cells/cells.h"
#include "world/links/transforms/transforms.h"

void play::seeking_step ( world::world& in, float step ) {

	stock::list < world::entity > spots;

	if ( in.types.nav_spot < 0 )
		return;

	characters_gather ( in, in.types.nav_spot, spots );

	for ( world::entity one : spots ) {

		lathe::nav_spot now;

		if ( !world::cells_read ( in, one, in.types.nav_spot, now ) )
			continue;

		bool gone = now.holder.valid ( ) && !world::cells_link ( in, now.holder ).valid ( );

		if ( !gone && !( now.left > 0.0f ) )
			continue;

		now.left = stock::max ( now.left - step, 0.0f );

		if ( gone )
			now.leave ( );

		world::cells_write ( in, one, in.types.nav_spot, now );

	}

}

world::entity play::seeking_mesh ( world::world& in ) {

	world::entity best;
	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;
	uint64_t least = 0;

	if ( in.types.nav_mesh_3d < 0 )
		return best;

	world::query_add ( all, in.types.nav_mesh_3d, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			uint64_t key = navigating_key ( in, chunk.ids [ r ] );
			navigation::mesh_view tried;

			if ( ( best.valid ( ) && key >= least ) || !navigating_view ( in, chunk.ids [ r ], tried ) )
				continue;

			best = chunk.ids [ r ];
			least = key;

		}

	}

	return best;

}

void play::seeking_begin ( world::world& in, world::entity one, seeking_ground& out ) {

	stock::vector3 self = sensing_place ( in, one );
	lathe::nav_agent_3d agent;
	lathe::nav_agent_2d flat;

	out = seeking_ground ( );

	if ( world::cells_read ( in, one, in.types.nav_agent_2d, flat ) ) {

		int32_t cell = 0;

		out.kind = seeking_kind::NOWHERE;
		out.ground = tilewalking_ground_of ( in, flat, out.grounds );

		if ( out.ground < 0 || !out.grounds [ out.ground ].usable || !tilewalking_cell ( out.grounds [ out.ground ], static_cast < double > ( self.x ), static_cast < double > ( self.y ), cell ) )
			return;

		seeking_flood ( out.grounds [ out.ground ], cell, out.reached );
		out.kind = seeking_kind::TILES;

		return;

	}

	if ( !world::cells_read ( in, one, in.types.nav_agent_3d, agent ) )
		return;

	world::entity mesh = world::cells_link ( in, agent.mesh );
	navigation::closest_hit from;

	out.kind = seeking_kind::NOWHERE;
	mesh = mesh.valid ( ) ? mesh : seeking_mesh ( in );
	self.y -= agent.lift;

	if ( !mesh.valid ( ) || !navigating_view ( in, mesh, out.view ) )
		return;

	if ( !navigation::queries_closest ( out.view, self, { NAVIGATING_REACH, out.view.settings.agent_height, NAVIGATING_REACH }, nullptr, from ) )
		return;

	float costs [ SOURCES_AREAS ];
	bool priced = navigating_costs ( in, one, out.view, costs );

	navigation::reaches_fill ( out.view, from.polygon, priced ? costs : nullptr, out.reached );
	out.kind = seeking_kind::MESH;

}

void play::seeking_flood ( const tilewalking_ground& ground, int32_t from, stock::list < uint8_t >& out ) {

	int32_t across = static_cast < int32_t > ( ground.map.width );
	int32_t total = across * static_cast < int32_t > ( ground.map.height );
	stock::list < int32_t > waiting;

	if ( total <= 0 || total > TILEWALKING_CELLS_MOST || from < 0 || from >= total )
		return;

	out.fill ( total, 0 );
	out [ from ] = 1;
	waiting.push ( from );

	for ( int32_t i = 0; i < waiting.count ( ); i++ ) {

		int32_t was_x = waiting [ i ] % across;
		int32_t was_y = waiting [ i ] / across;

		for ( int32_t n = 0; n < 9; n++ ) {

			int32_t x = was_x;
			int32_t y = was_y;

			if ( !tiling_neighbor ( ground.map, n / 3, n % 3, x, y ) || !tilewalking_open ( ground, x, y ) )
				continue;

			int32_t cell = y * across + x;
			bool corner = !tiling_hex ( ground.map ) && x != was_x && y != was_y;

			if ( corner || out [ cell ] )
				continue;

			out [ cell ] = 1;
			waiting.push ( cell );

		}

	}

}

bool play::seeking_stands ( const seeking_ground& ground, stock::vector3& at ) {

	if ( ground.kind == seeking_kind::FREE )
		return true;

	if ( ground.kind == seeking_kind::TILES ) {

		int32_t cell = 0;

		return tilewalking_cell ( ground.grounds [ ground.ground ], static_cast < double > ( at.x ), static_cast < double > ( at.y ), cell ) && cell < ground.reached.count ( ) && ground.reached [ cell ];

	}

	if ( ground.kind != seeking_kind::MESH )
		return false;

	navigation::closest_hit closest;
	const stock::vector3 reach = { ground.view.settings.cell_size * 2.0f, ground.view.settings.agent_height * 1.5f, ground.view.settings.cell_size * 2.0f };

	if ( !navigation::queries_closest ( ground.view, at, reach, nullptr, closest ) || !ground.reached [ closest.polygon ] )
		return false;

	at = closest.point;

	return true;

}

bool play::seeking_near ( const seeking_ground& ground, stock::vector3 at ) {

	if ( ground.kind == seeking_kind::FREE )
		return true;

	if ( ground.kind == seeking_kind::MESH ) {

		navigation::closest_hit closest;

		return navigation::queries_closest ( ground.view, at, { NAVIGATING_REACH, ground.view.settings.agent_height, NAVIGATING_REACH }, nullptr, closest ) && ground.reached [ closest.polygon ];

	}

	int32_t cell = 0;

	if ( ground.kind != seeking_kind::TILES || !tilewalking_cell ( ground.grounds [ ground.ground ], static_cast < double > ( at.x ), static_cast < double > ( at.y ), cell ) || cell >= ground.reached.count ( ) )
		return false;

	const tiling_map& map = ground.grounds [ ground.ground ].map;
	int32_t across = static_cast < int32_t > ( map.width );

	if ( ground.reached [ cell ] )
		return true;

	for ( int32_t n = 0; n < 9; n++ ) {

		int32_t x = cell % across;
		int32_t y = cell / across;

		if ( tiling_neighbor ( map, n / 3, n % 3, x, y ) && x >= 0 && y >= 0 && x < across && y < static_cast < int32_t > ( map.height ) && ground.reached [ y * across + x ] )
			return true;

	}

	return false;

}

bool play::seeking_find ( world::world& in, world::entity one, const mind_node& how, const stock::list < world::entity >& others, lathe::mind& now ) {

	stock::vector3 self = sensing_place ( in, one );
	world::entity about = world::cells_link ( in, now.about );
	stock::vector3 aim = about.valid ( ) ? sensing_place ( in, about ) : stock::vector3 { now.goal.x, now.goal.y, now.goal.z };
	stock::vector3 middle = how.word == "about" || how.word == "goal" ? aim : self;
	lathe::senses senses;
	seeking_ground ground;
	seeking_place best;
	bool found = false;
	bool flat = in.types.nav_agent_2d >= 0 && world::world_has ( in, one, in.types.nav_agent_2d );
	uint32_t layers = world::cells_read ( in, one, in.types.senses, senses ) ? senses.layers : 0xFFFFFFFFu;
	float eyes = flat ? 0.0f : SEEKING_EYES;
	float span = stock::max ( how.most * 2.0f, 0.1f );
	stock::vector3 goal = { now.goal.x, now.goal.y, now.goal.z };

	middle = how.word == "goal" ? goal : middle;
	seeking_begin ( in, one, ground );

	for ( int32_t ring = 0; ring < SEEKING_RINGS; ring++ ) {

		float radius = how.least + ( how.most - how.least ) * static_cast < float > ( ring ) / static_cast < float > ( SEEKING_RINGS - 1 );

		for ( int32_t way = 0; way < SEEKING_WAYS; way++ ) {

			float turn = SENSING_TURN * ( static_cast < float > ( way ) + ( ring % 2 ) * 0.5f ) / static_cast < float > ( SEEKING_WAYS );
			float x = stock::cos ( turn ) * radius;
			float y = stock::sin ( turn ) * radius;
			seeking_place made;

			made.at = middle + ( flat ? stock::vector3 { x, y, 0.0f } : stock::vector3 { x, 0.0f, y } );

			if ( !seeking_stands ( ground, made.at ) )
				continue;

			made.score = how.near_self * ( 1.0f - stock::min ( stock::length ( made.at - self ) / span, 1.0f ) );
			made.score += how.near_about * ( 1.0f - stock::min ( stock::length ( made.at - aim ) / span, 1.0f ) );

			if ( how.apart != 0.0f ) {

				float nearest = SEEKING_APART;

				for ( world::entity other : others )
					if ( !( other == one ) && !( other == about ) )
						nearest = stock::min ( nearest, stock::length ( sensing_place ( in, other ) - made.at ) );

				made.score += how.apart * nearest / SEEKING_APART;

			}

			float highest = made.score + stock::max ( how.hidden, 0.0f );

			if ( found && highest <= best.score )
				continue;

			if ( how.hidden != 0.0f ) {

				stock::vector3 up = { 0.0f, eyes, 0.0f };

				made.score += sensing_clear ( in, made.at + up, aim + up, one, about, layers, flat ) ? 0.0f : how.hidden;

			}

			if ( found && made.score <= best.score )
				continue;

			best = made;
			found = true;

		}

	}

	if ( found )
		now.goal = { best.at.x, best.at.y, best.at.z };

	return found;

}

bool play::seeking_take ( world::world& in, world::entity one, const mind_node& how, lathe::mind& now ) {

	stock::list < world::entity > spots;
	stock::vector3 self = sensing_place ( in, one );
	seeking_ground ground;
	world::entity best;
	float least = how.most;

	if ( in.types.nav_spot < 0 )
		return false;

	seeking_begin ( in, one, ground );
	characters_gather ( in, in.types.nav_spot, spots );

	for ( world::entity each : spots ) {

		lathe::nav_spot spot;

		if ( !world::cells_read ( in, each, in.types.nav_spot, spot ) || !( how.word.empty ( ) || how.word == world::cells_text ( in, spot.kind ) ) )
			continue;

		bool mine = spot.holder.valid ( ) && world::cells_link ( in, spot.holder ) == one;
		float away = stock::length ( sensing_place ( in, each ) - self );

		if ( ( !mine && !spot.free ( ) ) || away > least || !seeking_near ( ground, sensing_place ( in, each ) ) )
			continue;

		best = each;
		least = away;

	}

	lathe::nav_spot* taken = best.valid ( ) ? world::cells_edit < lathe::nav_spot > ( in, best, in.types.nav_spot ) : nullptr;

	if ( !taken || !taken->take ( world::cells_entity ( one ) ) )
		return false;

	stock::vector3 at = sensing_place ( in, best );

	now.goal = { at.x, at.y, at.z };
	seeking_leave ( in, one, best );

	return true;

}

void play::seeking_leave ( world::world& in, world::entity one, world::entity but ) {

	stock::list < world::entity > spots;

	if ( in.types.nav_spot < 0 )
		return;

	characters_gather ( in, in.types.nav_spot, spots );

	for ( world::entity each : spots ) {

		lathe::nav_spot spot;

		if ( each == but || !world::cells_read ( in, each, in.types.nav_spot, spot ) || !spot.holder.valid ( ) || !( world::cells_link ( in, spot.holder ) == one ) )
			continue;

		spot.leave ( );
		world::cells_write ( in, each, in.types.nav_spot, spot );

	}

}

bool play::seeking_holds ( world::world& in, world::entity one ) {

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	if ( in.types.nav_spot < 0 )
		return false;

	world::query_add ( all, in.types.nav_spot, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::nav_spot spot;

			if ( world::cells_read ( in, chunk.ids [ r ], in.types.nav_spot, spot ) && spot.holder.valid ( ) && world::cells_link ( in, spot.holder ) == one )
				return true;

		}

	}

	return false;

}