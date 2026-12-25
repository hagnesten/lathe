#include "workshop/makers/makers.h"
#include "content/borrowing/borrowing.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/browsing/browsing.h"

constinit const workshop::maker_facts workshop::makers_facts [ MAKERS_KINDS ] = {
	{ content::asset_kind::MODEL, "models", "Edit models in", "The modeling program Edit opens a model with" },
	{ content::asset_kind::PICTURE, "pictures", "Edit pictures in", "The painting program Edit opens a picture with" },
	{ content::asset_kind::SOUND, "sounds", "Edit sounds in", "The sound editor Edit opens a sound with" }
};

void workshop::makers_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "content_edit",
			.title = "Edit in its program",
			.description = "Opens a model, picture or sound in the program picked for its kind in the settings, or in the one the system uses for it. What is saved there comes back into the scene by itself.",
			.menu = "Game/Code/Edit in its program",
			.keywords = "external tool model paint kiln blender open link",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = makers_edit,
			.arguments = { { .name = "file", .tip = "A model, picture or sound, named from the game's folder", .required = true } }
		},
		{
			.name = "program_set",
			.title = "Set editing program",
			.description = "Picks the program that content_edit opens models, pictures or sounds with. The editor keeps it for every project.",
			.menu = "Edit/Set editing program",
			.keywords = "external tool model paint kiln blender",
			.journaled = false,
			.run = makers_set,
			.arguments = {
				{ .name = "kind", .tip = "models, pictures or sounds", .required = true },
				{ .name = "path", .tip = "The program's file; the system's own choice when left out" }
			}
		}
	};

	actions_rows ( registry, rows );

}

int32_t workshop::makers_of ( content::asset_kind kind ) {

	for ( int32_t i = 0; i < MAKERS_KINDS; i++ )
		if ( makers_facts [ i ].kind == kind )
			return i;

	return -1;

}

int32_t workshop::makers_named ( const stock::text& name ) {

	for ( int32_t i = 0; i < MAKERS_KINDS; i++ )
		if ( name == makers_facts [ i ].name )
			return i;

	return -1;

}

stock::text workshop::makers_said ( const action_context& at, content::asset_kind kind ) {

	int32_t which = makers_of ( kind );

	if ( which < 0 || which >= at.makers.count ( ) || at.makers [ which ].empty ( ) )
		return stock::text ( "the system's program" );

	return stock::path_stem ( at.makers [ which ] );

}

bool workshop::makers_edit ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path = browsing_place ( *at.game, stock::text ( given.get ( "file" ) ) );
	content::asset_kind kind = content::kinds_of ( path );
	int32_t which = makers_of ( kind );

	if ( which < 0 ) {

		out.message = stock::writer ( ).add ( stock::path_name ( path ) ).add ( " is no model, picture or sound" ).take ( );

		return false;

	}

	if ( !stock::path_holds ( browsing_root ( *at.game ), path ) || !os::file_exists ( path ) || os::file_is_folder ( path ) ) {

		out.message = stock::writer ( ).add ( "there is no file " ).add ( given.get ( "file" ) ).add ( " in the game's folder" ).take ( );

		return false;

	}

	stock::text program = which < at.makers.count ( ) ? at.makers [ which ] : stock::text ( );
	stock::text arguments = program.empty ( ) ? stock::text ( ) : stock::writer ( ).letter ( '"' ).add ( path ).letter ( '"' ).take ( );

	if ( !program.empty ( ) && !os::file_exists ( program ) ) {

		out.message = stock::writer ( ).add ( program ).add ( " is not there; pick the program for " ).add ( makers_facts [ which ].name ).add ( " again in the settings" ).take ( );

		return false;

	}

	out.value = path;

	if ( at.launch && !at.launch ( program.empty ( ) ? path : program, arguments, out.message ) )
		return false;

	out.message = stock::writer ( ).add ( at.launch ? "opened " : "this would open " ).add ( stock::path_name ( path ) ).add ( " in " ).add ( makers_said ( at, kind ) ).take ( );

	return true;

}

