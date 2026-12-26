#include "ship/mods/mods.h"
#include "content/links/links.h"
#include "content/packs/mounting/mounting.h"
#include "content/packs/reading/reading.h"
#include "content/packs/writing/writing.h"
#include "content/sidecars/sidecars.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/formats/lines/lines.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/paths/paths.h"

void ship::mods_about_write ( const mod_about& about, stock::writer& out ) {

	const char* words [ 5 ] = { "title", "author", "version", "about", "game" };
	const stock::text* values [ 5 ] = { &about.title, &about.author, &about.version, &about.about, &about.game };
	stock::lines_writer to;

	stock::lines_word ( to, "lathe" );
	stock::lines_word ( to, "mod" );
	stock::lines_integer ( to, MODS_VERSION );
	stock::lines_end ( to );

	for ( int32_t i = 0; i < 5; i++ ) {

		if ( values [ i ]->empty ( ) )
			continue;

		stock::lines_word ( to, words [ i ] );
		stock::lines_text ( to, values [ i ]->get ( ), values [ i ]->size ( ) );
		stock::lines_end ( to );

	}

	out.add ( to.out.get ( ), to.out.size ( ) );

}

bool ship::mods_about_read ( const char* letters, int32_t size, mod_about& out, stock::text& why ) {

	const char* words [ 5 ] = { "title", "author", "version", "about", "game" };
	stock::text* values [ 5 ] = { &out.title, &out.author, &out.version, &out.about, &out.game };
	stock::lines_document document;

	if ( !stock::lines_read ( letters, size, document ) || !stock::lines_heads ( document, "mod" ) ) {

		why = stock::text ( MODS_ABOUT " cannot be read" );

		return false;

	}

	if ( stock::lines_version ( document ) != MODS_VERSION ) {

		why = stock::text ( "it is made for another version of Lathe" );

		return false;

	}

	for ( int32_t line = 1; line < stock::lines_count ( document ); line++ )
		for ( int32_t i = 0; i < 5; i++ )
			if ( stock::lines_word_is ( document, line, 0, words [ i ] ) && !stock::lines_words ( document, line, 1, *values [ i ] ) ) {

				why = stock::writer ( ).add ( MODS_ABOUT ", line " ).number ( line + 1 ).add ( " cannot be read" ).take ( );

				return false;

			}

	return true;

}

void ship::mods_look ( const stock::text& folder, const stock::text& settings, const stock::text& game, stock::list < game_mod >& out ) {

	out.clear ( );

	if ( !settings.empty ( ) )
		mods_look_in ( stock::path_join ( settings, MODS_FOLDER ), game, out );

	mods_look_in ( stock::path_join ( folder, MODS_FOLDER ), game, out );
	stock::sort_stable ( out, [ ] ( const game_mod& a, const game_mod& b ) {

		return a.name < b.name;

	} );

	if ( !settings.empty ( ) )
		mods_arrange ( settings, out );

}

void ship::mods_look_in ( const stock::text& folder, const stock::text& game, stock::list < game_mod >& out ) {

	stock::list < os::folder_entry > found;

	if ( os::folder_list ( folder, found ) != os::file_error::NONE )
		return;

	for ( const os::folder_entry& one : found ) {

		if ( one.folder || !one.name.ends ( BILLET_ENDING ) || out.count ( ) >= MODS_MOST || mods_find ( out, stock::path_stem ( one.name ) ) >= 0 )
			continue;

		game_mod made;

		made.name = stock::path_stem ( one.name );
		made.path = stock::path_join ( folder, one.name );
		mods_open ( made, game );
		out.push ( stock::move ( made ) );

	}

}

void ship::mods_open ( game_mod& one, const stock::text& game ) {

	content::billet* pack = stock::create < content::billet > ( stock::memory_tag::ASSETS );
	const content::billet_entry* entry = nullptr;
	stock::list < uint8_t > bytes;

	if ( content::billet_open ( one.path, nullptr, *pack, one.trouble ) ) {

		entry = content::billet_find ( *pack, stock::text ( MODS_ABOUT ) );

		if ( !entry || entry->gone || entry->size > MODS_ABOUT_MOST || !content::billet_load ( *pack, *entry, bytes ) )
			one.trouble = stock::text ( "it is not a mod; it has no " MODS_ABOUT );
		else if ( mods_about_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), one.about, one.trouble ) && !one.about.game.empty ( ) && !( one.about.game == game ) )
			one.trouble = stock::writer ( ).add ( "it is made for " ).add ( one.about.game ).take ( );

	}

	stock::destroy ( pack );

}

int32_t ship::mods_find ( const stock::list < game_mod >& all, const stock::text& name ) {

	for ( int32_t i = 0; i < all.count ( ); i++ )
		if ( all [ i ].name == name )
			return i;

	return -1;

}

void ship::mods_arrange ( const stock::text& settings, stock::list < game_mod >& all ) {

	stock::text path = stock::path_join ( settings, MODS_LIST );
	stock::list < uint8_t > bytes;
	stock::lines_document document;
	stock::list < game_mod > sorted;

	if ( os::file_load ( path, bytes ) != os::file_error::NONE || !stock::lines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), document ) || !stock::lines_heads ( document, "mods" ) )
		return;

	for ( int32_t line = 1; line < stock::lines_count ( document ); line++ ) {

		stock::text name;
		bool on = stock::lines_word_is ( document, line, 0, "on" );

		if ( ( !on && !stock::lines_word_is ( document, line, 0, "off" ) ) || !stock::lines_words ( document, line, 1, name ) )
			continue;

		int32_t at = mods_find ( all, name );

		if ( at < 0 )
			continue;

		all [ at ].on = on;
		sorted.push ( stock::move ( all [ at ] ) );
		all.remove ( at );

	}

	for ( game_mod& one : all )
		sorted.push ( stock::move ( one ) );

	all = stock::move ( sorted );

}

