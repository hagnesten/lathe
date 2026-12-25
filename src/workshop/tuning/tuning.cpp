#include "workshop/tuning/tuning.h"
#include "workshop/browsing/browsing.h"
#include "workshop/imports/imports.h"
#include "workshop/querying/querying.h"
#include "content/cooking/noting/noting.h"
#include "content/cooking/serving/serving.h"
#include "content/depot/courier/courier.h"
#include "content/depot/speaking/speaking.h"
#include "workshop/revising/revising.h"
#include "workshop/sheets/sheets.h"
#include "workshop/shelving/shelving.h"
#include "content/intake/intake.h"
#include "content/sidecars/sidecars.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::tuning_register ( action_registry& registry ) {

	const argument_row files = { .name = "files", .tip = "Files of one kind, or folders to set the defaults of, named from the game's folder and split by |", .required = true };
	const argument_row kind = { .name = "kind", .tip = "picture, sound, model or font; needed for a folder" };
	const argument_row preset = { .name = "name", .tip = "The preset's name: letters, digits, spaces, dashes and underscores", .required = true };

	const action_row rows [ ] = {

		{
			.name = "import_settings",
			.title = "Import settings",
			.description = "Lists the settings a picture, sound, model or font is made with, one per line as name, value and the file or folder that gives it; nothing gives a value Lathe starts with.",
			.keywords = "import settings asset picture sound model font size quality characters",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = tuning_list,
			.arguments = { files, kind }
		},

		{
			.name = "import_activity",
			.title = "Import activity",
			.description = "Lists what imports did since the project opened, one file per line with whether it was made, taken from the cache or failed, how long that took and its size before and after. The newest 1024 are kept.",
			.keywords = "import cache log time activity cook made slow asset",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = tuning_activity
		},
		{
			.name = "cache_status",
			.title = "Cache server status",
			.description = "Asks the cache server the project shares its imports through how many files it has, how large they are and how often they were used.",
			.keywords = "shared cache server team import status answer",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = tuning_cache
		},
		{
			.name = "cache_word",
			.title = "Set the cache server's word",
			.description = "Keeps the word the project's cache server asks for on this PC, in .lathe/cache-word, which stays out of version control.",
			.keywords = "shared cache server password word team",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = tuning_word,
			.arguments = {
				{ .name = "word", .tip = "The word the server was started with; left out, the kept one is forgotten" }
			}
		},

		{
			.name = "import_set",
			.title = "Set an import setting",
			.description = "Changes how pictures, sounds, models or fonts are made from their files, or the default for every one in a folder and the folders inside it. The source files stay as they are.",
			.keywords = "import setting largest size mono rate edges normal map green loop characters letters default folder",
			.needs = ACTION_NEEDS_PROJECT,
			.run = tuning_set,
			.arguments = {
				files,
				{ .name = "name", .tip = "The setting, as import_settings lists it", .required = true },
				{ .name = "value", .tip = "One of the setting's values; left out, the folder's default counts again" },
				kind
			}
		},

		{
			.name = "import_preset_save",
			.title = "Save import preset",
			.description = "Keeps a file's import settings, or a folder's defaults, as a named preset in the project's presets folder.",
			.keywords = "import preset save keep settings",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = tuning_preset_save,
			.arguments = { files, preset, kind }
		},

		{
			.name = "import_preset_apply",
			.title = "Apply import preset",
			.description = "Gives files, or folders as their defaults, the settings of a preset.",
			.keywords = "import preset apply use settings",
			.needs = ACTION_NEEDS_PROJECT,
			.run = tuning_preset_apply,
			.arguments = { files, preset, kind }
		},

		{
			.name = "import_preset_delete",
			.title = "Delete import preset",
			.description = "Deletes a preset. Files it was applied to keep their settings.",
			.keywords = "import preset delete remove",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = tuning_preset_delete,
			.arguments = { preset, { .name = "kind", .tip = "picture, sound, model or font", .required = true } }
		}

	};

	actions_rows ( registry, rows );

}

