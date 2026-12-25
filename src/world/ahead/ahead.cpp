#include "world/ahead/ahead.h"
#include "world/resources/resources.h"
#include "stock/memory/bytes/bytes.h"

bool world::ahead_wanted ( const schedule& plan ) {

	for ( const system_record& one : plan.systems )
		if ( one.ahead && !one.off )
			return plan.built;

	return false;

}

void world::ahead_save ( ahead_state& of, const schedule& plan, const world& in ) {

	of.kept = 0;
	of.moved.clear ( );
	of.turned.clear ( );
	of.resources.clear ( );
	ahead_keep ( of, in, in.types.tick );
	ahead_keep ( of, in, in.types.input );
	ahead_keep ( of, in, in.types.net_input );

	for ( const system_record& one : plan.systems )
		if ( one.ahead && !one.off )
			for ( int32_t type : one.writes )
				ahead_keep ( of, in, type );

}

void world::ahead_keep ( ahead_state& of, const world& in, int32_t type ) {

	const world_resource* told = resource_find ( in, type );

	if ( told )
		of.resources.push ( *told );

	for ( int32_t t = 0; t < in.tables.count ( ); t++ ) {

		const table& rows = in.tables [ t ];
		int32_t column = type >= 0 ? table_column_of ( rows, type ) : -1;

		for ( int32_t i = 0; i < of.kept && column >= 0; i++ )
			if ( of.columns [ i ].table == t && of.columns [ i ].column == column )
				column = -1;

		if ( column < 0 )
			continue;

		for ( int32_t c = 0; c < rows.chunks.count ( ); c++ ) {

			if ( rows.chunks [ c ].rows == 0 )
				continue;

			if ( of.kept == of.columns.count ( ) )
				of.columns.push ( ahead_column ( ) );

			ahead_column& kept = of.columns [ of.kept++ ];

			kept.table = t;
			kept.chunk = c;
			kept.column = column;
			kept.written = rows.chunks [ c ].written [ column ];
			kept.bytes.clear ( );
			kept.bytes.add ( table_cell ( rows, c, 0, column ), rows.chunks [ c ].rows * rows.columns [ column ].size );

		}

	}

}

void world::ahead_run ( ahead_state& of, schedule& plan, world& in ) {

	stock::list < stock::list < uint8_t > > events;
	const phase phases [ 3 ] = { phase::BEFORE_TICK, phase::TICK, phase::AFTER_TICK };
	int64_t now = schedule_tick_number ( in );
	bool held = schedule_paused ( in );

	for ( event_queue& queue : in.events ) {

		events.push ( stock::move ( queue.now ) );
		queue.now.clear ( );

	}

	for ( phase when : phases ) {

		for ( int32_t s : plan.order [ static_cast < int32_t > ( when ) ] ) {

			const system_record& one = plan.systems [ s ];

			if ( !one.ahead || !schedule_runs_here ( in, one, now, held ) )
				continue;

			plan.contexts [ s ].in = &in;
			commands_at ( plan.lists [ s ], 0, 0, 0 );
			schedule_system_job ( &plan.contexts [ s ] );
			commands_clear ( plan.lists [ s ] );

		}

	}

	for ( int32_t i = 0; i < events.count ( ); i++ )
		in.events [ i ].now = stock::move ( events [ i ] );

	ahead_note_moved ( of, in );

}

void world::ahead_note_moved ( ahead_state& of, const world& in ) {

	for ( int32_t k = 0; k < of.kept; k++ ) {

		const ahead_column& kept = of.columns [ k ];
		const table& rows = in.tables [ kept.table ];
		int32_t type = rows.columns [ kept.column ].type;
		int32_t size = rows.columns [ kept.column ].size;

		if ( type != in.types.position && type != in.types.rotation )
			continue;

		for ( int32_t r = 0; r < rows.chunks [ kept.chunk ].rows; r++ )
			if ( !stock::bytes_equal ( table_cell ( rows, kept.chunk, r, kept.column ), kept.bytes.data ( ) + r * size, size ) )
				( type == in.types.position ? of.moved : of.turned ).push ( table_entities ( rows, kept.chunk ) [ r ] );

	}

}

void world::ahead_restore ( ahead_state& of, world& in ) {

	for ( int32_t k = 0; k < of.kept; k++ ) {

		const ahead_column& kept = of.columns [ k ];
		table& rows = in.tables [ kept.table ];

		stock::bytes_copy ( table_cell ( rows, kept.chunk, 0, kept.column ), kept.bytes.data ( ), kept.bytes.count ( ) );
		rows.chunks [ kept.chunk ].written [ kept.column ] = kept.written;

	}

	for ( int32_t i = of.resources.count ( ) - 1; i >= 0; i-- ) {

		world_resource* told = resource_find ( in, of.resources [ i ].type );

		if ( told )
			*told = of.resources [ i ];

	}

	of.kept = 0;

}