#include "workshop/weighing/weighing.h"
#include "workshop/browsing/browsing.h"
#include "os/time/clock/clock.h"
#include "stock/calendar/dates/dates.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

void workshop::weighing_register ( action_registry& registry ) {

	const action_row rows [ ] = {

		{
			.name = "ship_history",
			.title = "Sizes of earlier ships",
			.shape = gui::glyph::LIST,
			.description = "Lists the project's ships, newest first: number, date, time taken and size. With ship, lists what each step of that one took and every file in it with its size, largest first; with against as well, only what changed since that other ship, largest change first.",
			.keywords = "size audit report build compare history pack largest grew",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = weighing_history,
			.arguments = {
				{ .name = "ship", .kind = argument_kind::WHOLE, .tip = "The number of a ship, 1 for the newest; 0 lists them all", .fallback = "0", .least = 0.0, .most = HISTORY_KEPT },
				{ .name = "against", .kind = argument_kind::WHOLE, .tip = "The number of the ship to compare it with; 0 for none", .fallback = "0", .least = 0.0, .most = HISTORY_KEPT }
			}
		}

	};

	actions_rows ( registry, rows );

}

void workshop::weighing_refresh ( weighed_state& state, const stock::text& root, int32_t count ) {

	if ( state.seen == count && state.root == root )
		return;

	state.seen = count;
	state.root = root;
	ship::history_list ( root, state.places );
	weighing_pick ( state, 0, state.places.empty ( ) ? -1 : weighing_before ( state, 0 ) );

}

void workshop::weighing_pick ( weighed_state& state, int32_t picked, int32_t against ) {

	state.picked = picked;
	state.against = against == picked ? -1 : against;
	state.now = ship::history_ship ( );
	state.before = ship::history_ship ( );
	state.files.clear ( );
	state.problem = stock::text ( );

	if ( picked < 0 || picked >= state.places.count ( ) || !ship::history_open ( state.places [ picked ], state.now, state.problem ) )
		return;

	if ( state.against >= state.places.count ( ) || ( state.against >= 0 && !ship::history_open ( state.places [ state.against ], state.before, state.problem ) ) )
		state.against = -1;

	weighing_list ( state.now, state.against >= 0 ? &state.before : nullptr, state.files );

}

void workshop::weighing_list ( const ship::history_ship& now, const ship::history_ship* before, stock::list < weighed_file >& out ) {

	out.clear ( );

	if ( before ) {

		stock::list < ship::history_change > changes;

		ship::history_compare ( *before, now, changes );

		for ( const ship::history_change& one : changes )
			out.push ( weighed_file { one.path, one.now, one.before, one.inside, one.has, one.had } );

		return;

	}

	for ( const ship::history_file& one : now.files )
		out.push ( weighed_file { one.path, ship::history_weight ( one ), 0, one.inside, true, true } );

	stock::sort_stable ( out, [ ] ( const weighed_file& a, const weighed_file& b ) { return a.size > b.size; } );

}

double workshop::weighing_step ( const ship::history_ship& one, const stock::text& name ) {

	for ( const ship::history_step& step : one.steps )
		if ( step.name == name )
			return step.seconds;

	return 0.0;

}

stock::text workshop::weighing_named ( const ship::history_place& one, int64_t offset ) {

	stock::writer out;
	stock::date_parts parts = stock::dates_split ( one.made + offset );

	stock::dates_write_day ( parts, out );
	out.letter ( ' ' );
	stock::dates_write_time ( parts, out );

	if ( one.server )
		out.add ( " server" );

	return out.take ( );

}

int32_t workshop::weighing_before ( const weighed_state& state, int32_t picked ) {

	for ( int32_t i = picked + 1; i < state.places.count ( ); i++ )
		if ( state.places [ i ].server == state.places [ picked ].server )
			return i;

	return -1;

}

stock::text workshop::weighing_change ( const weighed_file& one ) {

	if ( !one.had )
		return stock::text ( "new" );

	if ( !one.has )
		return stock::text ( "gone" );

	return stock::writer ( ).letter ( one.size < one.before ? '-' : '+' ).bytes ( stock::abs ( one.size - one.before ) ).take ( );

}

bool workshop::weighing_history ( action_context& at, const action_values& given, action_result& out ) {

	weighed_state state;
	stock::writer lines;
	stock::writer said;
	int64_t offset = os::calendar_offset ( );
	int32_t ship = 0;
	int32_t against = 0;

	stock::scan_number ( given.get ( "ship" ), stock::length ( given.get ( "ship" ) ), ship );
	stock::scan_number ( given.get ( "against" ), stock::length ( given.get ( "against" ) ), against );
	weighing_refresh ( state, browsing_root ( *at.game ), 0 );

	if ( stock::max ( ship, against ) > state.places.count ( ) ) {

		out.message = said.add ( "there are only " ).number ( state.places.count ( ) ).add ( " ships" ).take ( );

		return false;

	}

	if ( ship == 0 ) {

		for ( int32_t i = 0; i < state.places.count ( ); i++ ) {

			ship::history_ship one;

			if ( !ship::history_open ( state.places [ i ], one, out.message ) )
				return false;

			lines.number ( i + 1 ).add ( "  " ).add ( weighing_named ( state.places [ i ], offset ) ).add ( "  " ).duration ( one.seconds ).add ( "  " ).bytes ( one.total ).letter ( '\n' );

		}

		out.value = lines.take ( );
		out.message = said.number ( state.places.count ( ) ).add ( state.places.count ( ) == 1 ? " ship" : " ships" ).take ( );

		return true;

	}

	weighing_pick ( state, ship - 1, against - 1 );

	if ( !state.problem.empty ( ) ) {

		out.message = state.problem;

		return false;

	}

	for ( const ship::history_step& step : state.now.steps ) {

		lines.add ( step.name ).add ( ": " ).duration ( step.seconds );

		if ( state.against >= 0 )
			lines.add ( ", was " ).duration ( weighing_step ( state.before, step.name ) );

		lines.letter ( '\n' );

	}

	for ( const weighed_file& one : state.files ) {

		lines.natural ( static_cast < uint64_t > ( one.size ) ).letter ( ' ' ).add ( one.path );

		if ( state.against >= 0 )
			lines.add ( "  " ).add ( weighing_change ( one ) );

		lines.letter ( '\n' );

	}

	said.add ( state.now.name ).add ( " of " ).add ( weighing_named ( state.places [ state.picked ], offset ) ).add ( ": " ).bytes ( state.now.total );

	if ( state.against >= 0 )
		said.add ( ", " ).number ( state.files.count ( ) ).add ( " files changed since " ).add ( weighing_named ( state.places [ state.against ], offset ) ).add ( " at " ).bytes ( state.before.total );

	out.value = lines.take ( );
	out.message = said.take ( );

	return true;

}