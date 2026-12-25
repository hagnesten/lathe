#include "workshop/harvesting/harvesting.h"
#include "code/reflect/tokens/tokens.h"
#include "content/grids/grids.h"
#include "os/files/folders/folders.h"
#include "play/enrolling/enrolling.h"
#include "sound/sources/captions/captions.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/browsing/browsing.h"
#include "workshop/journal/journal.h"
#include "workshop/project/project.h"
#include "workshop/querying/querying.h"
#include "workshop/revising/revising.h"
#include "world/store/store.h"

void workshop::harvesting_register ( action_registry& registry ) {

	const action_row rows [ ] = {

		{
			.name = "strings_gather",
			.title = "Gather texts",
			.description = "Finds every text the game names: in the say, plural and caption calls of its code, in its captions files, and in the fields marked lathe::translated of its saved scenes and data. The ones no language has are added to the project's own language, with words made from the key. Lists what was added, one per line: the key, then the file and line that names it.",
			.keywords = "language translation localization string text collect missing keys",
			.needs = ACTION_NEEDS_PROJECT,
			.run = harvesting_add
		},

		{
			.name = "strings_unused",
			.title = "Unused texts",
			.description = "Lists the texts of the string tables that no code, scene, captions file or data of the game names, one key per line. A key the game puts together while it runs is listed too.",
			.keywords = "language translation localization string text orphans clean",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = harvesting_unused
		}

	};

	actions_rows ( registry, rows );

}

void workshop::harvesting_note ( stock::list < gathered_text >& out, const stock::text& key, const stock::text& path, int32_t line ) {

	if ( key.empty ( ) )
		return;

	gathered_text& made = out.emplace ( );

	made.key = key;
	made.path = path;
	made.line = line;

}

void workshop::harvesting_code ( const stock::text& path, const stock::text& words, stock::list < gathered_text >& out ) {

	code::lexer state;
	code::token one;
	int32_t step = 0;
	bool captioned = false;

	code::lex_start ( state, words.get ( ), words.size ( ), path.get ( ), nullptr );
	state.quiet = true;

	while ( code::lex ( state, one ) ) {

		bool quoted = one.kind == code::token_kind::STRING;

		if ( quoted && ( step == 3 || step == 5 ) ) {

			stock::text key;

			if ( code::string_value ( words.get ( ) + one.at, one.size, key ) )
				harvesting_note ( out, key, path, one.line );

		}

		bool reached = code::token_mark ( one, "." ) || code::token_mark ( one, "->" );
		bool caption = one.kind == code::token_kind::NAME && code::token_is ( words.get ( ), one, "caption" );
		bool called = one.kind == code::token_kind::NAME && ( caption || code::token_is ( words.get ( ), one, "say" ) || code::token_is ( words.get ( ), one, "plural" ) );

		if ( reached ) {

			step = 1;

		} else if ( step == 1 && called ) {

			step = 2;
			captioned = caption;

		} else if ( step == 2 && code::token_mark ( one, "(" ) ) {

			step = 3;

		} else if ( step == 3 && quoted && captioned ) {

			step = 4;

		} else if ( step == 4 && code::token_mark ( one, "," ) ) {

			step = 5;

		} else {

			step = 0;

		}

	}

}

bool workshop::harvesting_marked ( const world::type_registry& types, const stock::text& named ) {

	int32_t dot = named.find ( "." );

	if ( dot <= 0 )
		return false;

	int32_t type = world::types_find ( types, named.part ( 0, dot ).get ( ) );

	if ( type == TYPES_NONE )
		return false;

	const world::field_record* field = world::types_field ( types.types [ type ], named.part ( dot + 1, named.size ( ) - dot - 1 ).get ( ) );

	return field && field->translated;

}

