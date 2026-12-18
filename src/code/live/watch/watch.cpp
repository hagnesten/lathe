#include "code/live/watch/watch.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "stock/codecs/hashing/hashing.h"

code::live_watch::~live_watch ( ) {

	watch_stop ( *this );

}

bool code::watch_start ( live_watch& watch, const toolset& tools, const build_request& asked, const stock::text& folder ) {

	watch_stop ( watch );
	watch.tools = tools;
	watch.asked = asked;
	watch.folder = folder;
	watch.seen = watch_signature ( folder );
	watch.pending = watch.seen;
	watch.stop = false;
	watch.ready = false;
	watch.held = false;

	os::thread_settings how;

	how.name = "lathe live watch";
	how.priority = os::thread_priority::LOW;

	return watch.worker.start ( watch_loop, &watch, how );

}

void code::watch_stop ( live_watch& watch ) {

	if ( !watch.worker.started ( ) )
		return;

	{

		os::lock_hold hold ( watch.guard );

		watch.stop = true;
		watch.wake.wake_all ( );

	}

	watch.worker.join ( );

}

bool code::watch_take ( live_watch& watch, bool& fine, stock::text& library, problems& report, int64_t& took ) {

	os::lock_hold hold ( watch.guard );

	if ( !watch.ready )
		return false;

	fine = watch.fine;
	library = watch.library;
	report = watch.report;
	took = watch.took;
	watch.ready = false;
	watch.held = true;

	return true;

}

void code::watch_done ( live_watch& watch ) {

	os::lock_hold hold ( watch.guard );

	watch.held = false;
	watch.wake.wake_all ( );

}

uint64_t code::watch_signature ( const stock::text& folder ) {

	stock::list < os::folder_entry > found;
	uint64_t hash = stock::hash_of ( folder );

	if ( os::folder_walk ( folder, found ) != os::file_error::NONE )
		return hash;

	for ( const os::folder_entry& entry : found ) {

		const int64_t facts [ 2 ] = { entry.size, entry.modified };

		hash = stock::hash_bytes ( entry.name.get ( ), entry.name.size ( ), hash );
		hash = stock::hash_bytes ( facts, sizeof ( facts ), hash );

	}

	return hash;

}

void code::watch_loop ( void* given ) {

	live_watch& watch = *static_cast < live_watch* > ( given );

	while ( true ) {

		{

			os::lock_hold hold ( watch.guard );

			if ( !watch.stop )
				watch.wake.wait ( watch.guard, WATCH_PAUSE );

			if ( watch.stop )
				return;

			if ( watch.ready || watch.held )
				continue;

		}

		uint64_t now = watch_signature ( watch.folder );

		if ( now == watch.seen )
			continue;

		if ( now != watch.pending ) {

			watch.pending = now;

			continue;

		}

		watch.seen = now;

		build_result made;
		int64_t began = os::clock_now ( );
		bool fine = build_module ( watch.tools, watch.asked, made );

		os::lock_hold hold ( watch.guard );

		watch.fine = fine;
		watch.library = made.library;
		watch.report = made.report;
		watch.took = os::clock_now ( ) - began;
		watch.builds++;
		watch.ready = true;

	}

}