bool workshop::tuning_whole ( const stock::text& path ) {

	const char* layered [ ] = { ".ase", ".aseprite", ".gif", ".psd", ".psb" };

	for ( const char* ending : layered )
		if ( path.ends ( ending ) )
			return false;

	return content::known_has ( content::kinds_of ( path ) );

}

content::asset_kind workshop::tuning_kind ( const stock::text& path, const char* given ) {

	stock::text named ( given );

	return os::file_is_folder ( path ) ? content::kinds_named ( named.get ( ), named.size ( ) ) : content::kinds_of ( path );

}

bool workshop::tuning_places ( const action_context& at, const action_values& given, stock::list < stock::text >& out, stock::text& why ) {

	stock::text root = browsing_root ( *at.game );
	stock::list < stock::text > named;

	imports_split ( given.get ( "files" ), named );
	out.clear ( );

	for ( const stock::text& one : named ) {

		stock::text place = stock::path_normalize ( stock::path_is_absolute ( one ) ? one : stock::path_join ( root, one ) );
		content::asset_kind kind = tuning_kind ( place, given.get ( "kind" ) );

		if ( !stock::path_holds ( root, place ) || !os::file_exists ( place ) )
			why = stock::writer ( ).add ( "there is no " ).add ( one ).add ( " in the game's folder" ).take ( );
		else if ( os::file_is_folder ( place ) && !content::known_has ( kind ) )
			why = stock::text ( "name the kind of file the folder's defaults are for: kind=picture, kind=sound, kind=model or kind=font" );
		else if ( !os::file_is_folder ( place ) && ( !tuning_whole ( place ) || sheets_moves ( place ) ) )
			why = stock::writer ( ).add ( stock::path_name ( place ) ).add ( " has no import settings; plain pictures, sounds, models and fonts do" ).take ( );
		else if ( !out.empty ( ) && kind != tuning_kind ( out [ 0 ], given.get ( "kind" ) ) )
			why = stock::text ( "name files of one kind at a time" );
		else
			out.push ( place );

		if ( !why.empty ( ) )
			return false;

	}

	if ( out.empty ( ) )
		why = stock::text ( "no files were named" );

	return !out.empty ( );

}

bool workshop::tuning_write ( action_context& at, const stock::text& place, const stock::list < content::folder_default >& values, stock::text& why ) {

	content::sidecar side;
	stock::list < content::folder_default > defaults;

	if ( os::file_is_folder ( place ) ) {

		if ( !content::defaults_load ( place, defaults, why ) )
			return false;

		for ( const content::folder_default& one : values )
			content::defaults_set ( defaults, one.kind, one.name.get ( ), one.value.get ( ) );

		return revising_store ( at, stock::path_join ( place, DEFAULTS_FILE ), defaults.empty ( ) ? stock::text ( ) : content::defaults_text ( defaults ), "Change import defaults", why );

	}

	if ( !content::sidecars_load ( place, side, why ) )
		return false;

	for ( const content::folder_default& one : values )
		content::sidecars_set ( side, one.name.get ( ), one.value.get ( ) );

	return revising_store ( at, content::sidecars_path ( place ), content::sidecars_text ( side ), "Change import settings", why );

}

bool workshop::tuning_cache ( action_context& at, const action_values&, action_result& out ) {

	content::speaking_figures figures;
	stock::text place = project_cache ( *at.game );
	stock::writer said;

	if ( !content::speaking_is ( place ) ) {

		out.message = stock::text ( "the project uses no cache server; set cache to " SPEAKING_START " and the server's address" );

		return false;

	}

	if ( content::courier_figures ( place, browsing_root ( *at.game ), figures ) != content::courier_said::FINE ) {

		out.message = content::courier_words ( place );

		return false;

	}

	content::serving_share ( browsing_root ( *at.game ), place );
	said.add ( content::courier_words ( place ) ).add ( ": " ).number ( figures.files ).add ( figures.files == 1 ? " file, " : " files, " ).fixed ( static_cast < double > ( figures.bytes ) / 1.0e6, 1 ).add ( " of " ).fixed ( static_cast < double > ( figures.room ) / 1.0e6, 1 ).add ( " MB, given " ).number ( figures.given ).add ( " times, taken in " ).number ( figures.taken );
	out.message = said.take ( );

	return true;

}