void workshop::harvesting_scene ( const world::type_registry& types, const stock::text& path, const stock::text& words, stock::list < gathered_text >& out ) {

	stock::lines_document document;

	if ( !stock::lines_read ( words.get ( ), words.size ( ), document ) )
		return;

	for ( int32_t i = 1; i < stock::lines_count ( document ); i++ ) {

		for ( int32_t k = 0; k + 1 < stock::lines_tokens ( document, i ); k++ ) {

			const stock::lines_token* name = stock::lines_token_at ( document, i, k );
			const stock::lines_token* value = stock::lines_token_at ( document, i, k + 1 );
			stock::text key;

			if ( name->kind != stock::lines_kind::WORD || value->kind != stock::lines_kind::TEXT )
				continue;

			if ( harvesting_marked ( types, stock::text ( stock::lines_letters ( document, name ) ) ) && stock::lines_words ( document, i, k + 1, key ) )
				harvesting_note ( out, key, path, document.lines [ i ].number );

		}

	}

}

void workshop::harvesting_captions ( const stock::text& path, const stock::text& words, stock::list < gathered_text >& out ) {

	stock::lines_document document;

	if ( !stock::lines_read ( words.get ( ), words.size ( ), document ) )
		return;

	for ( int32_t i = 1; i < stock::lines_count ( document ); i++ ) {

		for ( int32_t k = 0; k + 1 < stock::lines_tokens ( document, i ); k++ ) {

			stock::text key;

			if ( stock::lines_token_at ( document, i, k )->kind == stock::lines_kind::WORD && stock::lines_token_at ( document, i, k + 1 )->kind == stock::lines_kind::TEXT && stock::lines_words ( document, i, k + 1, key ) )
				harvesting_note ( out, key, path, document.lines [ i ].number );

		}

	}

}

void workshop::harvesting_rows ( const world::type_registry& types, const stock::text& root, stock::list < gathered_text >& out ) {

	for ( const world::type_record& record : types.types ) {

		bool marked = false;

		for ( const world::field_record& field : record.fields )
			marked = marked || field.translated;

		if ( !marked || record.role != world::type_role::ROW || record.roster.empty ( ) )
			continue;

		content::grid held;
		stock::list < play::enroll_note > notes;
		bool apart = play::enrolling_apart ( record );
		bool fine = apart ? play::enrolling_folder ( record, root, held, notes ) : play::enrolling_table ( record, root, held, notes );

		if ( !fine )
			continue;

		for ( const world::field_record& field : record.fields ) {

			int32_t column = field.translated ? content::grids_column ( held, field.name ) : -1;

			if ( column < 0 )
				continue;

			for ( const content::grid_row& row : held.rows ) {

				stock::text path = apart && !row.cells.empty ( ) ? play::enrolling_file ( record, row.cells [ 0 ].words ) : record.roster;

				if ( column < row.cells.count ( ) )
					harvesting_note ( out, row.cells [ column ].words, path, row.line );

			}

		}

	}

}

void workshop::harvesting_walk ( const world::type_registry& types, const stock::text& root, stock::list < gathered_text >& out ) {

	stock::list < os::folder_entry > files;

	os::folder_walk ( root, files );

	for ( const os::folder_entry& one : files ) {

		bool hidden = one.name.starts ( "." ) || one.name.find ( "/." ) >= 0 || one.name.find ( "\\." ) >= 0;
		bool code = one.name.ends ( ".cpp" ) || one.name.ends ( ".h" );
		bool scene = one.name.ends ( ".scene" ) || one.name.ends ( ".pattern" );
		bool captions = sound::captions_known ( one.name );
		stock::text words;
		stock::text whole = stock::path_join ( root, one.name );

		if ( one.folder || hidden || ( !code && !scene && !captions ) || !revising_load ( whole, words ) )
			continue;

		stock::text path = querying_relative ( root, whole );

		if ( code )
			harvesting_code ( path, words, out );
		else if ( captions )
			harvesting_captions ( path, words, out );
		else
			harvesting_scene ( types, path, words, out );

	}

	harvesting_rows ( types, root, out );

}

