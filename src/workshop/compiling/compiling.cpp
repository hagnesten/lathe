#include "workshop/compiling/compiling.h"
#include "graphics/filters/filters.h"
#include "graphics/living/living.h"
#include "graphics/shifting/shifting.h"

void workshop::compiling_make ( const compile_ask& ask, graphics::paint_program& out ) {

	if ( ask.use == models::wire_use::FILTER )
		graphics::filters_compile ( ask.root, ask.paint.code, out );
	else if ( ask.use == models::wire_use::LIVE )
		graphics::living_compile ( ask.root, ask.paint.code, out );
	else if ( ask.moving.empty ( ) || !graphics::paints_named ( ask.paint ).empty ( ) )
		graphics::paints_compile ( ask.root, ask.paint, graphics::paint_use::MESH, out );
	else
		out = graphics::paint_program ( );

	if ( ask.moving.empty ( ) )
		return;

	graphics::paint_program moving;

	graphics::shifting_compile ( ask.root, ask.moving, moving );
	graphics::shifting_add ( moving, out );

}

void workshop::compiling_work ( void* given ) {

	compile_bench& bench = *static_cast < compile_bench* > ( given );

	compiling_make ( bench.given, bench.made );
	bench.ready.store_release ( 1 );

}

void workshop::compiling_ask ( compile_bench& bench, const compile_ask& ask ) {

	bench.wanted = ask;
	bench.waiting = true;

}

void workshop::compiling_drop ( compile_bench& bench ) {

	bench.wanted = compile_ask ( );
	bench.waiting = false;

}

bool workshop::compiling_take ( compile_bench& bench, graphics::paint_program& out ) {

	bool done = false;

	if ( bench.busy && bench.ready.load_acquire ( ) == 1 ) {

		bench.thread.join ( );
		bench.busy = false;
		done = !bench.waiting && !bench.wanted.root.empty ( );

		if ( done )
			out = bench.made;

		bench.made = graphics::paint_program ( );

	}

	if ( bench.busy || !bench.waiting )
		return done;

	os::thread_settings how;

	how.name = "lathe views";
	how.priority = os::thread_priority::LOW;
	bench.waiting = false;
	bench.given = bench.wanted;
	bench.ready.store ( 0 );
	bench.busy = bench.apart && bench.thread.start ( compiling_work, &bench, how );

	if ( bench.busy )
		return false;

	compiling_make ( bench.given, out );

	return true;

}

void workshop::compiling_stop ( compile_bench& bench ) {

	if ( bench.busy )
		bench.thread.join ( );

	bench.busy = false;
	bench.waiting = false;
	bench.apart = false;

}