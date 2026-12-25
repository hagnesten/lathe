#include "play/telling/telling.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "world/cells/cells.h"
#include "world/schedule/schedule.h"

void play::telling_hear ( void* given, const code::module_report& one ) {

	telling_state& state = *static_cast < telling_state* > ( given );
	world::phase when = one.from->record->when;
	bool ticks = world::phase_ticks ( when );
	telling_line made;
	stock::writer words;

	made.tick = telling_tick ( *one.from->in );

	if ( state.quiet || ( ticks && made.tick <= state.told ) )
		return;

	telling_write ( *one.from->in, one.words, one.given, one.count, words );
	made.level = one.level;
	made.phase = static_cast < int32_t > ( when );
	made.position = one.from->position;
	made.block = one.block;
	made.system = stock::text ( one.system );
	made.words = stock::text ( words.get ( ), stock::min ( words.size ( ), TELLING_WORDS_MOST ) );

	stock::spin_hold held ( state.guard );

	if ( state.waiting.count ( ) < TELLING_LINES_MOST )
		state.waiting.push ( stock::move ( made ) );
	else
		state.dropped++;

}

void play::telling_wrong ( telling_state& state, const world::world& in, const stock::text& words ) {

	telling_line made;

	made.tick = telling_tick ( in );
	made.level = lathe::report_level::FAULT;
	made.phase = static_cast < int32_t > ( world::phase::AFTER_TICK );
	made.words = words;

	if ( state.quiet || made.tick <= state.told )
		return;

	stock::spin_hold held ( state.guard );

	if ( state.waiting.count ( ) < TELLING_LINES_MOST )
		state.waiting.push ( stock::move ( made ) );
	else
		state.dropped++;

}

void play::telling_warn ( telling_state& state, const world::world& in, const stock::text& words ) {

	telling_line made;

	made.tick = telling_tick ( in );
	made.level = lathe::report_level::WARNING;
	made.phase = static_cast < int32_t > ( world::phase::AFTER_TICK );
	made.words = words;

	{

		stock::spin_hold held ( state.guard );

		if ( state.waiting.count ( ) < TELLING_LINES_MOST )
			state.waiting.push ( stock::move ( made ) );
		else
			state.dropped++;

	}

	telling_settle ( state );

}

void play::telling_settle ( telling_state& state ) {

	stock::spin_hold held ( state.guard );

	if ( state.waiting.empty ( ) )
		return;

	stock::sort_stable ( state.waiting, telling_before );

	int32_t over = state.lines.count ( ) + state.waiting.count ( ) - TELLING_LINES_MOST;

	if ( over > 0 ) {

		int32_t gone = stock::min ( stock::max ( over, TELLING_LINES_MOST / 4 ), state.lines.count ( ) );
		stock::list < telling_line > kept;

		for ( int32_t i = gone; i < state.lines.count ( ); i++ )
			kept.push ( stock::move ( state.lines [ i ] ) );

		state.lines = stock::move ( kept );
		state.dropped += gone;

	}

	for ( telling_line& one : state.waiting ) {

		one.serial = ++state.serial;
		state.lines.push ( stock::move ( one ) );

	}

	state.waiting.clear ( );
	state.edition++;

}

void play::telling_ran ( telling_state& state, const world::world& in ) {

	state.told = stock::max ( state.told, telling_tick ( in ) );
	telling_settle ( state );

}

void play::telling_forget_after ( telling_state& state, int64_t tick ) {

	telling_settle ( state );

	while ( !state.lines.empty ( ) && state.lines.back ( ).tick > tick )
		state.lines.pop ( );

	state.told = stock::min ( state.told, tick );
	state.edition++;

}

void play::telling_clear ( telling_state& state ) {

	telling_settle ( state );
	state.lines.clear ( );
	state.dropped = 0;
	state.edition++;

}

int64_t play::telling_tick ( const world::world& in ) {

	const uint8_t* place = world::resource_read ( in, in.types.tick );
	lathe::tick now;

	if ( place )
		stock::bytes_copy ( &now, place, sizeof ( lathe::tick ) );

	return now.number;

}

bool play::telling_before ( const telling_line& a, const telling_line& b ) {

	if ( a.tick != b.tick )
		return a.tick < b.tick;

	if ( a.phase != b.phase )
		return a.phase < b.phase;

	if ( a.position != b.position )
		return a.position < b.position;

	return a.block < b.block;

}

void play::telling_write ( const world::world& in, const char* words, const lathe::report_value* given, int32_t count, stock::writer& out ) {

	int32_t next = 0;

	for ( const char* at = words; *at; at++ ) {

		if ( ( *at == '{' || *at == '}' ) && at [ 1 ] == *at ) {

			out.letter ( *at );
			at++;

		} else if ( *at == '{' && at [ 1 ] == '}' && next < count ) {

			telling_write_value ( in, given [ next++ ], out );
			at++;

		} else {

			out.letter ( *at );

		}

	}

	for ( ; next < count; next++ ) {

		out.letter ( ' ' );
		telling_write_value ( in, given [ next ], out );

	}

}

void play::telling_write_value ( const world::world& in, const lathe::report_value& one, stock::writer& out ) {

	switch ( one.kind ) {

		case lathe::report_kind::SWITCH:
			out.add ( one.whole ? "true" : "false" );
			break;

		case lathe::report_kind::WHOLE:
			out.number ( one.whole );
			break;

		case lathe::report_kind::NATURAL:
			out.natural ( static_cast < uint64_t > ( one.whole ) );
			break;

		case lathe::report_kind::SINGLE:
			out.real ( static_cast < float > ( one.number ) );
			break;

		case lathe::report_kind::NUMBER:
			out.real ( one.number );
			break;

		case lathe::report_kind::WORDS:
			out.add ( one.words ? one.words : "nothing" );
			break;

		case lathe::report_kind::TEXT:
			out.add ( world::cells_text ( in, one.kept ) );
			break;

		case lathe::report_kind::ENTITY:

			telling_write_entity ( in, { one.which.index, one.which.generation }, out );
			break;

		case lathe::report_kind::PLACE:

			out.letter ( '(' );

			for ( int32_t i = 0; i < one.count; i++ )
				out.add ( i > 0 ? ", " : "" ).fixed ( one.place [ i ], 3 );

			out.letter ( ')' );
			break;

		case lathe::report_kind::NOTHING:
			break;

	}

}

void play::telling_write_entity ( const world::world& in, world::entity which, stock::writer& out ) {

	lathe::text name;

	if ( !which.valid ( ) ) {

		out.add ( "no entity" );

		return;

	}

	if ( world::entities_alive ( in.entities, which ) && in.types.name >= 0 )
		world::cells_read ( in, which, in.types.name, name );

	const char* written = world::cells_text ( in, name );

	if ( written [ 0 ] )
		out.add ( written );
	else
		out.add ( "entity " ).natural ( which.index );

}

const char* play::telling_level_name ( lathe::report_level level ) {

	const char* names [ TELLING_LEVELS ] = { "detail", "note", "warning", "error" };

	return names [ static_cast < int32_t > ( level ) % TELLING_LEVELS ];

}