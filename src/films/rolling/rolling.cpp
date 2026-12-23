#include "films/rolling/rolling.h"
#include "jobs/loops/loops.h"
#include "os/time/clock/clock.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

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

	if ( state.worker.start ( rolling_run, &state, settings ) )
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
			here = here || ( one.which == which && rolling_covers ( state, one ) );

		if ( here )
			continue;

		into = -1;

		for ( int32_t k = 0; k < ROLLING_FRAMES; k++ ) {

			int32_t ahead = state.frames [ k ].which < 0 ? -1 : rolling_ahead ( state, state.frames [ k ].which );

			if ( k != state.held && ( ahead < 0 || ahead >= ROLLING_AHEAD || !rolling_covers ( state, state.frames [ k ] ) ) )
				into = k;

		}

		return into < 0 ? -1 : which;

	}

	return -1;

}

void films::rolling_run ( void* given ) {

	roll& state = *static_cast < roll* > ( given );

	if ( state.on.start ( stock::clamp ( jobs::pool_default_size ( ) - 2, 1, ROLLING_WORKERS_MOST ) ) || state.on.start ( 1 ) )
		rolling_feed ( state );

	state.on.stop ( );

}

void films::rolling_feed ( roll& state ) {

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
				state.frames [ into ].made = ++state.made;
				state.frames [ into ].part = rolling_part ( state, 1 );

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
		bool fine = rolling_read ( state, state.frames [ into ], why );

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

void films::rolling_look ( roll& state, const roll_view& view ) {

	os::lock_hold hold ( state.lock );

	state.view = view;

}

films::reel_part films::rolling_part ( const roll& state, int32_t beside ) {

	reel_part part;

	if ( !reader_tiled ( state.from ) )
		return part;

	const roll_view& view = state.view;
	const frame_shape& whole = state.from.shape;
	int32_t last = state.from.reel.head.levels - 1;

	while ( part.level < last && stock::max ( whole.width, whole.height ) >> part.level > ROLLING_SIDE_MOST )
		part.level++;

	while ( part.level < last && whole.width >> ( part.level + 1 ) >= view.across )
		part.level++;

	frame_shape here = frame_level ( whole, part.level );
	int32_t across = press_across ( here.width );
	int32_t down = press_across ( here.height );
	int32_t right = stock::to_int32 ( stock::ceil ( stock::clamp ( view.right, 0.0, 1.0 ) * here.width / PRESSING_TILE ) ) + beside;
	int32_t bottom = stock::to_int32 ( stock::ceil ( stock::clamp ( view.bottom, 0.0, 1.0 ) * here.height / PRESSING_TILE ) ) + beside;

	part.left = stock::clamp ( stock::to_int32 ( stock::floor ( stock::clamp ( view.left, 0.0, 1.0 ) * here.width / PRESSING_TILE ) ) - beside, 0, across - 1 );
	part.top = stock::clamp ( stock::to_int32 ( stock::floor ( stock::clamp ( view.top, 0.0, 1.0 ) * here.height / PRESSING_TILE ) ) - beside, 0, down - 1 );
	part.across = stock::clamp ( right, part.left + 1, across ) - part.left;
	part.down = stock::clamp ( bottom, part.top + 1, down ) - part.top;

	return part;

}

bool films::rolling_covers ( const roll& state, const roll_frame& one ) {

	reel_part part = rolling_part ( state, 0 );

	return part.level == one.part.level && part.left >= one.part.left && part.top >= one.part.top && part.left + part.across <= one.part.left + one.part.across && part.top + part.down <= one.part.top + one.part.down;

}

int32_t films::rolling_small ( const roll& state ) {

	int32_t level = 0;

	while ( stock::max ( state.from.shape.width, state.from.shape.height ) >> level > ROLLING_SMALL )
		level++;

	return level;

}

bool films::rolling_read ( roll& state, roll_frame& into, stock::text& why ) {

	into.small.clear ( );

	if ( !reader_tiled ( state.from ) ) {

		if ( !reader_read ( state.from, into.which, state.on, state.read, why ) )
			return false;

		rolling_paint ( state, into );

		return true;

	}

	reel_part whole = reel_whole ( state.from.shape, into.part.level );
	reel_part small = reel_whole ( state.from.shape, rolling_small ( state ) );

	if ( into.part.across < whole.across || into.part.down < whole.down ) {

		if ( !reader_read_part ( state.from, into.which, small, state.on, state.read, why ) )
			return false;

		into.small_width = state.read.shape.width;
		into.small_height = state.read.shape.height;
		into.small.resize ( into.small_width * into.small_height * 4 );
		frame_to_rgba ( state.read, into.small.data ( ), 0, into.small_height );

	}

	if ( !reader_read_part ( state.from, into.which, into.part, state.on, state.read, why ) )
		return false;

	rolling_paint ( state, into );

	return true;

}

void films::rolling_paint ( roll& state, roll_frame& into ) {

	into.width = state.read.shape.width;
	into.height = state.read.shape.height;

	int32_t side = reader_tiled ( state.from ) ? PRESSING_TILE : stock::max ( into.width, into.height );
	int32_t levels = 1;

	for ( ; state.levels && side > 1; side /= 2 )
		levels++;

	into.levels.resize ( levels );
	into.levels [ 0 ].resize ( into.width * into.height * 4 );

	uint8_t* rgba = into.levels [ 0 ].data ( );

	jobs::parallel_for ( state.on, into.height, ROLLING_ROWS, [ & ] ( const jobs::piece& part ) {

		frame_to_rgba ( state.read, rgba, static_cast < int32_t > ( part.begin ), static_cast < int32_t > ( part.end ) );

	} );

	rolling_halves ( into.levels, into.width, into.height, levels );

}

void films::rolling_halves ( stock::list < stock::list < uint8_t > >& levels, int32_t width, int32_t height, int32_t count ) {

	levels.resize ( count );

	for ( int32_t i = 1; i < count; i++ )
		rolling_halve ( levels [ i - 1 ].data ( ), stock::max ( width >> ( i - 1 ), 1 ), stock::max ( height >> ( i - 1 ), 1 ), levels [ i ] );

}

bool films::rolling_fill ( const roll& state, const roll_frame& from, stock::list < roll_piece >& out ) {

	frame_shape whole = frame_level ( state.from.shape, from.part.level );
	const roll_view& view = state.view;
	int32_t left = stock::to_int32 ( stock::floor ( stock::clamp ( view.left, 0.0, 1.0 ) * whole.width / PRESSING_TILE ) );
	int32_t top = stock::to_int32 ( stock::floor ( stock::clamp ( view.top, 0.0, 1.0 ) * whole.height / PRESSING_TILE ) );
	int32_t right = stock::to_int32 ( stock::ceil ( stock::clamp ( view.right, 0.0, 1.0 ) * whole.width / PRESSING_TILE ) );
	int32_t bottom = stock::to_int32 ( stock::ceil ( stock::clamp ( view.bottom, 0.0, 1.0 ) * whole.height / PRESSING_TILE ) );

	out.clear ( );

	for ( int32_t y = top; !from.small.empty ( ) && y < bottom; y++ ) {

		for ( int32_t x = left; x < right; x++ ) {

			if ( x >= from.part.left && x < from.part.left + from.part.across && y >= from.part.top && y < from.part.top + from.part.down )
				continue;

			if ( out.count ( ) >= ROLLING_FILL_MOST )
				return false;

			roll_piece& made = out.push ( roll_piece ( ) );

			made.x = x * PRESSING_TILE;
			made.y = y * PRESSING_TILE;
			made.width = stock::min ( whole.width - made.x, PRESSING_TILE );
			made.height = stock::min ( whole.height - made.y, PRESSING_TILE );

		}

	}

	for ( roll_piece& one : out ) {

		rolling_stretch ( from, whole, one );
		rolling_halves ( one.levels, one.width, one.height, from.levels.count ( ) );

	}

	return true;

}

void films::rolling_stretch ( const roll_frame& from, const frame_shape& whole, roll_piece& into ) {

	into.levels.resize ( 1 );
	into.levels [ 0 ].resize ( into.width * into.height * 4 );

	uint8_t* to = into.levels [ 0 ].data ( );

	for ( int32_t y = 0; y < into.height; y++ ) {

		int32_t deep = stock::clamp ( static_cast < int32_t > ( ( ( into.y + y ) * 2ll + 1 ) * from.small_height * 128 / whole.height ) - 128, 0, ( from.small_height - 1 ) * 256 );
		int32_t below = deep & 255;
		const uint8_t* a = from.small.data ( ) + static_cast < int64_t > ( deep >> 8 ) * from.small_width * 4;
		const uint8_t* b = below > 0 ? a + from.small_width * 4 : a;

		for ( int32_t x = 0; x < into.width; x++ ) {

			int32_t wide = stock::clamp ( static_cast < int32_t > ( ( ( into.x + x ) * 2ll + 1 ) * from.small_width * 128 / whole.width ) - 128, 0, ( from.small_width - 1 ) * 256 );
			int32_t beside = wide & 255;
			int32_t left = ( wide >> 8 ) * 4;
			int32_t right = beside > 0 ? left + 4 : left;

			for ( int32_t c = 0; c < 4; c++ ) {

				int32_t above = a [ left + c ] * ( 256 - beside ) + a [ right + c ] * beside;
				int32_t under = b [ left + c ] * ( 256 - beside ) + b [ right + c ] * beside;

				*to++ = static_cast < uint8_t > ( ( above * ( 256 - below ) + under * below + 32768 ) >> 16 );

			}

		}

	}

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
	int32_t nearest = ROLLING_FRAMES * 2;

	for ( int32_t i = 0; i < ROLLING_FRAMES; i++ ) {

		const roll_frame& one = state.frames [ i ];
		int32_t behind = state.wanted - one.which;

		if ( behind < 0 && state.looping )
			behind += state.from.frames;

		int32_t far = behind * 2 + ( rolling_covers ( state, one ) ? 0 : 1 );

		if ( !one.ready || behind < 0 || far >= nearest )
			continue;

		best = i;
		nearest = far;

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
				settled = settled || ( one.which == state.wanted && ( one.failed || ( one.ready && rolling_covers ( state, one ) ) ) && !rolling_short ( state ) );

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