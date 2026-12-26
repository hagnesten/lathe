#include "world/schedule/schedule.h"
#include "world/beside/beside.h"
#include "world/cells/cells.h"
#include "world/events/events.h"
#include "world/regions/regions.h"
#include "world/resources/resources.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "tools/profiler/marks/marks.h"
#include "stock/strings/writer/writer.h"

const char* world::phase_name ( phase which ) {

	const char* names [ SCHEDULE_PHASES ] = { "input", "before_tick", "tick", "after_tick", "frame", "draw", "before_swap", "after_swap" };
	int32_t at = static_cast < int32_t > ( which );

	return at >= 0 && at < SCHEDULE_PHASES ? names [ at ] : "unknown";

}

bool world::phase_ticks ( phase which ) {

	return which == phase::INPUT || which == phase::BEFORE_TICK || which == phase::TICK || which == phase::AFTER_TICK;

}

bool world::phase_swaps ( phase which ) {

	return which == phase::BEFORE_SWAP || which == phase::AFTER_SWAP;

}

int32_t world::schedule_add ( schedule& into, const system_record& record ) {

	into.systems.push ( record );
	into.built = false;

	return into.systems.count ( ) - 1;

}

int32_t world::schedule_find ( const schedule& of, const char* name ) {

	for ( int32_t i = 0; i < of.systems.count ( ); i++ )
		if ( of.systems [ i ].name == ( name ? name : "" ) )
			return i;

	return -1;

}

bool world::schedule_build ( schedule& of ) {

	of.built = false;
	of.problem = stock::text ( );

	for ( int32_t i = 0; i < of.systems.count ( ); i++ ) {

		for ( int32_t j = 0; j < i; j++ ) {

			if ( of.systems [ i ].name == of.systems [ j ].name ) {

				stock::writer why;

				why.add ( "two systems are named " ).add ( of.systems [ i ].name );
				of.problem = stock::text ( why.get ( ) );

				return false;

			}

		}

	}

	for ( int32_t p = 0; p < SCHEDULE_PHASES; p++ )
		if ( !schedule_order_phase ( of, p ) )
			return false;

	of.lists.clear ( );
	of.contexts.clear ( );
	of.lists.resize ( of.systems.count ( ) );
	of.contexts.resize ( of.systems.count ( ) );

	for ( int32_t i = 0; i < of.systems.count ( ); i++ ) {

		of.contexts [ i ].commands = &of.lists [ i ];
		of.contexts [ i ].record = &of.systems [ i ];

	}

	of.built = true;

	return true;

}

bool world::schedule_order_phase ( schedule& of, int32_t phase_index ) {

	stock::list < int32_t > members;
	stock::list < int32_t > needs;
	stock::list < int32_t > edges_from;
	stock::list < int32_t > edges_to;
	stock::list < int32_t >& order = of.order [ phase_index ];

	order.clear ( );

	for ( int32_t i = 0; i < of.systems.count ( ); i++ )
		if ( static_cast < int32_t > ( of.systems [ i ].when ) == phase_index )
			members.push ( i );

	auto fail = [ & ] ( const char* first, const char* middle, const char* second, const char* last ) {

		stock::writer why;

		why.add ( first ).add ( middle ).add ( second ).add ( last );
		of.problem = stock::text ( why.get ( ) );

		return false;

	};

	for ( int32_t m : members ) {

		const system_record& one = of.systems [ m ];

		for ( int32_t side = 0; side < 2; side++ ) {

			const stock::list < stock::text >& names = side == 0 ? one.before : one.after;

			for ( const stock::text& name : names ) {

				int32_t other = schedule_find ( of, name.get ( ) );

				if ( other < 0 )
					return fail ( one.name.get ( ), " is ordered against ", name.get ( ), ", which is not a system" );

				if ( of.systems [ other ].when != one.when )
					return fail ( one.name.get ( ), " is ordered against ", name.get ( ), ", which runs in another phase" );

				edges_from.push ( side == 0 ? m : other );
				edges_to.push ( side == 0 ? other : m );

			}

		}

	}

	needs.fill ( of.systems.count ( ), 0 );

	for ( int32_t e = 0; e < edges_to.count ( ); e++ )
		needs [ edges_to [ e ] ]++;

	stock::list < uint8_t > placed;

	placed.fill ( of.systems.count ( ), 0 );

	for ( int32_t round = 0; round < members.count ( ); round++ ) {

		int32_t best = -1;

		for ( int32_t m : members ) {

			if ( placed [ m ] || needs [ m ] > 0 )
				continue;

			if ( best < 0 || of.systems [ m ].module < of.systems [ best ].module )
				best = m;

		}

		if ( best < 0 )
			return fail ( "the order constraints in phase ", phase_name ( static_cast < phase > ( phase_index ) ), " form a loop", "" );

		placed [ best ] = 1;
		order.push ( best );

		for ( int32_t e = 0; e < edges_from.count ( ); e++ )
			if ( edges_from [ e ] == best )
				needs [ edges_to [ e ] ]--;

	}

	return true;

}

