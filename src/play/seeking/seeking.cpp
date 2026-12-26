#include "play/seeking/seeking.h"
#include "play/characters/characters.h"
#include "play/navigating/navigating.h"
#include "play/sensing/sensing.h"
#include "play/tilewalking/tilewalking.h"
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

bool play::seeking_stands ( world::world& in, world::entity one, stock::vector3& at ) {

	lathe::nav_agent_3d agent;
	lathe::nav_agent_2d flat;

	if ( world::cells_read ( in, one, in.types.nav_agent_2d, flat ) ) {

		stock::list < tilewalking_ground > grounds;
		int32_t ground = tilewalking_ground_of ( in, flat, grounds );
		int32_t cell = 0;

		if ( ground < 0 || !grounds [ ground ].usable || !tilewalking_cell ( grounds [ ground ], static_cast < double > ( at.x ), static_cast < double > ( at.y ), cell ) )
			return false;

		int32_t width = static_cast < int32_t > ( grounds [ ground ].map.width );

		return width > 0 && tilewalking_open ( grounds [ ground ], cell % width, cell / width );

	}

	if ( !world::cells_read ( in, one, in.types.nav_agent_3d, agent ) )
		return true;

	world::entity mesh = world::cells_link ( in, agent.mesh );
	navigation::mesh_view view;

	if ( !mesh.valid ( ) ) {

		world::query all;
		world::query_walk walk;
		world::query_chunk chunk;
		uint64_t least = 0;

		if ( in.types.nav_mesh_3d < 0 )
			return false;

		world::query_add ( all, in.types.nav_mesh_3d, world::query_access::READ );

		while ( world::query_next ( in, all, walk, chunk ) ) {

			for ( int32_t r = 0; r < chunk.count; r++ ) {

				uint64_t key = navigating_key ( in, chunk.ids [ r ] );
				navigation::mesh_view tried;

				if ( ( mesh.valid ( ) && key >= least ) || !navigating_view ( in, chunk.ids [ r ], tried ) )
					continue;

				mesh = chunk.ids [ r ];
				least = key;

			}

		}

	}

	if ( !mesh.valid ( ) || !navigating_view ( in, mesh, view ) )
		return false;

	navigation::closest_hit closest;
	const stock::vector3 reach = { view.settings.cell_size * 2.0f, view.settings.agent_height * 1.5f, view.settings.cell_size * 2.0f };

	if ( !navigation::queries_closest ( view, at, reach, nullptr, closest ) )
		return false;

	at = closest.point;

	return true;

}

bool play::seeking_find ( world::world& in, world::entity one, const mind_node& how, const stock::list < world::entity >& others, lathe::mind& now ) {

	stock::vector3 self = sensing_place ( in, one );
	world::entity about = world::cells_link ( in, now.about );
	stock::vector3 aim = about.valid ( ) ? sensing_place ( in, about ) : stock::vector3 { now.goal.x, now.goal.y, now.goal.z };
	stock::vector3 middle = how.word == "about" || how.word == "goal" ? aim : self;
	lathe::senses senses;
	seeking_place best;
	bool found = false;
	bool flat = in.types.nav_agent_2d >= 0 && world::world_has ( in, one, in.types.nav_agent_2d );
	uint32_t layers = world::cells_read ( in, one, in.types.senses, senses ) ? senses.layers : 0xFFFFFFFFu;
	float eyes = flat ? 0.0f : SEEKING_EYES;
	float span = stock::max ( how.most * 2.0f, 0.1f );
	stock::vector3 goal = { now.goal.x, now.goal.y, now.goal.z };

	middle = how.word == "goal" ? goal : middle;

	for ( int32_t ring = 0; ring < SEEKING_RINGS; ring++ ) {

		float radius = how.least + ( how.most - how.least ) * static_cast < float > ( ring ) / static_cast < float > ( SEEKING_RINGS - 1 );

		for ( int32_t way = 0; way < SEEKING_WAYS; way++ ) {

			float turn = SENSING_TURN * ( static_cast < float > ( way ) + ( ring % 2 ) * 0.5f ) / static_cast < float > ( SEEKING_WAYS );
			float x = stock::cos ( turn ) * radius;
			float y = stock::sin ( turn ) * radius;
			seeking_place made;

			made.at = middle + ( flat ? stock::vector3 { x, y, 0.0f } : stock::vector3 { x, 0.0f, y } );

			if ( !seeking_stands ( in, one, made.at ) )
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
	world::entity best;
	float least = how.most;

	if ( in.types.nav_spot < 0 )
		return false;

	characters_gather ( in, in.types.nav_spot, spots );

	for ( world::entity each : spots ) {

		lathe::nav_spot spot;

		if ( !world::cells_read ( in, each, in.types.nav_spot, spot ) || !( how.word.empty ( ) || how.word == world::cells_text ( in, spot.kind ) ) )
			continue;

		bool mine = spot.holder.valid ( ) && world::cells_link ( in, spot.holder ) == one;
		float away = stock::length ( sensing_place ( in, each ) - self );

		if ( ( !mine && !spot.free ( ) ) || away > least )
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