bool workshop::tuning_word ( action_context& at, const action_values& given, action_result& out ) {

	stock::text word ( given.get ( "word" ) );
	stock::text root = browsing_root ( *at.game );

	if ( !content::speaking_word_keep ( root, word, out.message ) )
		return false;

	content::courier_close ( );
	content::serving_share ( root, project_cache ( *at.game ) );
	out.message = stock::text ( word.empty ( ) ? "the cache server's word is forgotten" : "the cache server's word is kept on this PC" );

	return true;

}

bool workshop::tuning_list ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < stock::text > places;
	stock::text root = browsing_root ( *at.game );
	stock::writer lines;

	if ( !tuning_places ( at, given, places, out.message ) )
		return false;

	for ( const stock::text& place : places ) {

		stock::list < content::settled_setting > settled;
		stock::text asked = os::file_is_folder ( place ) ? stock::path_join ( place, DEFAULTS_FILE ) : place;

		content::defaults_settle ( root, asked, tuning_kind ( place, given.get ( "kind" ) ), settled );

		for ( const content::settled_setting& one : settled ) {

			stock::text from;

			if ( !one.from.empty ( ) )
				stock::path_relative_to ( one.from, root, from );

			lines.add ( one.rule->name ).letter ( '\t' ).add ( one.value ).letter ( '\t' ).add ( from ).letter ( '\n' );

		}

	}

	out.value = lines.take ( );
	out.message = stock::writer ( ).add ( "the settings of " ).number ( places.count ( ) ).add ( places.count ( ) == 1 ? " place" : " places" ).take ( );

	return true;

}

bool workshop::tuning_set ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < stock::text > places;
	stock::text value ( given.get ( "value" ) );

	if ( !tuning_places ( at, given, places, out.message ) )
		return false;

	content::asset_kind kind = tuning_kind ( places [ 0 ], given.get ( "kind" ) );
	const content::known_setting* rule = content::known_find ( kind, given.get ( "name" ) );
	stock::writer said;

	if ( !rule ) {

		said.add ( "a " ).add ( content::kinds_name ( kind ) ).add ( " has these settings:" );

		for ( const content::known_setting& one : content::known_settings )
			if ( one.kind == kind )
				said.letter ( ' ' ).add ( one.name );

		out.message = said.take ( );

		return false;

	}

	if ( !value.empty ( ) && !content::known_fits ( *rule, value.get ( ) ) ) {

		if ( content::known_typed ( *rule ) )
			said.add ( rule->name ).add ( " takes up to " ).number ( KNOWN_TYPED_MOST ).add ( " bytes of text on one line" );
		else
			said.add ( rule->name ).add ( " is one of:" );

		for ( int32_t i = 0; i < KNOWN_OPTIONS_MOST && rule->options [ i ]; i++ )
			said.letter ( ' ' ).add ( rule->options [ i ] );

		out.message = said.take ( );

		return false;

	}

	stock::list < content::folder_default > values;

	values.push ( content::folder_default { kind, stock::text ( rule->name ), value } );

	for ( const stock::text& place : places )
		if ( !tuning_write ( at, place, values, out.message ) )
			return false;

	said.add ( rule->name ).add ( value.empty ( ) ? " follows the folder again for " : " is " ).add ( value ).add ( value.empty ( ) ? "" : " for " );

	if ( places.count ( ) == 1 )
		said.add ( stock::path_name ( places [ 0 ] ) );
	else
		said.number ( places.count ( ) ).add ( " places" );

	out.message = said.take ( );

	return true;

}

bool workshop::tuning_preset_load ( const action_context& at, const action_values& given, content::asset_kind kind, preset_file& file, action_result& out ) {

	if ( !shelving_name_fine ( stock::text ( given.get ( "name" ) ), out.message ) )
		return false;

	presetting_load ( presetting_folder ( at ), stock::writer ( ).add ( TUNING_PRESETS ).add ( content::kinds_name ( kind ) ).take ( ), file );

	return true;

}