bool world::schedule_run_phase ( schedule& of, world& in, phase which, jobs::pool* on ) {

	if ( !of.built && !schedule_build ( of ) )
		return false;

	const stock::list < int32_t >& order = of.order [ static_cast < int32_t > ( which ) ];
	bool marked = order.count ( ) > 0 && tools::marks_on ( );

	if ( which == phase::INPUT || which == phase::BEFORE_TICK )
		of.held = schedule_paused ( in );

	if ( phase_ticks ( which ) )
		in.telling = true;

	if ( marked )
		tools::marks_begin ( phase_name ( which ), tools::mark_group::PHASE );

	bool fine = schedule_run_order ( of, in, order, on, which );

	if ( marked )
		tools::marks_end ( );

	return fine;

}

bool world::schedule_run_order ( schedule& of, world& in, const stock::list < int32_t >& order, jobs::pool* on, phase which ) {

	in.tick++;

	if ( which == phase::BEFORE_TICK ) {

		regions_step ( in );
		beside_step ( in );

	}

	if ( !phase_swaps ( which ) )
		events_advance ( in, which == phase::TICK );

	for ( int32_t k = 0; k < order.count ( ); k++ ) {

		system_context& context = of.contexts [ order [ k ] ];

		context.in = &in;
		context.workers = of.workers;
		context.position = static_cast < uint32_t > ( k );
		context.on = on && on->running ( ) ? on : nullptr;
		commands_at ( *context.commands, context.position, 0, 0 );
		context.commands->scene = of.systems [ order [ k ] ].scene;

	}

	int64_t now = schedule_tick_number ( in );

	stamps_fit ( in.stamps, in.types.types.count ( ) );

	for ( int32_t s : order ) {

		bool away = of.systems [ s ].off || !beside_live ( in, of.systems [ s ].scene );

		if ( away || schedule_runs_now ( of.systems [ s ], now, of.held ) )
			events_turn ( in, of.systems [ s ].reads, !away );

	}

	for ( int32_t s : order )
		if ( !schedule_alone ( of.systems [ s ] ) && schedule_runs_here ( in, of.systems [ s ], now, of.held ) )
			schedule_resources ( in, of.systems [ s ] );

	if ( on && on->running ( ) && order.count ( ) > 1 ) {

		jobs::graph tasks;
		stock::list < uint32_t > reads;
		stock::list < uint32_t > writes;

		for ( int32_t s : order ) {

			const system_record& one = of.systems [ s ];

			if ( !schedule_runs_here ( in, one, now, of.held ) )
				continue;

			schedule_touches ( in, one, reads, writes );
			tasks.add ( schedule_system_job, &of.contexts [ s ], reads.data ( ), reads.count ( ), writes.data ( ), writes.count ( ) );

		}

		if ( !tasks.run ( *on ) )
			return false;

	} else {

		for ( int32_t s : order )
			if ( schedule_runs_here ( in, of.systems [ s ], now, of.held ) )
				schedule_system_job ( &of.contexts [ s ] );

	}

	command_list* lists [ 256 ] = { };
	int32_t count = 0;

	for ( int32_t s : order ) {

		if ( count == 256 ) {

			commands_apply ( in, lists, count );
			count = 0;

		}

		lists [ count++ ] = &of.lists [ s ];

	}

	commands_apply ( in, lists, count );

	return true;

}

