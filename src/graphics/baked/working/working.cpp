#include "graphics/baked/working/working.h"
#include "jobs/pool/pool.h"
#include "stock/math/scalar/scalar.h"

void graphics::working_clear ( bake_job& job ) {

	working_drop ( job );
	job.order.sources.clear ( );
	job.order.grids.clear ( );
	job.order.light = mesh_light ( );
	job.order.stopping.store ( 0 );
	job.order.done.store ( 0 );
	job.order.total.store ( 0 );
	job.made = baked_light ( );
	job.why = stock::text ( );
	job.finished.store ( 0 );
	job.fine = false;

}

void graphics::working_begin ( bake_job& job ) {

	os::thread_settings settings;

	job.busy = true;
	settings.name = "light baker";
	settings.priority = os::thread_priority::LOW;

	if ( !job.worker.start ( working_run, &job, settings ) )
		working_run ( &job );

}

void graphics::working_run ( void* given ) {

	bake_job& job = *static_cast < bake_job* > ( given );
	jobs::pool on;

	if ( on.start ( stock::max ( jobs::pool_default_size ( ) - 1, 1 ) ) )
		job.fine = baking_make ( job.order, on, job.made, job.why );
	else
		job.why = stock::text ( "No worker could be started" );

	on.stop ( );
	job.finished.store ( 1 );

}

bool graphics::working_take ( bake_job& job ) {

	if ( !job.busy || job.finished.load ( ) == 0 )
		return false;

	if ( job.worker.started ( ) )
		job.worker.join ( );

	job.busy = false;

	return true;

}

void graphics::working_drop ( bake_job& job ) {

	job.order.stopping.store ( 1 );

	if ( job.worker.started ( ) )
		job.worker.join ( );

	job.busy = false;

}

int32_t graphics::working_percent ( const bake_job& job ) {

	int64_t total = job.order.total.load ( );

	return total > 0 ? static_cast < int32_t > ( stock::min < int64_t > ( job.order.done.load ( ) * 100 / total, 100 ) ) : 0;

}