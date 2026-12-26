#include "play/sketches/sketches.h"
#include "play/telling/telling.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "world/lines/lines.h"
#include "world/resources/resources.h"
#include "world/schedule/schedule.h"

constinit const char* const play::sketches_kinds [ SKETCHES_KINDS ] = { "line", "arrow", "box", "sphere", "text", "graph" };

constinit const char* const play::sketches_ways [ SKETCHES_SHIPPED ] = { "out", "hidden", "shown" };

bool play::sketches_way ( const stock::text& word, sketch_shipped& out ) {

	for ( int32_t i = 0; i < SKETCHES_SHIPPED; i++ ) {

		if ( !( word == sketches_ways [ i ] ) )
			continue;

		out = static_cast < sketch_shipped > ( i );

		return true;

	}

	return false;

}

void play::sketches_turn ( sketch_choice& choice, const stock::text& name, bool on ) {

	int32_t at = choice.names_off.find ( name );

	if ( name.empty ( ) )
		choice.off = !on;
	else if ( on && at >= 0 )
		choice.names_off.remove ( at );
	else if ( !on && at < 0 )
		choice.names_off.push ( name );

}

void play::sketches_share ( const sketches_state& from, sketches_state& to ) {

	to.on = from.on;
	sketches_choose ( to, from.choice );

}

bool play::sketches_wanted ( void* given, const char* name, const char* system ) {

	sketches_state& state = *static_cast < sketches_state* > ( given );

	if ( !state.on || state.quiet || state.choice.off || ( state.hushed && *state.hushed ) )
		return false;

	stock::spin_hold held ( state.guard );

	return state.names [ sketches_name ( state, name && name [ 0 ] ? name : system ) ].on;

}

void play::sketches_hear ( void* given, const code::module_sketch& one ) {

	sketches_state& state = *static_cast < sketches_state* > ( given );
	const lathe::sketch_shape& shape = *one.shape;
	const world::world& in = *one.from->in;

	if ( !sketches_wanted ( given, shape.name, one.system ) )
		return;

	const uint8_t* place = world::resource_read ( in, in.types.tick );
	bool graph = shape.kind == lathe::sketch_kind::GRAPH && shape.values;
	sketch_mark made;
	stock::writer words;
	lathe::tick clock;

	if ( place )
		stock::bytes_copy ( &clock, place, sizeof ( lathe::tick ) );

	if ( shape.kind == lathe::sketch_kind::WORDS && shape.words )
		telling_write ( in, shape.words, one.given, one.count, words );

	double seconds = stock::is_finite ( shape.seconds ) ? stock::clamp ( static_cast < double > ( shape.seconds ), 0.0, SKETCHES_SECONDS_MOST ) : 0.0;
	double ticks = clock.step > 0.0 ? stock::ceil ( seconds / clock.step - 1.0e-6 ) : 1.0;

	made.kind = shape.kind;
	made.flat = shape.flat;
	made.over = shape.over;
	made.phase = static_cast < int32_t > ( one.from->record->when );
	made.ticked = world::phase_ticks ( one.from->record->when );
	made.position = one.from->position;
	made.block = one.block;
	made.one = { shape.who.index, shape.who.generation };
	made.tick = made.ticked ? clock.number : state.now;
	made.until = made.tick + stock::max ( static_cast < int64_t > ( ticks ), static_cast < int64_t > ( 1 ) );
	made.from = { shape.from.x, shape.from.y, shape.from.z };
	made.to = { shape.to.x, shape.to.y, shape.to.z };
	made.turn = { shape.turn.x, shape.turn.y, shape.turn.z, shape.turn.w };
	made.color [ 0 ] = shape.color.x;
	made.color [ 1 ] = shape.color.y;
	made.color [ 2 ] = shape.color.z;
	made.color [ 3 ] = shape.color.w;
	made.least = shape.least;
	made.most = shape.most;
	made.count = graph ? stock::clamp ( shape.count, 0, SKETCHES_NUMBERS_MOST ) : stock::min ( words.size ( ), SKETCHES_LETTERS_MOST );

	stock::spin_hold held ( state.guard );

	if ( state.waiting.marks.count ( ) >= SKETCHES_MARKS_MOST ) {

		state.dropped++;

		return;

	}

	made.name = sketches_name ( state, shape.name && shape.name [ 0 ] ? shape.name : one.system );
	made.system = sketches_system ( state, one.system );
	made.first = graph ? state.waiting.numbers.count ( ) : state.waiting.letters.count ( );

	if ( graph )
		state.waiting.numbers.add ( shape.values, made.count );
	else
		state.waiting.letters.add ( words.get ( ), made.count );

	state.waiting.marks.push ( made );

}