bool world::schedule_alone ( const system_record& one ) {

	return one.module < 0 || ( one.reads.empty ( ) && one.writes.empty ( ) );

}

void world::schedule_resources ( world& in, const system_record& one ) {

	for ( int32_t side = 0; side < 2; side++ ) {

		for ( int32_t type : side == 0 ? one.reads : one.writes ) {

			const type_record* record = types_at ( in.types, type );

			if ( record && record->role == type_role::RESOURCE && !resource_find ( in, type ) )
				resource_add ( in, type );

		}

	}

}

bool world::schedule_keeps ( const world& in, const system_record& one ) {

	for ( int32_t type : one.writes ) {

		const type_record* record = types_at ( in.types, type );

		if ( record && record->holds_handles )
			return true;

	}

	return one.keeps;

}

void world::schedule_touches ( const world& in, const system_record& one, stock::list < uint32_t >& reads, stock::list < uint32_t >& writes ) {

	reads.clear ( );
	writes.clear ( );
	( schedule_alone ( one ) ? writes : reads ).push ( SCHEDULE_ALL );

	if ( one.ordered )
		writes.push ( SCHEDULE_OUTSIDE );

	if ( one.keeps )
		writes.push ( SCHEDULE_BUFFERS );

	for ( int32_t side = 0; side < 2; side++ ) {

		stock::list < uint32_t >& into = side == 0 ? reads : writes;

		for ( int32_t type : side == 0 ? one.reads : one.writes ) {

			const type_record* record = types_at ( in.types, type );

			into.push ( static_cast < uint32_t > ( type ) );

			if ( record && record->holds_handles && !into.has ( SCHEDULE_BUFFERS ) )
				into.push ( SCHEDULE_BUFFERS );

		}

	}

}

int64_t world::schedule_tick_number ( const world& in ) {
	lathe::tick told;

	cells_resource ( in, in.types.tick, told );

	return told.number;

}

int64_t world::schedule_ticks_in ( const world& in, double seconds ) {

	lathe::tick told;

	cells_resource ( in, in.types.tick, told );

	if ( !( seconds > 0.0 ) || !( told.step > 0.0 ) )
		return 0;

	double ticks = seconds / told.step;

	if ( ticks > SCHEDULE_WAIT_MOST )
		return static_cast < int64_t > ( SCHEDULE_WAIT_MOST );

	return stock::max ( stock::ceil_to_int64 ( ticks - SCHEDULE_WAIT_SLACK ), 1ll );

}

bool world::schedule_paused ( const world& in ) {

	lathe::flow told;

	return cells_resource ( in, in.types.flow, told ) && told.paused != 0;

}

bool world::schedule_runs_now ( const system_record& one, int64_t tick, bool held ) {

	bool shown = !phase_ticks ( one.when );

	if ( one.off || ( held && !shown && !one.always ) )
		return false;

	if ( one.every <= 1 || shown )
		return true;

	int64_t step = one.every;

	return ( ( tick - one.offset ) % step + step ) % step == 0;

}

bool world::schedule_runs_here ( const world& in, const system_record& one, int64_t tick, bool held ) {

	return schedule_runs_now ( one, tick, held ) && beside_live ( in, one.scene );

}

bool world::schedule_tick ( schedule& of, world& in, jobs::pool* on ) {

	return schedule_run_phase ( of, in, phase::BEFORE_TICK, on ) && schedule_run_phase ( of, in, phase::TICK, on ) && schedule_run_phase ( of, in, phase::AFTER_TICK, on );

}

void world::schedule_system_job ( void* given ) {

	system_context* context = static_cast < system_context* > ( given );

	if ( !context->record || !context->record->run )
		return;

	uint64_t began = stamps_begin ( context->in->stamps );

	if ( tools::marks_on ( ) ) {

		tools::mark_scope marked ( tools::marks_name_cached ( context->record->name, context->marked, context->marked_in ), tools::mark_group::SYSTEM );

		context->record->run ( *context );

	} else {

		context->record->run ( *context );

	}

	stamps_end ( context->in->stamps, began );

}