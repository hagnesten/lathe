#include "films/rolling/rolling.h"
#include "jobs/loops/loops.h"
#include "os/time/clock/clock.h"
#include "stock/essentials/basics/basics.h"

films::roll::~roll ( ) {

	rolling_stop ( *this );

}

bool films::rolling_start ( roll& state, const stock::text& path, double rate, stock::text& why ) {

	rolling_stop ( state );

	if ( !reader_open ( state.from, path, rate, why, true ) )
		return false;

	os::thread_settings settings;

	settings.name = "film";
	state.stopping = false;

	if ( state.on.start ( stock::clamp ( jobs::pool_default_size ( ) - 2, 1, ROLLING_WORKERS_MOST ) ) && state.worker.start ( rolling_run, &state, settings ) )
		return true;

	why = stock::text ( "no thread could be started to read it" );
	rolling_stop ( state );

	return false;

}

void films::rolling_stop ( roll& state ) {

	if ( state.worker.started ( ) ) {

		{

			os::lock_hold hold ( state.lock );

			state.stopping = true;
			reader_leave ( state.from );

		}

		state.wake.set ( );
		state.worker.join ( );

	}

	state.on.stop ( );
	reader_close ( state.from );
	state.held = -1;
	state.wanted = 0;

	for ( roll_frame& one : state.frames )
		one = roll_frame ( );

}

int32_t films::rolling_ahead ( const roll& state, int32_t which ) {

	int32_t ahead = which - state.wanted;

	return ahead < 0 && state.looping ? ahead + state.from.frames : ahead;

}

int32_t films::rolling_next ( roll& state, int32_t& into ) {

	for ( int32_t i = 0; i < stock::min ( ROLLING_AHEAD, state.from.frames ); i++ ) {

		int32_t which = state.wanted + i;
		bool here = false;

		if ( which >= state.from.frames && ( !state.looping || reader_grows ( state.from ) ) )
			return -1;

		which %= state.from.frames;

		for ( const roll_frame& one : state.frames )
			here = here || one.which == which;

		if ( here )
			continue;

		into = -1;

		for ( int32_t k = 0; k < ROLLING_FRAMES; k++ ) {

			int32_t ahead = state.frames [ k ].which < 0 ? -1 : rolling_ahead ( state, state.frames [ k ].which );

			if ( k != state.held && ( ahead < 0 || ahead >= ROLLING_AHEAD ) )
				into = k;

		}

		return into < 0 ? -1 : which;

	}

	return -1;

}

void films::rolling_run ( void* given ) {

	roll& state = *static_cast < roll* > ( given );

	for ( ; ; ) {

		int32_t into = -1;
		int32_t which = -1;
		bool grow = false;

		{

			os::lock_hold hold ( state.lock );

			if ( state.stopping )
				return;

			grow = rolling_short ( state );
			which = grow ? -1 : rolling_next ( state, into );

			if ( which >= 0 ) {

				state.frames [ into ].which = which;
				state.frames [ into ].ready = false;
				state.frames [ into ].failed = false;

			}

		}

		if ( grow ) {

			coded_reach ( state.from.coded );

			os::lock_hold hold ( state.lock );

			coded_index ( state.from.coded, state.from.starts );
			state.from.frames = state.from.starts.count ( );

			continue;

		}

		if ( which < 0 ) {

			state.wake.wait ( );
			continue;

		}

		stock::text why;
		bool fine = reader_read ( state.from, which, state.on, state.read, why );

		if ( fine )
			rolling_paint ( state, state.frames [ into ] );

		{

			os::lock_hold hold ( state.lock );

			state.frames [ into ].ready = fine;
			state.frames [ into ].failed = !fine;

			if ( !fine )
				state.problem = why;

		}

		state.done.set ( );

	}

}

void films::rolling_paint ( roll& state, roll_frame& into ) {

	int32_t width = state.from.shape.width;
	int32_t height = state.from.shape.height;
	int32_t levels = 1;

	for ( int32_t side = stock::max ( width, height ); state.levels && side > 1; side /= 2 )
		levels++;

	into.levels.resize ( levels );
	into.levels [ 0 ].resize ( width * height * 4 );

	uint8_t* rgba = into.levels [ 0 ].data ( );

	jobs::parallel_for ( state.on, height, ROLLING_ROWS, [ & ] ( const jobs::piece& part ) {

		frame_to_rgba ( state.read, rgba, static_cast < int32_t > ( part.begin ), static_cast < int32_t > ( part.end ) );

	} );

	for ( int32_t i = 1; i < levels; i++ )
		rolling_halve ( into.levels [ i - 1 ].data ( ), stock::max ( width >> ( i - 1 ), 1 ), stock::max ( height >> ( i - 1 ), 1 ), into.levels [ i ] );

}

void films::rolling_halve ( const uint8_t* from, int32_t width, int32_t height, stock::list < uint8_t >& out ) {

	int32_t wide = stock::max ( width / 2, 1 );
	int32_t high = stock::max ( height / 2, 1 );
	int32_t beside = width > 1 ? 4 : 0;
	int32_t below = height > 1 ? width * 4 : 0;

	out.resize ( wide * high * 4 );

	for ( int32_t y = 0; y < high; y++ ) {

		const uint8_t* row = from + static_cast < int64_t > ( y * 2 ) * width * 4;
		uint8_t* to = out.data ( ) + y * wide * 4;

		for ( int32_t x = 0; x < wide; x++ )
			for ( int32_t c = 0; c < 4; c++ )
				to [ x * 4 + c ] = static_cast < uint8_t > ( ( row [ x * 8 + c ] + row [ x * 8 + beside + c ] + row [ x * 8 + below + c ] + row [ x * 8 + below + beside + c ] + 2 ) / 4 );

	}

}

bool films::rolling_short ( const roll& state ) {

	return reader_grows ( state.from ) && ( state.wanted + ROLLING_AHEAD >= state.from.frames || state.moment > state.from.starts.back ( ) );

}

int32_t films::rolling_best ( const roll& state ) {

	int32_t best = -1;
	int32_t nearest = ROLLING_FRAMES;

	for ( int32_t i = 0; i < ROLLING_FRAMES; i++ ) {

		const roll_frame& one = state.frames [ i ];
		int32_t behind = state.wanted - one.which;

		if ( behind < 0 && state.looping )
			behind += state.from.frames;

		if ( !one.ready || behind < 0 || behind >= nearest )
			continue;

		best = i;
		nearest = behind;

	}

	return best;

}

const films::roll_frame* films::rolling_show ( roll& state, double time, bool looping, int64_t patience ) {

	int64_t until = os::clock_now ( ) + patience;

	for ( ; ; ) {

		bool settled = false;

		{

			os::lock_hold hold ( state.lock );

			state.moment = time;
			state.wanted = reader_at ( state.from, time );
			state.looping = looping;

			int32_t best = rolling_best ( state );

			for ( const roll_frame& one : state.frames )
				settled = settled || ( one.which == state.wanted && ( one.ready || one.failed ) && !rolling_short ( state ) );

			if ( best >= 0 )
				state.held = best;

		}

		state.wake.set ( );

		if ( settled || os::clock_now ( ) >= until )
			break;

		state.done.wait ( ROLLING_WAIT_STEP );

	}

	return state.held >= 0 ? &state.frames [ state.held ] : nullptr;

}