int32_t play::sketches_name ( sketches_state& state, const char* name ) {

	for ( int32_t i = 0; i < state.names.count ( ); i++ )
		if ( stock::equal ( state.names [ i ].name.get ( ), name ) )
			return i;

	sketch_name made;

	made.name = stock::text ( name );
	made.on = !sketches_off ( state.choice, made.name );
	sketches_hue ( made.name, made.color );
	state.names.push ( stock::move ( made ) );

	return state.names.count ( ) - 1;

}

int32_t play::sketches_system ( sketches_state& state, const char* system ) {

	for ( int32_t i = 0; i < state.systems.count ( ); i++ )
		if ( stock::equal ( state.systems [ i ].get ( ), system ) )
			return i;

	state.systems.push ( stock::text ( system ) );

	return state.systems.count ( ) - 1;

}

int32_t play::sketches_who ( sketches_state& state, const world::world& in, world::entity one ) {

	if ( !one.valid ( ) )
		return SKETCHES_NOBODY;

	uint64_t key = static_cast < uint64_t > ( one.generation ) << 32 | one.index;
	const int32_t* found = state.known.find ( key );

	if ( found )
		return *found;

	sketch_who made;
	stock::writer label;

	telling_write_entity ( in, one, label );
	made.id = world::scene_key ( in, one );
	made.label = label.take ( );
	state.whos.push ( stock::move ( made ) );
	state.known.set ( key, state.whos.count ( ) - 1 );

	return state.whos.count ( ) - 1;

}

bool play::sketches_off ( const sketch_choice& choice, const stock::text& name ) {

	return choice.names_off.find ( name ) >= 0;

}

void play::sketches_hue ( const stock::text& name, float* out ) {

	uint64_t mixed = stock::hash_bytes ( name.get ( ), name.size ( ) );
	float hue = static_cast < float > ( mixed % 360u ) / 60.0f;
	float white = 0.2f + 0.15f * static_cast < float > ( ( mixed >> 32 ) % 3u );

	out [ 0 ] = white + ( 1.0f - white ) * stock::saturate ( stock::abs ( hue - 3.0f ) - 1.0f );
	out [ 1 ] = white + ( 1.0f - white ) * stock::saturate ( 2.0f - stock::abs ( hue - 2.0f ) );
	out [ 2 ] = white + ( 1.0f - white ) * stock::saturate ( 2.0f - stock::abs ( hue - 4.0f ) );
	out [ 3 ] = 1.0f;

}

void play::sketches_choose ( sketches_state& state, const sketch_choice& choice ) {

	state.choice = choice;

	for ( sketch_name& one : state.names )
		one.on = !sketches_off ( choice, one.name );

}

void play::sketches_copy ( const sketch_sheet& from, const sketch_mark& mark, sketch_sheet& to ) {

	sketch_mark made = mark;

	if ( mark.kind == lathe::sketch_kind::GRAPH ) {

		made.first = to.numbers.count ( );
		to.numbers.add ( from.numbers.data ( ) + mark.first, mark.count );

	} else {

		made.first = to.letters.count ( );
		to.letters.add ( from.letters.data ( ) + mark.first, mark.count );

	}

	to.marks.push ( made );

}