bool workshop::tuning_preset_save ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < stock::text > places;
	stock::list < content::settled_setting > settled;
	preset_file file;
	preset_record made;
	stock::writer lines;

	if ( !tuning_places ( at, given, places, out.message ) )
		return false;

	if ( places.count ( ) != 1 ) {

		out.message = stock::text ( "a preset is kept from one file or folder" );

		return false;

	}

	content::asset_kind kind = tuning_kind ( places [ 0 ], given.get ( "kind" ) );
	stock::text asked = os::file_is_folder ( places [ 0 ] ) ? stock::path_join ( places [ 0 ], DEFAULTS_FILE ) : places [ 0 ];

	if ( !tuning_preset_load ( at, given, kind, file, out ) )
		return false;

	content::defaults_settle ( browsing_root ( *at.game ), asked, kind, settled );

	for ( const content::settled_setting& one : settled )
		lines.add ( one.rule->name ).letter ( ' ' ).add ( one.value ).letter ( '\n' );

	made.name = stock::text ( given.get ( "name" ) );
	made.lines = lines.take ( );
	out.message = stock::writer ( ).add ( "kept the " ).add ( content::kinds_name ( kind ) ).add ( " settings as preset " ).add ( made.name ).take ( );

	int32_t found = presetting_find ( file, made.name );

	if ( found >= 0 )
		file.presets [ found ] = stock::move ( made );
	else
		file.presets.push ( stock::move ( made ) );

	return presetting_store ( presetting_folder ( at ), file, out.message );

}

bool workshop::tuning_preset_apply ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < stock::text > places;
	stock::list < content::folder_default > values;
	stock::text name ( given.get ( "name" ) );
	preset_file file;

	if ( !tuning_places ( at, given, places, out.message ) )
		return false;

	content::asset_kind kind = tuning_kind ( places [ 0 ], given.get ( "kind" ) );

	if ( !tuning_preset_load ( at, given, kind, file, out ) )
		return false;

	int32_t found = presetting_find ( file, name );

	if ( found < 0 ) {

		out.message = stock::writer ( ).add ( "there is no " ).add ( content::kinds_name ( kind ) ).add ( " preset named " ).add ( name ).take ( );

		return false;

	}

	stock::text lines = stock::writer ( ).letter ( '\n' ).add ( file.presets [ found ].lines ).letter ( '\n' ).take ( );

	for ( const content::known_setting& rule : content::known_settings ) {

		stock::text start = stock::writer ( ).letter ( '\n' ).add ( rule.name ).letter ( ' ' ).take ( );
		int32_t from = rule.kind == kind ? lines.find ( start.get ( ) ) : -1;

		if ( from < 0 )
			continue;

		from += start.size ( );

		stock::text value = lines.part ( from, lines.find ( "\n", from ) - from );

		if ( content::known_fits ( rule, value.get ( ) ) || ( content::known_typed ( rule ) && value.empty ( ) ) )
			values.push ( content::folder_default { kind, stock::text ( rule.name ), value } );

	}

	for ( const stock::text& place : places )
		if ( !tuning_write ( at, place, values, out.message ) )
			return false;

	out.message = stock::writer ( ).add ( "applied import preset " ).add ( name ).add ( " to " ).number ( places.count ( ) ).add ( places.count ( ) == 1 ? " place" : " places" ).take ( );

	return true;

}

bool workshop::tuning_preset_delete ( action_context& at, const action_values& given, action_result& out ) {

	stock::text name ( given.get ( "name" ) );
	stock::text kind ( given.get ( "kind" ) );
	preset_file file;

	if ( !tuning_preset_load ( at, given, content::kinds_named ( kind.get ( ), kind.size ( ) ), file, out ) )
		return false;

	int32_t found = presetting_find ( file, name );

	if ( found < 0 ) {

		out.message = stock::writer ( ).add ( "there is no " ).add ( kind ).add ( " preset named " ).add ( name ).take ( );

		return false;

	}

	file.presets.remove ( found );
	out.message = stock::writer ( ).add ( "deleted import preset " ).add ( name ).take ( );

	return presetting_store ( presetting_folder ( at ), file, out.message );

}

