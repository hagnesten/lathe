#include "jobs/crew/crew.h"
#include "os/threading/thread_storage/thread_storage.h"
#include "stock/memory/allocator/allocator.h"

constinit jobs::crew_shared jobs::crew_now;

jobs::pool* jobs::crew_hold ( ) {

	stock::spin_hold guarded ( crew_now.guard );

	if ( crew_now.holders == 0 ) {

		crew_now.workers = stock::create < pool > ( stock::memory_tag::JOBS );

		if ( !crew_now.workers->start ( ) ) {

			stock::destroy ( crew_now.workers );
			crew_now.workers = nullptr;

			return nullptr;

		}

		os::thread_block_now ( ).worker = crew_now.workers->workers [ 0 ].before;

	}

	crew_now.holders++;

	return crew_now.workers;

}

void jobs::crew_release ( pool*& held ) {

	if ( !held )
		return;

	stock::spin_hold guarded ( crew_now.guard );

	held = nullptr;

	if ( --crew_now.holders > 0 )
		return;

	crew_now.workers->stop ( );
	stock::destroy ( crew_now.workers );
	crew_now.workers = nullptr;

}