#include "net/prediction/rewinding/rewinding.h"
#include "play/animating/animating.h"
#include "play/characters/characters.h"
#include "play/probing/probing.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/queries/queries.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"

void net::rewind_start ( rewind_history& of, int32_t ticks, int32_t every ) {

	of = rewind_history ( );
	of.every = stock::max ( every, 1 );
	of.frames.resize ( stock::clamp ( ticks, 2, REWINDING_TICKS_MOST ) );

}

void net::rewind_record ( rewind_history& of, world::world& in, int64_t tick ) {

	if ( of.frames.empty ( ) || in.types.net_entity < 0 || in.types.position < 0 )
		return;

	rewind_frame& frame = of.frames [ static_cast < int32_t > ( tick % of.frames.count ( ) ) ];
	const int32_t shot_at [ 2 ] = { in.types.collider_3d, in.types.skeleton_3d };

	frame.tick = tick;
	frame.poses.clear ( );

	for ( int32_t type : shot_at ) {

		world::query all;
		world::query_walk walk;
		world::query_chunk chunk;

		if ( type < 0 )
			continue;

		world::query_add ( all, type, world::query_access::READ );
		world::query_add ( all, in.types.net_entity, world::query_access::READ );
		world::query_add ( all, in.types.position, world::query_access::READ );

		while ( world::query_next ( in, all, walk, chunk ) )
			for ( int32_t r = 0; r < chunk.count; r++ )
				if ( type == shot_at [ 0 ] || shot_at [ 0 ] < 0 || !world::world_has ( in, chunk.ids [ r ], shot_at [ 0 ] ) )
					rewind_keep ( frame, in, chunk.ids [ r ] );

	}

	rewind_record_ties ( frame, in );

	if ( tick > of.newest )
		of.newest = tick;

}

void net::rewind_record_ties ( rewind_frame& into, world::world& in ) {

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	if ( in.types.tie_3d < 0 )
		return;

	world::query_add ( all, in.types.tie_3d, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::tie_3d tie;
			world::entity target;

			if ( !world::cells_read ( in, chunk.ids [ r ], in.types.tie_3d, tie ) )
				continue;

			stock::bytes_copy ( &target, &tie.target, sizeof ( target ) );
			target = world::world_link ( in, target );

			for ( ; target.valid ( ) && world::entities_alive ( in.entities, target ); target = world::hierarchy_parent ( in, target ) ) {

				bool kept = !world::world_has ( in, target, in.types.net_entity ) || !world::world_has ( in, target, in.types.position );

				for ( int32_t i = 0; i < into.poses.count ( ) && !kept; i++ )
					kept = into.poses [ i ].who == target;

				if ( !kept )
					rewind_keep ( into, in, target );

			}

		}

	}

}

void net::rewind_keep ( rewind_frame& into, const world::world& in, world::entity who ) {

	rewind_pose pose;
	const uint8_t* turn = in.types.rotation >= 0 ? world::world_read ( in, who, in.types.rotation ) : nullptr;

	pose.who = who;
	stock::bytes_copy ( pose.place, world::world_read ( in, who, in.types.position ), 24 );

	if ( turn ) {

		stock::bytes_copy ( pose.turn, turn, 16 );
		pose.has_turn = true;

	}

	into.poses.push ( pose );

}

const net::rewind_frame* net::rewind_frame_at ( const rewind_history& of, int64_t tick ) {

	if ( of.frames.empty ( ) || tick < 0 )
		return nullptr;

	const rewind_frame& frame = of.frames [ static_cast < int32_t > ( tick % of.frames.count ( ) ) ];

	return frame.tick == tick ? &frame : nullptr;

}

int64_t net::rewind_oldest ( const rewind_history& of ) {

	int64_t oldest = of.newest;

	while ( oldest > 0 && rewind_frame_at ( of, oldest - 1 ) )
		oldest--;

	return oldest;

}

