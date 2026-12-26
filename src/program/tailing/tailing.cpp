#include "program/tailing/tailing.h"
#include "animation/skeletal/shelf/shelf.h"
#include "content/following/following.h"
#include "content/holding/holding.h"
#include "content/kinds/kinds.h"
#include "content/packs/mounting/mounting.h"
#include "content/settings/defaults/defaults.h"
#include "content/settings/ruling/ruling.h"
#include "content/settings/known/known.h"
#include "content/sidecars/sidecars.h"
#include "image/atlas/atlas.h"
#include "play/deciding/deciding.h"
#include "play/enacting/enacting.h"
#include "play/pages/pages.h"
#include "play/enrolling/enrolling.h"
#include "play/hearing/hearing.h"
#include "os/process/console/console.h"
#include "play/interface/interface.h"
#include "program/revising/revising.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/browsing/browsing.h"
#include "world/assets/assets.h"

program::tailing_state::~tailing_state ( ) {

	tailing_stop ( *this );

}

bool program::tailing_start ( tailing_state& state, const stock::text& project, const stock::text& game, stock::text& why ) {

	stock::text file;

	tailing_stop ( state );

	if ( !workshop::project_locate ( project, file, why ) || !workshop::project_open ( file, state.from, why ) )
		return false;

	state.source = workshop::browsing_root ( state.from );
	state.folder = stock::path_parent ( stock::path_normalize ( game ) );

	if ( stock::path_normalize ( state.source ) == state.folder ) {

		why = stock::text ( "the game cannot follow the folder it is in" );
		state.folder = stock::text ( );

		return false;

	}

	if ( state.watch.start ( state.source ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot watch " ).add ( state.source ).take ( );
		state.folder = stock::text ( );

		return false;

	}

	state.served.open ( state.source );
	content::following_start ( state.folder, state.source );

	return true;

}

void program::tailing_dress ( tailing_state& state, ship::player_state& played ) {

	revising_start ( state, played );

	if ( !state.from.style.empty ( ) )
		play::interface_style_load ( played.play.stage, state.from.folder, state.from.style );

	if ( !state.from.strings.empty ( ) )
		play::interface_strings_load ( played.play.stage, state.from.folder, state.from.strings, state.from.language );

	if ( !state.from.mixer.empty ( ) )
		played.play.hearing.mixer_file = workshop::project_path ( state.from, state.from.mixer );

}

int32_t program::tailing_take ( tailing_state& state, const stock::list < os::watch_event >& changes, ship::player_state& played, graphics::canvas& paint, stock::text& said ) {

	stock::group < stock::text > seen;
	int32_t done = 0;
	stock::text first;

	for ( const os::watch_event& one : changes ) {

		if ( one.change == os::watch_change::REMOVED || one.change == os::watch_change::OVERFLOW )
			continue;

		stock::list < stock::text > names;

		if ( content::ruling_is ( one.path ) ) {

			stock::list < content::billet_entry > packed;
			stock::text beside = stock::path_parent ( one.path );

			content::mounting_entries ( state.folder, packed );

			for ( const content::billet_entry& entry : packed )
				if ( content::known_has ( content::kinds_of ( entry.path ) ) && ( beside.empty ( ) || stock::path_holds ( stock::path_join ( state.folder, beside ), stock::path_join ( state.folder, entry.path ) ) ) )
					names.push ( entry.path );

		} else {

			names.push ( content::sidecars_is ( one.path ) ? content::sidecars_source ( one.path ) : one.path );
			tailing_models ( state, names );

		}

		for ( const stock::text& name : names ) {

			if ( !seen.add ( name ) )
				continue;

			bool taken = revising_take ( state, name, played );

			if ( !tailing_one ( state.folder, name, played, paint ) && !taken )
				continue;

			if ( done == 0 )
				first = stock::path_name ( name );

			done++;

		}

	}

	if ( done == 1 )
		said = stock::writer ( ).add ( "reloaded " ).add ( first ).take ( );
	else if ( done > 1 )
		said = stock::writer ( ).add ( "reloaded " ).add ( first ).add ( " and " ).number ( done - 1 ).add ( done == 2 ? " more file" : " more files" ).take ( );

	return done;

}

int32_t program::tailing_frame ( tailing_state& state, ship::player_state& played, graphics::canvas& paint, stock::text& said ) {

	stock::list < os::watch_event > changes;

	if ( !state.watch.watching ( ) || state.watch.poll ( changes ) != os::file_error::NONE || changes.empty ( ) )
		return 0;

	return tailing_take ( state, changes, played, paint, said );

}

void program::tailing_models ( tailing_state& state, stock::list < stock::text >& names ) {

	stock::list < stock::text > resting;
	stock::text name = names [ 0 ];
	bool part = stock::equal_folded ( stock::path_extension ( name ).get ( ), "mtl" ) || stock::equal_folded ( stock::path_extension ( name ).get ( ), "bin" );

	if ( !part && content::kinds_of ( name ) != content::asset_kind::PICTURE )
		return;

	if ( content::links_scan ( state.links, state.source ) )
		content::links_resting ( state.links, stock::path_join ( state.source, name ), resting );

	for ( const stock::text& full : resting ) {

		stock::text model;

		if ( stock::path_relative_to ( full, state.source, model ) )
			names.push ( model );

	}

}

bool program::tailing_one ( const stock::text& folder, const stock::text& relative, ship::player_state& played, graphics::canvas& paint ) {

	stock::text full = stock::path_normalize ( stock::path_join ( folder, relative ) );
	bool shelved = animation::shelf_refresh ( full.get ( ) );
	bool read = play::perusing_forget ( played.play.keeping.files, full );
	bool sheet = image::atlas_ending ( full );

	play::deciding_forget ( full );
	play::enacting_forget ( full );
	play::pages_forget ( full );

	if ( content::kinds_of ( full ) == content::asset_kind::NONE && !sheet && !stock::equal_folded ( stock::path_extension ( full ).get ( ), "baked" ) )
		return shelved || read;

	animation::shelf_forget ( full.get ( ) );
	content::holding_again ( full );

	bool heard = play::hearing_reload ( played.play.hearing, full );
	bool shown = play::screening_reload ( played.play.films, full );
	bool rows = tailing_rows ( folder, stock::path_normalize ( relative ), played );

	return graphics::canvas_reload ( paint, full ) > 0 || heard || shown || shelved || rows || read;

}

void program::tailing_say ( const stock::text& words ) {

	stock::text line = stock::writer ( ).add ( "lathe: " ).add ( words ).letter ( '\n' ).take ( );

	os::console_error ( line.get ( ), line.size ( ) );

}

bool program::tailing_rows ( const stock::text& folder, const stock::text& relative, ship::player_state& played ) {

	stock::list < play::enroll_note > notes;

	if ( !played.authored || !play::enrolling_reads ( *played.authored, relative ) )
		return false;

	bool fine = play::enrolling_load ( *played.authored, folder, relative, notes );

	for ( const play::enroll_note& one : notes )
		if ( one.failed )
			tailing_say ( stock::writer ( ).add ( one.path ).add ( ", " ).add ( one.words ).take ( ) );

	if ( played.play.in )
		world::assets_share ( *played.authored, *played.play.in );

	return fine;

}

void program::tailing_stop ( tailing_state& state ) {

	state.watch.stop ( );
	state.served.close ( );

	if ( !state.folder.empty ( ) )
		content::following_stop ( state.folder );

	state.folder = stock::text ( );
	state.scene = stock::text ( );
	state.links = content::asset_links ( );

}