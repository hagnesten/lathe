#include "workshop/remarks/remarks.h"
#include "workshop/browsing/browsing.h"
#include "workshop/imports/imports.h"
#include "workshop/querying/querying.h"
#include "workshop/revising/revising.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::remarks_register ( action_registry& registry ) {

	const argument_row files = { .name = "files", .tip = "Pictures, models, sounds, fonts or maps, named from the game's folder and split by |", .required = true };

	const action_row rows [ ] = {

		{
			.name = "content_note",
			.title = "Note about files",
			.description = "Keeps a note under a name with files of the game, such as author, source or license, to find them by with note: in the Content view's search. An empty value takes the note away. Notes are kept in each file's .asset file, so they move with it.",
			.keywords = "note metadata author license source comment key value asset",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = remarks_note,
			.arguments = {
				files,
				{ .name = "name", .tip = "The note's name, with no spaces and no =", .required = true },
				{ .name = "value", .tip = "What to keep, on one line; empty takes the note away", .fallback = "" }
			}
		},

		{
			.name = "content_notes",
			.title = "List notes",
			.description = "Lists the notes kept with files, one per line as file, name and value split by tabs.",
			.keywords = "note metadata author license list",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = remarks_list,
			.arguments = { files }
		}

	};

	actions_rows ( registry, rows );

}

bool workshop::remarks_places ( const action_context& at, const action_values& given, stock::list < stock::text >& out, stock::text& why ) {

	stock::text root = browsing_root ( *at.game );
	stock::list < stock::text > named;

	imports_split ( given.get ( "files" ), named );
	out.clear ( );

	for ( const stock::text& one : named ) {

		stock::text place = stock::path_normalize ( stock::path_is_absolute ( one ) ? one : stock::path_join ( root, one ) );

		if ( !stock::path_holds ( root, place ) || !os::file_exists ( place ) || os::file_is_folder ( place ) ) {

			why = stock::writer ( ).add ( "there is no file " ).add ( one ).add ( " in the game's folder" ).take ( );

			return false;

		}

		if ( content::kinds_of ( place ) == content::asset_kind::NONE ) {

			why = stock::writer ( ).add ( stock::path_name ( place ) ).add ( " keeps no notes; pictures, models, sounds, fonts and maps do" ).take ( );

			return false;

		}

		out.push ( place );

	}

	if ( out.empty ( ) )
		why = stock::text ( "no files were named" );

	return !out.empty ( );

}

bool workshop::remarks_split ( const stock::text& typed, content::asset_setting& out ) {

	int32_t equals = typed.find ( "=" );
	int32_t name_end = equals;
	int32_t value_start = equals + 1;

	if ( equals < 1 )
		return false;

	while ( name_end > 0 && typed [ name_end - 1 ] == ' ' )
		name_end--;

	while ( value_start < typed.size ( ) && typed [ value_start ] == ' ' )
		value_start++;

	out.name = typed.part ( 0, name_end );
	out.value = typed.part ( value_start, typed.size ( ) - value_start );

	return !out.value.empty ( ) && content::sidecars_note_fits ( out.name, out.value );

}

bool workshop::remarks_note ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < stock::text > places;
	stock::list < content::sidecar > sides;
	stock::text name ( given.get ( "name" ) );
	stock::text value ( given.get ( "value" ) );
	stock::writer said;

	if ( !remarks_places ( at, given, places, out.message ) )
		return false;

	if ( !content::sidecars_note_fits ( name, value ) ) {

		out.message = said.add ( "a note has a name of up to " ).number ( SIDECARS_NOTE_NAME_MOST ).add ( " bytes with no spaces and no =, and up to " ).number ( SIDECARS_NOTE_MOST ).add ( " bytes of text on one line" ).take ( );

		return false;

	}

	for ( const stock::text& place : places ) {

		content::sidecar side;

		if ( !content::sidecars_load ( place, side, out.message ) )
			return false;

		content::sidecars_put ( side.notes, name.get ( ), value.get ( ) );

		if ( side.notes.count ( ) > SIDECARS_NOTES_MOST ) {

			out.message = said.add ( stock::path_name ( place ) ).add ( " has " ).number ( SIDECARS_NOTES_MOST ).add ( " notes, the most a file keeps" ).take ( );

			return false;

		}

		sides.push ( stock::move ( side ) );

	}

	for ( int32_t i = 0; i < places.count ( ); i++ )
		if ( !revising_store ( at, content::sidecars_path ( places [ i ] ), content::sidecars_text ( sides [ i ] ), "Change a note", out.message ) )
			return false;

	if ( at.intake )
		content::intake_ask ( *at.intake, browsing_root ( *at.game ), stock::list < stock::text > ( ), stock::text ( ) );

	said.add ( value.empty ( ) ? "took away the note " : "noted " ).add ( name ).add ( value.empty ( ) ? " of " : " for " );

	if ( places.count ( ) == 1 )
		said.add ( stock::path_name ( places [ 0 ] ) );
	else
		said.number ( places.count ( ) ).add ( " files" );

	out.message = said.take ( );

	return true;

}

bool workshop::remarks_list ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < stock::text > places;
	stock::text root = browsing_root ( *at.game );
	stock::writer lines;
	int32_t count = 0;

	if ( !remarks_places ( at, given, places, out.message ) )
		return false;

	for ( const stock::text& place : places ) {

		content::sidecar side;

		if ( !content::sidecars_load ( place, side, out.message ) )
			return false;

		for ( const content::asset_setting& one : side.notes )
			lines.add ( querying_relative ( root, place ) ).letter ( '\t' ).add ( one.name ).letter ( '\t' ).add ( one.value ).letter ( '\n' );

		count += side.notes.count ( );

	}

	out.value = lines.take ( );
	out.message = stock::writer ( ).number ( count ).add ( count == 1 ? " note" : " notes" ).take ( );

	return true;

}