int32_t net::rewind_apply ( rewind_history& of, world::world& in, double when, world::entity keep, stock::list < rewind_saved >& saved ) {

	saved.clear ( );

	if ( of.newest < 0 )
		return 0;

	int64_t oldest = rewind_oldest ( of );

	if ( when < static_cast < double > ( oldest ) )
		of.clamped++;

	when = stock::clamp ( when, static_cast < double > ( oldest ), static_cast < double > ( of.newest ) );

	int64_t tick = static_cast < int64_t > ( when ) / of.every * of.every;

	if ( tick < oldest )
		tick += of.every;

	double fraction = stock::max ( 0.0, ( when - static_cast < double > ( tick ) ) / of.every );
	const rewind_frame* first = rewind_frame_at ( of, tick );
	const rewind_frame* second = fraction > 0.0 ? rewind_frame_at ( of, tick + of.every ) : nullptr;

	if ( !first )
		return 0;

	int32_t moved = 0;

	for ( const rewind_pose& pose : first->poses ) {

		if ( pose.who == keep || !world::entities_alive ( in.entities, pose.who ) )
			continue;

		const rewind_pose* later = nullptr;

		for ( int32_t i = 0; second && i < second->poses.count ( ) && !later; i++ )
			if ( second->poses [ i ].who == pose.who )
				later = &second->poses [ i ];

		double place [ 3 ] = { pose.place [ 0 ], pose.place [ 1 ], pose.place [ 2 ] };
		float turn [ 4 ] = { pose.turn [ 0 ], pose.turn [ 1 ], pose.turn [ 2 ], pose.turn [ 3 ] };

		if ( later ) {

			double dot = 0.0;
			double size = 0.0;
			double mixed [ 4 ] = { };

			for ( int32_t k = 0; k < 3; k++ )
				place [ k ] = pose.place [ k ] + ( later->place [ k ] - pose.place [ k ] ) * fraction;

			for ( int32_t k = 0; k < 4; k++ )
				dot += static_cast < double > ( pose.turn [ k ] ) * static_cast < double > ( later->turn [ k ] );

			for ( int32_t k = 0; k < 4; k++ ) {

				mixed [ k ] = static_cast < double > ( pose.turn [ k ] ) + ( static_cast < double > ( later->turn [ k ] ) * ( dot < 0.0 ? -1.0 : 1.0 ) - static_cast < double > ( pose.turn [ k ] ) ) * fraction;
				size += mixed [ k ] * mixed [ k ];

			}

			size = size > 0.0 ? stock::sqrt ( size ) : 1.0;

			for ( int32_t k = 0; k < 4; k++ )
				turn [ k ] = static_cast < float > ( mixed [ k ] / size );

		}

		uint8_t* cell = world::world_write ( in, pose.who, in.types.position );

		if ( !cell )
			continue;

		rewind_saved kept;

		kept.who = pose.who;
		stock::bytes_copy ( kept.place, cell, 24 );
		stock::bytes_copy ( cell, place, 24 );

		uint8_t* spin = pose.has_turn && in.types.rotation >= 0 ? world::world_write ( in, pose.who, in.types.rotation ) : nullptr;

		if ( spin ) {

			kept.has_turn = true;
			stock::bytes_copy ( kept.turn, spin, 16 );
			stock::bytes_copy ( spin, turn, 16 );

		}

		saved.push ( kept );
		moved++;

	}

	return moved;

}

void net::rewind_restore ( world::world& in, const stock::list < rewind_saved >& saved ) {

	for ( const rewind_saved& kept : saved ) {

		uint8_t* cell = world::world_write ( in, kept.who, in.types.position );

		if ( cell )
			stock::bytes_copy ( cell, kept.place, 24 );

		uint8_t* spin = kept.has_turn ? world::world_write ( in, kept.who, in.types.rotation ) : nullptr;

		if ( spin )
			stock::bytes_copy ( spin, kept.turn, 16 );

	}

}

void net::rewind_note ( const rewind_history& of, const world::world& in, double when, bool hit, const lathe::hit& found, const stock::list < rewind_saved >& saved, shot& out ) {

	double oldest = static_cast < double > ( rewind_oldest ( of ) );

	out.limited = when < oldest;
	out.seen = stock::clamp ( when, oldest, static_cast < double > ( of.newest ) );
	shots_land ( out, in, hit, found );

	for ( const rewind_saved& kept : saved )
		shots_near ( out, in, kept.who );

}