bool workshop::makers_set ( action_context& at, const action_values& given, action_result& out ) {

	int32_t which = makers_named ( stock::text ( given.get ( "kind" ) ) );
	const char* typed = given.get ( "path" );
	stock::text path = typed && typed [ 0 ] ? stock::path_normalize ( stock::text ( typed ) ) : stock::text ( );

	if ( which < 0 ) {

		out.message = stock::text ( "kind is models, pictures or sounds" );

		return false;

	}

	if ( !path.empty ( ) && ( !os::file_exists ( path ) || os::file_is_folder ( path ) ) ) {

		out.message = stock::writer ( ).add ( "there is no program " ).add ( path ).take ( );

		return false;

	}

	while ( at.makers.count ( ) < MAKERS_KINDS )
		at.makers.push ( stock::text ( ) );

	at.makers [ which ] = path;

	if ( makers_facts [ which ].kind == content::asset_kind::MODEL )
		content::borrowing_pick ( path );

	if ( !at.makers_kept.empty ( ) && !makers_save ( at, out.message ) )
		return false;

	out.message = stock::writer ( ).add ( makers_facts [ which ].name ).add ( " open in " ).add ( makers_said ( at, makers_facts [ which ].kind ) ).take ( );

	return true;

}

bool workshop::makers_save ( const action_context& at, stock::text& why ) {

	stock::lines_writer out;
	stock::text folder = stock::path_parent ( at.makers_kept );

	stock::lines_word ( out, "lathe" );
	stock::lines_word ( out, "programs" );
	stock::lines_integer ( out, 1 );
	stock::lines_end ( out );

	for ( int32_t i = 0; i < at.makers.count ( ) && i < MAKERS_KINDS; i++ ) {

		if ( at.makers [ i ].empty ( ) )
			continue;

		stock::lines_word ( out, makers_facts [ i ].name );
		stock::lines_text ( out, at.makers [ i ].get ( ), at.makers [ i ].size ( ) );
		stock::lines_end ( out );

	}

	if ( os::folder_ready ( folder ) && os::file_replace ( at.makers_kept, out.out.get ( ), out.out.size ( ) ) == os::file_error::NONE )
		return true;

	why = stock::writer ( ).add ( "cannot write " ).add ( at.makers_kept ).take ( );

	return false;

}

int32_t workshop::makers_load ( action_context& at ) {

	stock::list < uint8_t > bytes;
	stock::lines_document document;
	int32_t applied = 0;

	at.makers.clear ( );

	while ( at.makers.count ( ) < MAKERS_KINDS )
		at.makers.push ( stock::text ( ) );

	if ( os::file_load ( at.makers_kept, bytes ) != os::file_error::NONE || !stock::lines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), document ) || !stock::lines_heads ( document, "programs" ) )
		return 0;

	for ( int32_t line = 1; line < stock::lines_count ( document ); line++ ) {

		const stock::lines_token* path = stock::lines_token_at ( document, line, 1 );

		for ( int32_t i = 0; path && path->kind == stock::lines_kind::TEXT && i < MAKERS_KINDS; i++ ) {

			if ( !stock::lines_word_is ( document, line, 0, makers_facts [ i ].name ) )
				continue;

			at.makers [ i ] = stock::text ( stock::lines_letters ( document, path ), path->text_size );
			applied++;

			if ( makers_facts [ i ].kind == content::asset_kind::MODEL )
				content::borrowing_pick ( at.makers [ i ] );

		}

	}

	return applied;

}

bool workshop::makers_file ( stock::text& out ) {

	stock::text settings;

	if ( os::folder_settings ( "Lathe", settings ) != os::file_error::NONE )
		return false;

	out = stock::path_join ( settings, MAKERS_FILE );

	return true;

}