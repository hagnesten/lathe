#include "code/live/watch/watch.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/strings/writer/writer.h"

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
	watch.forced = false;
	watch.fresh = false;
	watch.building = false;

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

void code::watch_force ( live_watch& watch, bool fresh ) {

	os::lock_hold hold ( watch.guard );

	watch.forced = true;
	watch.fresh = watch.fresh || fresh;
	watch.wake.wake_all ( );

}

bool code::watch_building ( live_watch& watch ) {

	os::lock_hold hold ( watch.guard );

	return watch.building || watch.forced;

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

bool code::watch_lists ( const stock::list < stock::text >& sources, const stock::text& path ) {

	stock::text full = build_absolute ( path );

	for ( const stock::text& one : sources )
		if ( build_absolute ( one ) == full )
			return true;

	return false;

}

void code::watch_sources ( build_request& asked, const stock::text& folder ) {

	build_request found;
	stock::list < stock::text > kept;
	stock::text root = stock::writer ( ).add ( build_absolute ( folder ) ).letter ( '/' ).take ( );

	if ( !build_gather_folder ( folder, found ) )
		return;

	for ( const stock::text& one : asked.sources )
		if ( !build_absolute ( one ).starts ( root.get ( ) ) || watch_lists ( found.sources, one ) )
			kept.push ( one );

	for ( const stock::text& one : found.sources )
		if ( !watch_lists ( asked.sources, one ) )
			kept.push ( one );

	asked.sources = stock::move ( kept );
	asked.outside = found.outside;

}

void code::watch_loop ( void* given ) {

	live_watch& watch = *static_cast < live_watch* > ( given );

	while ( true ) {

		bool forced = false;
		bool fresh = false;

		{

			os::lock_hold hold ( watch.guard );

			if ( !watch.stop && ( !watch.forced || watch.ready || watch.held ) )
				watch.wake.wait ( watch.guard, WATCH_PAUSE );

			if ( watch.stop )
				return;

			if ( watch.ready || watch.held )
				continue;

			forced = watch.forced;
			fresh = watch.fresh;
			watch.building = forced;
			watch.forced = false;
			watch.fresh = false;

		}

		uint64_t now = watch_signature ( watch.folder );

		if ( !forced && now == watch.seen )
			continue;

		if ( !forced && now != watch.pending ) {

			watch.pending = now;

			continue;

		}

		watch.seen = now;
		watch.pending = now;

		{

			os::lock_hold hold ( watch.guard );

			watch.building = true;

		}

		build_request asked = watch.asked;
		build_result made;
		int64_t began = os::clock_now ( );

		asked.fresh = fresh;
		watch_sources ( asked, watch.folder );

		bool fine = build_module ( watch.tools, asked, made );

		os::lock_hold hold ( watch.guard );

		watch.fine = fine;
		watch.library = made.library;
		watch.report = made.report;
		watch.took = os::clock_now ( ) - began;
		watch.builds++;
		watch.building = false;
		watch.ready = true;

	}

}