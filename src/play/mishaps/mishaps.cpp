#include "play/mishaps/mishaps.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/crashing/crashing.h"
#include "os/process/machine/machine.h"
#include "os/time/clock/clock.h"
#include "sdk/lathe/lathe.h"
#include "stock/calendar/dates/dates.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/resources/resources.h"
#include "world/store/store.h"

bool play::mishaps_begin ( mishap_state& state, const stock::text& settings, const stock::text& name, const stock::text& version ) {

	stock::text folder = stock::path_join ( settings, MISHAPS_FOLDER );
	os::machine_facts machine = os::machine_read ( );
	stock::date_parts now = stock::dates_split ( os::calendar_now ( ) );
	stock::writer about;

	if ( settings.empty ( ) || !os::folder_ready ( folder ) )
		return false;

	mishaps_find ( state, folder );
	about.add ( name ).add ( " crashed\n\nlathe      " ).add ( version ).add ( "\nstarted    " );
	stock::dates_write_day ( now, about );
	about.letter ( ' ' );
	stock::dates_write_time ( now, about );
	about.add ( " UTC\nsystem     " ).add ( os::system_name ( machine.system ) ).add ( ", " ).number ( machine.cores ).add ( " cores, " ).bytes ( machine.memory );
	state.on = os::crashing_begin ( stock::path_join ( folder, MISHAPS_NEW ), about.take ( ) );

	return state.on;

}

void play::mishaps_find ( mishap_state& state, const stock::text& folder ) {

	stock::text fresh = stock::path_join ( folder, MISHAPS_NEW );
	stock::list < uint8_t > bytes;
	int64_t size = 0;
	int64_t stamp = 0;
	stock::writer name;

	if ( os::file_size ( fresh, size ) != os::file_error::NONE || size <= 0 || size > MISHAPS_MOST || os::file_load ( fresh, bytes ) != os::file_error::NONE )
		return;

	if ( os::file_modified ( fresh, stamp ) != os::file_error::NONE )
		stamp = os::calendar_now ( );

	stock::date_parts when = stock::dates_split ( stamp );

	name.add ( MISHAPS_START );
	stock::dates_write_day ( when, name );
	name.letter ( ' ' );
	stock::dates_write_time ( when, name );
	name.add ( MISHAPS_END );
	state.report = stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	stock::text named = name.take ( );
	stock::writer safe;

	for ( int32_t i = 0; i < named.size ( ); i++ )
		safe.letter ( named [ i ] == ':' ? '-' : named [ i ] );

	state.found = stock::path_join ( folder, safe.take ( ) );

	if ( os::file_rename ( fresh, state.found, true ) != os::file_error::NONE )
		os::file_remove ( fresh );

	mishaps_prune ( folder );

}

void play::mishaps_prune ( const stock::text& folder ) {

	stock::list < os::folder_entry > all;
	stock::list < stock::text > ours;

	if ( os::folder_list ( folder, all ) != os::file_error::NONE )
		return;

	for ( const os::folder_entry& one : all )
		if ( !one.folder && !one.link && one.name.starts ( MISHAPS_START ) && one.name.ends ( MISHAPS_END ) )
			ours.push ( one.name );

	stock::sort_stable ( ours, [ ] ( const stock::text& a, const stock::text& b ) {

		return a < b;

	} );

	for ( int32_t i = 0; i < ours.count ( ) - MISHAPS_KEPT; i++ )
		os::file_remove ( stock::path_join ( folder, ours [ i ] ) );

}

void play::mishaps_give ( const mishap_state& state, world::world& into ) {

	uint8_t* cell = state.report.empty ( ) || into.types.last_crash < 0 ? nullptr : world::resource_add ( into, into.types.last_crash );
	world::store_handle handle;

	if ( !cell )
		return;

	stock::bytes_copy ( &handle, cell + __builtin_offsetof ( lathe::last_crash, report ), sizeof ( handle ) );
	world::store_text_set ( into.data, handle, state.report.get ( ) );
	stock::bytes_copy ( cell + __builtin_offsetof ( lathe::last_crash, report ), &handle, sizeof ( handle ) );

}

void play::mishaps_hear ( mishap_state& state, const telling_state& told, int64_t tick ) {

	if ( !state.on )
		return;

	os::crashing_tick ( tick );

	if ( told.serial < state.heard )
		state.heard = 0;

	int32_t first = told.lines.count ( );

	while ( first > 0 && told.lines [ first - 1 ].serial > state.heard && told.lines.count ( ) - first < CRASHING_LINES )
		first--;

	for ( int32_t i = first; i < told.lines.count ( ); i++ )
		os::crashing_say ( stock::writer ( ).add ( telling_level_name ( told.lines [ i ].level ) ).add ( ", tick " ).number ( told.lines [ i ].tick ).add ( ": " ).add ( told.lines [ i ].words ).take ( ) );

	state.heard = told.serial;

}

void play::mishaps_end ( mishap_state& state ) {

	if ( state.on )
		os::crashing_end ( );

	state.on = false;

}