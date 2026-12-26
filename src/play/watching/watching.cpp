#include "play/watching/watching.h"
#include "world/resources/resources.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool play::watching_open ( play_state& state, world::world_replay&& tape, const stock::list < code::module_entry >& modules, stock::text& why ) {

	world::reel_view view;
	stock::list < uint8_t > bytes;

	if ( tape.reels.empty ( ) ) {

		why = stock::text ( "the recording holds inputs only, from before recordings kept the world of each tick; play_replay can still check it" );

		return false;

	}

	if ( !world::reel_seek ( tape.reels [ 0 ], view, 0 ) ) {

		why = stock::text ( "the recording is damaged" );

		return false;

	}

	world::reel_world ( tape.reels [ 0 ], view, bytes );

	if ( !play_open ( state, bytes.data ( ), bytes.count ( ), modules, false ) ) {

		why = state.problem;

		return false;

	}

	state.watch.tape = stock::move ( tape );
	state.watch.on = true;

	if ( !watching_show ( state, 0, why ) ) {

		play_stop ( state );

		return false;

	}

	lathe::tick recorded;
	const uint8_t* place = world::resource_read ( *state.in, state.in->types.tick );

	if ( place )
		stock::bytes_copy ( &recorded, place, sizeof ( lathe::tick ) );

	if ( recorded.rate >= TIMING_RATE_LEAST && recorded.rate <= TIMING_RATE_MOST )
		state.time.rate = recorded.rate;

	watching_span ( state );

	return true;

}

bool play::watching_show ( play_state& state, int32_t index, stock::text& why ) {

	const world::reel& shown = state.watch.tape.reels [ state.watch.side ];
	stock::list < uint8_t > bytes;

	if ( !world::reel_seek ( shown, state.watch.view, index ) ) {

		why = stock::text ( "the recording is damaged" );

		return false;

	}

	world::reel_world ( shown, state.watch.view, bytes );

	if ( !world::binary_read ( *state.in, bytes.data ( ), bytes.count ( ), why ) )
		return false;

	state.watch.index = index;
	state.ticks = world::reel_tick ( shown, index );
	state.sketches.now = state.ticks;

	return true;

}

bool play::watching_next ( play_state& state ) {

	const world::reel& shown = state.watch.tape.reels [ state.watch.side ];
	int32_t next = state.watch.index + 1;
	int64_t marked = next < world::reel_count ( shown ) && state.watch.marked ? watching_marked ( state, world::reel_tick ( shown, next ) ) : -1;

	if ( next >= world::reel_count ( shown ) || ( state.watch.marked && ( marked < 0 || marked > state.past.last ) ) ) {

		state.paused = true;

		return true;

	}

	if ( state.watch.marked && marked > world::reel_tick ( shown, next ) )
		return watching_go ( state, marked, state.problem );

	if ( state.time.smooth )
		world::smoothing_capture ( state.smooth, *state.in );

	if ( !watching_show ( state, next, state.problem ) )
		return false;

	stock::list < uint8_t > sounds;

	world::reel_beside ( state.watch.view, sounds );
	hearing_play_noted ( state.hearing, sounds );

	return true;

}

bool play::watching_go ( play_state& state, int64_t tick, stock::text& why ) {

	const world::reel& shown = state.watch.tape.reels [ state.watch.side ];

	if ( tick < state.past.first || tick > state.past.last ) {

		why = stock::text ( stock::writer ( ).add ( "the recording holds ticks " ).number ( state.past.first ).add ( " to " ).number ( state.past.last ).get ( ) );

		return false;

	}

	state.smooth = world::smoothing ( );

	return watching_show ( state, world::reel_find ( shown, tick ), why );

}

bool play::watching_side ( play_state& state, const stock::text& name, stock::text& why ) {

	const stock::list < world::reel >& reels = state.watch.tape.reels;
	int32_t found = -1;

	for ( int32_t i = 0; i < reels.count ( ) && found < 0; i++ )
		found = reels [ i ].name == name ? i : -1;

	if ( found < 0 ) {

		why = stock::text ( stock::writer ( ).add ( "the recording has no " ).add ( name ).add ( "; it has " ).add ( watching_sides ( state ) ).get ( ) );

		return false;

	}

	state.watch.side = found;
	state.watch.view = world::reel_view ( );
	state.smooth = world::smoothing ( );
	watching_span ( state );

	int32_t index = world::reel_find ( reels [ found ], state.ticks );

	return watching_show ( state, index < 0 ? 0 : index, why );

}

int64_t play::watching_marked ( const play_state& state, int64_t tick ) {

	int64_t next = -1;

	for ( const world::replay_mark& one : state.watch.tape.marks ) {

		int64_t at = stock::max ( one.from, tick );

		if ( at <= one.to && ( next < 0 || at < next ) )
			next = at;

	}

	return next;

}

stock::text play::watching_marks ( const play_state& state ) {

	const stock::list < world::replay_mark >& marks = state.watch.tape.marks;
	stock::writer out;

	out.number ( marks.count ( ) ).add ( marks.count ( ) == 1 ? " mark" : " marks" );

	for ( int32_t i = 0; i < marks.count ( ); i++ )
		out.add ( i == 0 ? ": " : ", " ).add ( marks [ i ].name ).add ( " at tick " ).number ( marks [ i ].tick );

	return out.take ( );

}

void play::watching_span ( play_state& state ) {

	const world::reel& shown = state.watch.tape.reels [ state.watch.side ];

	state.past = play_past ( );
	state.past.first = world::reel_tick ( shown, 0 );
	state.past.last = world::reel_tick ( shown, world::reel_count ( shown ) - 1 );

}

stock::text play::watching_sides ( const play_state& state ) {

	stock::writer out;

	for ( const world::reel& one : state.watch.tape.reels )
		out.add ( out.size ( ) > 0 ? ", " : "" ).add ( one.name );

	return out.take ( );

}