int64_t play::sketches_weigh ( const sketch_sheet& of ) {

	return static_cast < int64_t > ( of.marks.count ( ) ) * sizeof ( sketch_mark ) + of.letters.count ( ) + static_cast < int64_t > ( of.numbers.count ( ) ) * sizeof ( float );

}

int32_t play::sketches_page ( const sketches_state& state, int64_t tick ) {

	for ( int32_t i = state.pages.count ( ) - 1; i >= 0 && state.pages [ i ].tick >= tick; i-- )
		if ( state.pages [ i ].tick == tick )
			return i;

	return -1;

}

play::sketch_page& play::sketches_page_make ( sketches_state& state, int64_t tick ) {

	int32_t at = state.pages.count ( );

	while ( at > 0 && state.pages [ at - 1 ].tick >= tick )
		at--;

	if ( at < state.pages.count ( ) && state.pages [ at ].tick == tick )
		return state.pages [ at ];

	state.pages.push ( sketch_page ( ) );

	for ( int32_t i = state.pages.count ( ) - 1; i > at; i-- )
		stock::swap ( state.pages [ i ], state.pages [ i - 1 ] );

	state.pages [ at ].tick = tick;

	return state.pages [ at ];

}

void play::sketches_measure ( sketches_state& state, sketch_page& page ) {

	int64_t bytes = sketches_weigh ( page.ticked ) + sketches_weigh ( page.framed );

	state.bytes += bytes - page.bytes;
	page.bytes = bytes;

}

void play::sketches_drop ( sketches_state& state, int32_t pages ) {

	stock::list < sketch_page > kept;

	if ( pages <= 0 )
		return;

	for ( int32_t i = 0; i < state.pages.count ( ); i++ ) {

		if ( i < pages )
			state.bytes -= state.pages [ i ].bytes;
		else
			kept.push ( stock::move ( state.pages [ i ] ) );

	}

	state.pages = stock::move ( kept );

}

void play::sketches_again ( sketches_state& state, int64_t tick ) {

	int32_t at = state.on && !state.choice.off ? sketches_page ( state, tick ) : -1;

	if ( at < 0 )
		return;

	sketch_page& page = state.pages [ at ];
	sketch_sheet kept;

	for ( const sketch_mark& mark : page.ticked.marks )
		if ( !state.names [ mark.name ].on )
			sketches_copy ( page.ticked, mark, kept );

	page.ticked = stock::move ( kept );
	sketches_measure ( state, page );

}

void play::sketches_ran ( sketches_state& state, const world::world& in ) {

	state.now = telling_tick ( in );
	sketches_settle ( state, in );

	int32_t gone = 0;

	while ( !state.remembering && gone < state.pages.count ( ) && state.pages [ gone ].until <= state.now )
		gone++;

	if ( state.bytes > SKETCHES_BYTES_MOST )
		gone = stock::max ( gone, ( state.pages.count ( ) + 3 ) / 4 );

	sketches_drop ( state, gone );

}

void play::sketches_framed ( sketches_state& state, const world::world& in ) {

	int32_t at = sketches_page ( state, state.now );

	if ( at >= 0 && !state.pages [ at ].framed.marks.empty ( ) ) {

		sketch_page& page = state.pages [ at ];
		stock::list < bool > drawing;
		sketch_sheet kept;

		drawing.resize ( state.systems.count ( ) );

		for ( const sketch_mark& mark : state.waiting.marks )
			drawing [ mark.system ] = true;

		for ( const sketch_mark& mark : page.framed.marks )
			if ( mark.until > mark.tick + 1 && !drawing [ mark.system ] )
				sketches_copy ( page.framed, mark, kept );

		page.framed = stock::move ( kept );
		sketches_measure ( state, page );

	}

	sketches_settle ( state, in );

}