stock::text workshop::harvesting_words ( const stock::text& key ) {

	int32_t from = key.find_last ( '.' ) + 1;
	stock::text last = key.part ( from, key.size ( ) - from );
	stock::writer out;

	for ( int32_t i = 0; i < last.size ( ); i++ ) {

		char letter = last [ i ] == '_' || last [ i ] == '-' ? ' ' : last [ i ];

		out.letter ( i == 0 && letter >= 'a' && letter <= 'z' ? static_cast < char > ( letter - 32 ) : letter );

	}

	return out.take ( );

}

bool workshop::harvesting_open ( action_context& at, language_sheet& sheet, stock::list < gathered_text >& found, stock::text& why ) {

	if ( !translating_open ( at, sheet, why ) || !translating_fine ( sheet, why ) )
		return false;

	if ( !at.doc || !at.doc->in ) {

		why = stock::text ( "no scene is open, so the game's types are not known" );

		return false;

	}

	harvesting_walk ( at.doc->in->types, browsing_root ( *at.game ), found );

	return true;

}

bool workshop::harvesting_add ( action_context& at, const action_values&, action_result& out ) {

	language_sheet sheet;
	stock::list < gathered_text > found;
	stock::list < stock::text > added;
	stock::writer lines;
	stock::text words;
	int32_t wrong = 0;

	if ( !harvesting_open ( at, sheet, found, out.message ) )
		return false;

	int32_t place = translating_file ( sheet, at.game->language.get ( ) );

	if ( place < 0 ) {

		out.message = stock::writer ( ).add ( "the game has no string table for its own language, " ).add ( at.game->language ).take ( );

		return false;

	}

	const language_file& file = sheet.files [ place ];

	if ( !revising_load ( file.path, words ) ) {

		out.message = stock::writer ( ).add ( stock::path_name ( file.path ) ).add ( " cannot be read" ).take ( );

		return false;

	}

	for ( const gathered_text& one : found ) {

		stock::text why;

		if ( sheet.keys.find ( one.key ) >= 0 || added.find ( one.key ) >= 0 )
			continue;

		added.push ( one.key );

		bool fine = translating_key ( one.key, why );

		if ( fine ) {

			gui::language_string made;

			made.key = one.key;
			made.forms [ PLURALS_OTHER ] = harvesting_words ( one.key );
			words = translating_put ( words, one.key, translating_line ( made ) );

		}

		wrong += fine ? 0 : 1;
		lines.add ( one.key ).letter ( '\t' ).add ( one.path );

		if ( one.line > 0 )
			lines.letter ( ':' ).number ( one.line );

		lines.add ( fine ? "\n" : "\tnot added: a key is a word like menu.resume\n" );

	}

	int32_t count = added.count ( ) - wrong;

	if ( count > 0 && !revising_store ( at, file.path, words, "Gather texts", out.message ) )
		return false;

	stock::writer said;

	said.add ( count == 0 ? "no text is missing" : "added " );

	if ( count > 0 )
		said.number ( count ).add ( count == 1 ? " text to " : " texts to " ).add ( file.table.name );

	if ( wrong > 0 )
		said.add ( ", and " ).number ( wrong ).add ( wrong == 1 ? " name is not a key" : " names are not keys" );

	out.value = lines.take ( );
	out.message = said.take ( );

	return true;

}

bool workshop::harvesting_unused ( action_context& at, const action_values&, action_result& out ) {

	language_sheet sheet;
	stock::list < gathered_text > found;
	stock::writer lines;
	int32_t count = 0;

	if ( !harvesting_open ( at, sheet, found, out.message ) )
		return false;

	for ( const stock::text& key : sheet.keys ) {

		bool used = key.starts ( "controls." );

		for ( int32_t i = 0; i < found.count ( ) && !used; i++ )
			used = found [ i ].key == key;

		if ( used )
			continue;

		lines.add ( key ).letter ( '\n' );
		count++;

	}

	out.value = lines.take ( );
	out.message = count == 0 ? stock::text ( "every text is used" ) : stock::writer ( ).number ( count ).add ( count == 1 ? " text is not used" : " texts are not used" ).take ( );

	return true;

}