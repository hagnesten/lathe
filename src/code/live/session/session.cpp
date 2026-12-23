#include "code/live/session/session.h"
#include "world/binary/binary.h"
#include "world/patterns/patterns.h"
#include "os/files/files/files.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"

code::live_session::~live_session ( ) {

	live_stop ( *this );

}

void code::live_start ( live_session& session, world::world& in, world::schedule& plan ) {

	live_stop ( session );
	session.in = &in;
	session.plan = &plan;
	module_host_start ( session.host, in, plan );

}

void code::live_stop ( live_session& session ) {

	if ( session.plan && !session.modules.empty ( ) ) {

		stock::list < world::system_record > kept;

		live_engine_systems ( *session.plan, kept );
		*session.plan = world::schedule ( );

		for ( const world::system_record& record : kept )
			world::schedule_add ( *session.plan, record );

		world::schedule_build ( *session.plan );

	}

	module_host_stop ( session.host );

	for ( live_module* one : session.modules ) {

		if ( one->previous )
			stock::destroy ( one->previous );

		if ( one->loaded )
			stock::destroy ( one->loaded );

		stock::destroy ( one );

	}

	session.modules.clear ( );
	live_forget ( session );
	session.settling = LIVE_NONE;
	session.in = nullptr;
	session.plan = nullptr;

}

int32_t code::live_add ( live_session& session, const toolset& tools, const build_request& asked, build_result& made ) {

	if ( !session.in || !session.plan ) {

		session.problem = stock::text ( "the live session has no world" );

		return LIVE_NONE;

	}

	if ( !build_module ( tools, asked, made ) ) {

		session.problem = stock::text ( "the module did not build" );

		return LIVE_NONE;

	}

	live_module* one = stock::create < live_module > ( stock::memory_tag::CODE );
	stock::text why;

	one->request = asked;
	one->loaded = stock::create < loaded_module > ( stock::memory_tag::CODE );
	one->serial = 1;
	os::file_modified ( made.library, one->library_time );

	if ( !load_module ( made.library, one->serial, *one->loaded, why ) || !module_register ( session.host, one->loaded->entry, why ) || !world::schedule_build ( *session.plan ) ) {

		session.problem = why.empty ( ) ? session.plan->problem : why;
		stock::destroy ( one->loaded );
		stock::destroy ( one );

		return LIVE_NONE;

	}

	session.modules.push ( one );
	world::leftovers_settle ( *session.in );

	return session.modules.count ( ) - 1;

}

bool code::live_update ( live_session& session, const toolset& tools, int32_t module, build_result& made, bool& swapped ) {

	swapped = false;

	if ( module < 0 || module >= session.modules.count ( ) )
		return false;

	if ( session.settling != LIVE_NONE && !live_settle ( session, true ) )
		return false;

	live_module& one = *session.modules [ module ];

	if ( !build_module ( tools, one.request, made ) ) {

		session.problem = stock::text ( "the module did not build; the running code is kept" );

		return false;

	}

	int64_t time = 0;

	os::file_modified ( made.library, time );

	if ( !made.linked && time == one.library_time )
		return true;

	if ( !live_swap ( session, module, made.library ) )
		return false;

	one.library_time = time;
	swapped = true;

	return true;

}

bool code::live_swap ( live_session& session, int32_t module, const stock::text& library ) {

	if ( module < 0 || module >= session.modules.count ( ) || !session.in || !session.plan )
		return false;

	if ( session.settling != LIVE_NONE && !live_settle ( session, true ) )
		return false;

	live_module& one = *session.modules [ module ];
	loaded_module* fresh = stock::create < loaded_module > ( stock::memory_tag::CODE );
	stock::text why;

	if ( !load_module ( library, one.serial + 1, *fresh, why ) ) {

		session.problem = why;
		stock::destroy ( fresh );

		return false;

	}

	stock::list < module_entry > entries;

	stock::lines_writer words;

	world::binary_write ( *session.in, session.before );
	world::leftovers_gather ( *session.in, words );
	session.words = words.out.take ( );
	session.kept = session.in->leftovers;
	live_entries ( session, module, fresh->entry, entries );

	if ( !live_rebuild ( session, entries, session.before, why ) ) {

		stock::text again;
		stock::writer said;

		live_entries ( session, LIVE_NONE, nullptr, entries );
		live_rebuild ( session, entries, session.before, again );
		said.add ( "the new code was not swapped in: " ).add ( why );
		session.problem = stock::text ( said.get ( ), said.size ( ) );
		live_forget ( session );
		stock::destroy ( fresh );

		return false;

	}

	one.previous = one.loaded;
	one.loaded = fresh;
	one.serial++;
	session.settling = module;
	session.swaps++;

	return true;

}

void code::live_forget ( live_session& session ) {

	session.before.clear ( );
	session.words = stock::text ( );
	session.kept = world::leftover_store ( );

}

bool code::live_settle ( live_session& session, bool keep ) {

	if ( session.settling == LIVE_NONE )
		return true;

	live_module& one = *session.modules [ session.settling ];

	if ( keep ) {

		if ( one.previous )
			stock::destroy ( one.previous );

		one.previous = nullptr;
		session.settling = LIVE_NONE;
		live_forget ( session );

		return true;

	}

	stock::list < module_entry > entries;
	stock::text why;

	live_entries ( session, session.settling, one.previous ? one.previous->entry : nullptr, entries );

	bool fine = live_rebuild ( session, entries, session.before, why );

	if ( one.previous ) {

		stock::destroy ( one.loaded );
		one.loaded = one.previous;
		one.previous = nullptr;

	}

	session.settling = LIVE_NONE;
	live_forget ( session );
	session.rollbacks++;
	session.problem = fine ? stock::text ( "the new code failed its first tick; the world and the old code are back" ) : why;

	return fine;

}

bool code::live_rebuild ( live_session& session, const stock::list < module_entry >& entries, const stock::list < uint8_t >& state, stock::text& why ) {

	world::world& in = *session.in;
	world::schedule& plan = *session.plan;
	stock::list < world::system_record > kept;

	live_engine_systems ( plan, kept );
	module_host_stop ( session.host );
	plan = world::schedule ( );
	world::world_start ( in );
	module_host_start ( session.host, in, plan );

	for ( const world::system_record& record : kept )
		world::schedule_add ( plan, record );

	for ( module_entry entry : entries )
		if ( !module_register ( session.host, entry, why ) )
			return false;

	if ( !world::binary_read ( in, state.data ( ), state.count ( ), why ) )
		return false;

	in.leftovers = session.kept;
	world::leftovers_settle ( in );
	world::leftovers_take ( in, session.words.get ( ), session.words.size ( ) );

	if ( !world::schedule_build ( plan ) ) {

		why = plan.problem;

		return false;

	}

	world::patterns_build ( in );

	return true;

}

void code::live_engine_systems ( const world::schedule& plan, stock::list < world::system_record >& out ) {

	out.clear ( );

	for ( const world::system_record& record : plan.systems )
		if ( record.run != module_system_run )
			out.push ( record );

}

void code::live_entries ( const live_session& session, int32_t replace, module_entry with, stock::list < module_entry >& out ) {

	out.clear ( );

	for ( int32_t i = 0; i < session.modules.count ( ); i++ )
		out.push ( i == replace ? with : session.modules [ i ]->loaded->entry );

}