bool ship::mods_keep ( const stock::text& settings, const stock::list < game_mod >& all ) {

	stock::lines_writer to;

	stock::lines_word ( to, "lathe" );
	stock::lines_word ( to, "mods" );
	stock::lines_integer ( to, MODS_VERSION );
	stock::lines_end ( to );

	for ( const game_mod& one : all ) {

		stock::lines_word ( to, one.on ? "on" : "off" );
		stock::lines_text ( to, one.name.get ( ), one.name.size ( ) );
		stock::lines_end ( to );

	}

	return !settings.empty ( ) && os::folder_ready ( settings ) && os::file_save ( stock::path_join ( settings, MODS_LIST ), to.out.get ( ), to.out.size ( ) ) == os::file_error::NONE;

}

bool ship::mods_switch ( const stock::text& settings, stock::list < game_mod >& all, const stock::text& name, bool on, stock::text& why ) {

	int32_t at = mods_find ( all, name );

	if ( at < 0 ) {

		why = stock::writer ( ).add ( "there is no mod named " ).add ( name ).take ( );

		return false;

	}

	all [ at ].on = on;

	if ( mods_keep ( settings, all ) )
		return true;

	why = stock::text ( "the list of mods cannot be written" );

	return false;

}

bool ship::mods_move ( const stock::text& settings, stock::list < game_mod >& all, const stock::text& name, int32_t to, stock::text& why ) {

	int32_t at = mods_find ( all, name );

	if ( at < 0 ) {

		why = stock::writer ( ).add ( "there is no mod named " ).add ( name ).take ( );

		return false;

	}

	game_mod moved = stock::move ( all [ at ] );

	all.remove ( at );
	all.insert ( to < 0 ? 0 : to > all.count ( ) ? all.count ( ) : to, stock::move ( moved ) );

	if ( mods_keep ( settings, all ) )
		return true;

	why = stock::text ( "the list of mods cannot be written" );

	return false;

}

void ship::mods_mount ( const stock::text& root, stock::list < game_mod >& all ) {

	for ( game_mod& one : all )
		if ( one.on && one.trouble.empty ( ) )
			one.used = content::mounting_add ( root, one.path, one.trouble, stock::text ( ), true );

}

void ship::mods_list_write ( const stock::list < game_mod >& all, stock::writer& out ) {

	for ( const game_mod& one : all ) {

		out.add ( one.on ? "on   " : "off  " ).add ( one.name );

		if ( !one.about.title.empty ( ) )
			out.add ( ", " ).add ( one.about.title );

		if ( !one.about.version.empty ( ) )
			out.letter ( ' ' ).add ( one.about.version );

		if ( !one.about.author.empty ( ) )
			out.add ( " by " ).add ( one.about.author );

		if ( !one.trouble.empty ( ) )
			out.add ( "; left out: " ).add ( one.trouble );

		out.letter ( '\n' );

	}

}

bool ship::mods_make ( const stock::text& folder, const stock::text& to, const mod_about& about, int32_t& files, stock::text& why ) {

	stock::list < os::folder_entry > found;
	stock::list < content::billet_source > sources;
	content::billet_report report;
	stock::text words = stock::writer ( ).add ( to ).add ( ".about" ).take ( );
	stock::text given = stock::path_join ( folder, MODS_ABOUT );
	stock::writer lines;
	stock::text spare;

	files = 0;

	if ( !os::file_is_folder ( folder ) ) {

		why = stock::writer ( ).add ( "there is no folder " ).add ( folder ).take ( );

		return false;

	}

	if ( about.title.size ( ) + about.author.size ( ) + about.version.size ( ) + about.about.size ( ) > MODS_WORDS_MOST ) {

		why = stock::text ( "the words about the mod are too long" );

		return false;

	}

	os::folder_walk ( folder, found );

	for ( const os::folder_entry& one : found ) {

		content::link_role role = content::links_role ( one.name );
		bool settings = content::sidecars_is ( one.name );
		content::billet_source source;
		content::sidecar side;

		if ( one.folder || one.name.starts ( "." ) || one.name.find ( "/." ) >= 0 || one.name == MODS_ABOUT || role == content::link_role::CODE || ( role == content::link_role::NONE && !settings ) )
			continue;

		source.path = stock::path_normalize ( one.name );
		source.file = stock::path_join ( folder, one.name );

		if ( stock::path_normalize ( source.file ) == stock::path_normalize ( to ) )
			continue;

		if ( !settings && content::sidecars_load ( source.file, side, spare ) )
			source.id = side.id;

		sources.push ( stock::move ( source ) );
		files++;

	}

	if ( files == 0 ) {

		why = stock::writer ( ).add ( "there is nothing for a mod in " ).add ( folder ).take ( );

		return false;

	}

	content::billet_source said;

	mods_about_write ( about, lines );
	said.path = stock::text ( MODS_ABOUT );
	said.file = about.title.empty ( ) && os::file_exists ( given ) ? given : words;

	if ( !os::folder_ready ( stock::path_parent ( to ) ) || ( said.file == words && os::file_save ( words, lines.get ( ), lines.size ( ) ) != os::file_error::NONE ) ) {

		why = stock::writer ( ).add ( "cannot write " ).add ( to ).take ( );

		return false;

	}

	sources.push ( stock::move ( said ) );

	bool fine = content::billet_write ( to, sources, nullptr, report, why );

	os::file_remove ( words );

	return fine;

}