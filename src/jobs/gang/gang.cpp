#include "jobs/gang/gang.h"
#include "stock/essentials/basics/basics.h"

void jobs::gang_clear ( gang& of ) {

	of.stages.clear ( );

}

void jobs::gang_add ( gang& to, int32_t count, int32_t grain ) {

	to.stages.emplace ( ).blocks = ( count + grain - 1 ) / grain;

}

int32_t jobs::gang_size ( const gang& of, const pool* on ) {

	int32_t most = 1;

	if ( !on || !on->running ( ) )
		return most;

	for ( const gang_stage& stage : of.stages )
		most = stock::max ( most, stage.blocks );

	return stock::min ( most, stock::min ( on->size ( ), GANG_MOST ) );

}

void jobs::gang_wait ( const gang_stage& stage ) {

	for ( int32_t turn = 0; stage.finished.load_acquire ( ) < stage.blocks; turn++ ) {

		if ( turn < GANG_SPINS )
			stock::cpu_rest ( );
		else
			os::thread_yield ( );

	}

}