void workshop::tuning_read ( const action_context& at, tuning_state& state ) {

	content::asset_kind kind = content::kinds_of ( state.path );
	stock::text why;

	if ( !( state.read_for == state.path ) )
		state.moves = sheets_moves ( state.path );

	tuning_links ( at, state );
	tuning_notes ( state );
	state.rules_why = stock::text ( );
	content::ruling_load ( stock::path_parent ( state.path ), state.rules, state.rules_why );

	if ( !tuning_whole ( state.path ) )
		return;

	content::defaults_settle ( browsing_root ( *at.game ), state.folder ? stock::path_join ( stock::path_parent ( state.path ), DEFAULTS_FILE ) : state.path, kind, state.settled );
	presetting_load ( presetting_folder ( at ), stock::writer ( ).add ( TUNING_PRESETS ).add ( content::kinds_name ( kind ) ).take ( ), state.presets );

}

void workshop::tuning_links ( const action_context& at, tuning_state& state ) {

	if ( !( state.read_for == state.path ) ) {

		state.unused = false;
		state.users.clear ( );
		state.uses.clear ( );
		state.missing.clear ( );
		state.lost = stock::text ( );
		state.sought = stock::text ( );
		state.others.clear ( );

	}

	if ( !at.intake || at.intake->busy )
		return;

	const content::asset_links& links = at.intake->links;
	int32_t found = content::links_find ( links, state.path );

	state.unused = found >= 0 && content::links_unused ( links.files [ found ] );
	state.users.clear ( );
	state.uses.clear ( );
	state.missing.clear ( );

	if ( found < 0 )
		return;

	for ( int32_t other : links.files [ found ].users )
		state.users.push ( links.files [ other ].path );

	for ( int32_t other : links.files [ found ].uses )
		state.uses.push ( links.files [ other ].path );

	state.missing = links.files [ found ].missing;

}

void workshop::tuning_notes ( tuning_state& state ) {

	content::sidecar side;
	stock::text why;

	if ( !( state.read_for == state.path ) )
		state.noting = stock::text ( );

	content::sidecars_load ( state.path, side, why );
	state.notes = side.notes;

}

void workshop::tuning_seek ( const action_context& at, tuning_state& state ) {

	stock::text wanted = content::links_key ( state.sought );
	stock::text root = browsing_root ( *at.game );
	content::asset_kind kind = content::kinds_of ( state.lost.empty ( ) ? state.path : state.lost );
	content::link_role role = content::links_role ( state.lost.empty ( ) ? state.path : state.lost );

	state.others.clear ( );

	if ( wanted.empty ( ) || !at.intake || at.intake->busy )
		return;

	for ( const content::link_file& one : at.intake->links.files ) {

		if ( one.kind != kind || one.role != role || one.path == state.path )
			continue;

		stock::text relative = querying_relative ( root, one.path );

		if ( content::links_key ( relative ).find ( wanted.get ( ) ) >= 0 )
			state.others.push ( relative );

		if ( state.others.count ( ) == TUNING_OTHERS_MOST )
			return;

	}

}

bool workshop::tuning_activity ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < content::noted_file > all;
	stock::writer lines;
	stock::text root = browsing_root ( *at.game );
	int64_t took = 0;

	content::noting_since ( 0, all );

	for ( const content::noted_file& one : all ) {

		lines.add ( content::noting_line ( one, querying_relative ( root, one.path ) ) ).letter ( '\n' );
		took += one.took;

	}

	out.value = lines.take ( );
	out.message = stock::writer ( ).number ( all.count ( ) ).add ( all.count ( ) == 1 ? " import, " : " imports, " ).fixed ( static_cast < double > ( took ) / 1.0e6, 1 ).add ( " ms in all" ).take ( );

	return true;

}