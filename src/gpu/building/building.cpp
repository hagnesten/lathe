#include "gpu/building/building.h"
#include "gpu/device/device.h"
#include "os/process/machine/machine.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"

bool gpu::building_start ( device_record& record, wait_step resting ) {

	if ( record.building ) {

		record.building->resting = resting;

		return true;

	}

	build_crew* made = stock::create < build_crew > ( stock::memory_tag::GPU );
	int32_t wanted = stock::clamp ( os::machine_read ( ).cores - BUILDING_CORES_LEFT, 1, BUILDING_THREADS_MOST );
	os::thread_settings how;

	how.name = "lathe pipelines";
	how.priority = os::thread_priority::LOW;
	how.driver = true;
	made->resting = resting;

	while ( made->thread_count < wanted && made->threads [ made->thread_count ].start ( building_run, made, how ) )
		made->thread_count++;

	if ( made->thread_count == 0 ) {

		stock::destroy ( made );

		return false;

	}

	record.building = made;

	return true;

}

void gpu::building_stop ( device_record& record ) {

	build_crew* crew = record.building;

	if ( !crew )
		return;

	building_settle ( *crew, nullptr );
	record.pipelines.each ( [ & ] ( uint32_t, pipeline_record& each ) { building_take ( record, each ); } );
	crew->guard.take ( );
	crew->stopping = true;
	crew->work.wake_all ( );
	crew->guard.give ( );

	for ( int32_t i = 0; i < crew->thread_count; i++ )
		crew->threads [ i ].join ( );

	stock::destroy ( crew );
	record.building = nullptr;

}

void gpu::building_add ( build_crew& crew, pipeline_work* work ) {

	os::lock_hold held ( crew.guard );

	crew.jobs.push ( work );
	crew.waiting++;
	crew.work.wake_one ( );

}

int32_t gpu::building_waiting ( build_crew* crew ) {

	if ( !crew )
		return 0;

	os::lock_hold held ( crew->guard );

	return crew->waiting;

}

void gpu::building_settle ( build_crew& crew, const pipeline_work* until ) {

	crew.guard.take ( );

	while ( until ? !until->built : crew.waiting > 0 ) {

		int32_t at = until ? crew.jobs.find ( const_cast < pipeline_work* > ( until ) ) : -1;

		if ( at > 0 ) {

			pipeline_work* first = crew.jobs [ at ];

			crew.jobs [ at ] = crew.jobs [ 0 ];
			crew.jobs [ 0 ] = first;

		}

		crew.rest.wait ( crew.guard, BUILDING_REST );

		if ( !crew.resting )
			continue;

		crew.guard.give ( );
		crew.resting ( );
		crew.guard.take ( );

	}

	crew.guard.give ( );

}

void gpu::building_take ( device_record& record, pipeline_record& into ) {

	if ( !into.later )
		return;

	building_settle ( *record.building, into.later );
	into.native = into.later->kept.native;
	stock::destroy ( into.later );
	into.later = nullptr;

}

void gpu::building_run ( void* given ) {

	build_crew& crew = *static_cast < build_crew* > ( given );

	crew.guard.take ( );

	while ( !crew.stopping ) {

		if ( crew.jobs.empty ( ) ) {

			crew.work.wait ( crew.guard );

			continue;

		}

		pipeline_work* work = crew.jobs [ 0 ];

		crew.jobs.remove ( 0 );
		crew.guard.give ( );
		pipeline_build ( *work );
		crew.guard.take ( );
		work->built = true;
		crew.waiting--;
		crew.rest.wake_all ( );

	}

	crew.guard.give ( );

}