int32_t net::rewind_probe ( rewind_history& of, world::world& in, double when, world::entity shooter, const lathe::probe& what, lathe::hit* hits, lathe::passage* passages, int32_t most, shot* noted ) {

	stock::list < rewind_saved > saved;

	of.casts++;
	rewind_apply ( of, in, when, shooter, saved );

	int32_t found = play::probing_run ( in, what, hits, passages, most );

	if ( noted )
		rewind_note ( of, in, when, found > 0, play::probing_first ( found, hits, passages ), saved, *noted );

	rewind_restore ( in, saved );

	return found;

}

void net::rewind_figures_take ( rewind_history& of, const publisher& from ) {

	of.figures.resize ( from.entities.count ( ) );

	for ( int32_t row = 0; row < from.entities.count ( ); row++ ) {

		const published& one = from.entities [ row ];
		rewind_figures& into = of.figures [ row ];

		if ( !( into.who == one.local ) )
			into = { one.local };

		if ( !one.alive || one.history.empty ( ) || one.history.back ( ).state.acting.tick < 0 )
			continue;

		const figure& now = one.history.back ( ).state.acting;

		if ( into.kept.empty ( ) || into.kept.back ( ).tick != now.tick )
			into.kept.push ( now );

		while ( into.kept.count ( ) > 1 && into.kept [ 1 ].tick <= of.newest - of.frames.count ( ) )
			into.kept.remove ( 0 );

	}

}
void net::rewind_pose_put ( void* given, world::world& in, world::entity one ) {

	rewind_posing& posing = *static_cast < rewind_posing* > ( given );
	const animation::shelf_model* model = play::characters_model ( in, one );

	for ( const rewind_figures& acting : posing.of->figures ) {

		const figure* seen = nullptr;
		figure_run run;
		play::character_work then;
		rewind_posed kept;

		if ( !( acting.who == one ) )
			continue;

		for ( const figure& each : acting.kept )
			if ( !seen || static_cast < double > ( each.tick ) <= posing.when )
				seen = &each;

		if ( !seen || !model || !figures_at ( in, one, *seen, posing.when, posing.step, run, then ) )
			return;

		kept.who = one;
		play::characters_pose_read ( in, one, model->bones, kept.posed );
		posing.saved.push ( stock::move ( kept ) );
		play::animating_pose ( in, then );

		return;

	}

}

bool net::rewind_parts ( rewind_history& of, world::world& in, double when, double step, const lathe::part_ray& ray, lathe::part_hit& out, shot* noted ) {

	stock::list < rewind_saved > saved;
	rewind_posing posing;
	play::hitting_poser poser = { rewind_pose_put, &posing };
	world::entity shooter;

	stock::bytes_copy ( &shooter, &ray.seer, 8 );
	of.casts++;
	posing.of = &of;
	posing.when = stock::clamp ( when, static_cast < double > ( rewind_oldest ( of ) ), static_cast < double > ( of.newest ) );
	posing.step = step;
	rewind_apply ( of, in, when, shooter, saved );

	bool hit = play::hitting_parts_posed ( in, ray, &poser, out );

	if ( noted )
		rewind_note ( of, in, when, hit, { out.what, out.point, out.normal, out.distance }, saved, *noted );

	for ( const rewind_posed& kept : posing.saved )
		play::characters_pose_write ( in, kept.who, kept.posed );

	rewind_restore ( in, saved );

	return hit;

}

bool net::rewind_cast ( rewind_history& of, world::world& in, double when, world::entity shooter, const float* from, const float* direction, float distance, uint32_t layers, lathe::hit& out ) {

	out = lathe::hit ( );

	return rewind_probe ( of, in, when, shooter, play::probing_line ( from, direction, distance, layers, shooter ), &out, nullptr, 1, nullptr ) > 0;

}