void play::sketches_settle ( sketches_state& state, const world::world& in ) {

	stock::spin_hold held ( state.guard );

	if ( state.waiting.marks.empty ( ) )
		return;

	stock::sort_stable ( state.waiting.marks, sketches_before );

	for ( int32_t i = 0; i < state.waiting.marks.count ( ); ) {

		int64_t tick = state.waiting.marks [ i ].tick;
		sketch_page& page = sketches_page_make ( state, tick );

		for ( ; i < state.waiting.marks.count ( ) && state.waiting.marks [ i ].tick == tick; i++ ) {

			sketch_mark& mark = state.waiting.marks [ i ];

			mark.who = sketches_who ( state, in, mark.one );
			page.until = stock::max ( page.until, mark.until );
			state.longest = stock::max ( state.longest, mark.until - tick );
			sketches_copy ( state.waiting, mark, mark.ticked ? page.ticked : page.framed );

		}

		sketches_measure ( state, page );

	}

	state.waiting.marks.clear ( );
	state.waiting.letters.clear ( );
	state.waiting.numbers.clear ( );

}

bool play::sketches_before ( const sketch_mark& a, const sketch_mark& b ) {

	if ( a.tick != b.tick )
		return a.tick < b.tick;

	if ( a.phase != b.phase )
		return a.phase < b.phase;

	if ( a.position != b.position )
		return a.position < b.position;

	return a.block < b.block;

}

void play::sketches_forget_after ( sketches_state& state, int64_t tick ) {

	while ( !state.pages.empty ( ) && state.pages.back ( ).tick > tick ) {

		state.bytes -= state.pages.back ( ).bytes;
		state.pages.pop ( );

	}

}

void play::sketches_forget_before ( sketches_state& state, int64_t tick ) {

	int32_t gone = 0;

	while ( gone < state.pages.count ( ) && state.pages [ gone ].tick < tick )
		gone++;

	sketches_drop ( state, gone );

}

void play::sketches_clear ( sketches_state& state ) {

	state.pages.clear ( );
	state.waiting = sketch_sheet ( );
	state.known = stock::table < uint64_t, int32_t > ( );
	state.whos.clear ( );
	state.longest = 1;
	state.bytes = 0;
	state.dropped = 0;

}

const play::sketches_state& play::sketches_source ( const sketches_state& state ) {

	return state.choice.server && state.server ? *state.server : state;

}

bool play::sketches_fits ( const sketches_state& state, const sketch_mark& mark ) {

	const sketch_choice& choice = state.choice;

	return !choice.off && state.names [ mark.name ].on && ( choice.system.empty ( ) || state.systems [ mark.system ] == choice.system ) && ( choice.entity == 0 || ( mark.who >= 0 && state.whos [ mark.who ].id == choice.entity ) );

}

void play::sketches_shown ( const sketches_state& state, stock::list < sketch_seen >& out ) {

	int32_t first = state.pages.count ( );

	out.clear ( );

	while ( first > 0 && state.pages [ first - 1 ].tick > state.now - state.longest )
		first--;

	for ( int32_t i = first; i < state.pages.count ( ) && state.pages [ i ].tick <= state.now; i++ ) {

		const sketch_sheet* sheets [ 2 ] = { &state.pages [ i ].ticked, &state.pages [ i ].framed };

		for ( const sketch_sheet* sheet : sheets )
			for ( const sketch_mark& mark : sheet->marks )
				if ( mark.until > state.now && sketches_fits ( state, mark ) )
					out.push ( { sheet, &mark } );

	}

}

void play::sketches_count ( const sketches_state& state, stock::list < int32_t >& out ) {

	stock::list < sketch_seen > seen;

	out.clear ( );
	out.resize ( state.names.count ( ) );
	sketches_shown ( state, seen );

	for ( const sketch_seen& one : seen )
		out [ one.mark->name ]++;

}