#include "workshop/suggesting/suggesting.h"
#include "workshop/coloring/coloring.h"
#include "workshop/listing/listing.h"
#include "code/build/outside/outside.h"
#include "code/reflect/source/source.h"
#include "code/reflect/declarations/declarations.h"
#include "os/files/files/files.h"
#include "stock/strings/writer/writer.h"
#include "stock/strings/paths/paths.h"
#include "stock/math/scalar/scalar.h"

void workshop::suggesting_build ( suggestion_index& into, const stock::text& header, const stock::text& module ) {

	stock::list < stock::text > folders;
	int32_t files = 0;

	into = suggestion_index ( );
	into.header = header;
	into.module = module;
	coloring_names_platform ( into.names );
	suggesting_switches ( into );
	suggesting_keywords ( into );

	if ( !header.empty ( ) )
		folders.push ( stock::path_parent ( header ) );

	if ( !module.empty ( ) )
		folders.push ( module );

	for ( int32_t at = 0; at < folders.count ( ) && files < SUGGESTING_FILES_MOST; at++ ) {

		stock::list < listing_entry > entries;
		stock::text why;

		if ( !listing_read ( folders [ at ], entries, why ) )
			continue;

		for ( const listing_entry& one : entries ) {

			if ( one.kind == listing_kind::FOLDER ) {

				folders.push ( one.path );

				continue;

			}

			if ( one.kind == listing_kind::CODE && ( one.path.ends ( ".h" ) || one.path.ends ( ".cpp" ) ) && files < SUGGESTING_FILES_MOST ) {

				suggesting_file ( into, one.path );
				files++;

			}

		}

	}

}

void workshop::suggesting_switches ( suggestion_index& into ) {

	code::build_request asked;
	code::problems said;

	asked.outside = stock::path_join ( into.module, stock::text ( OUTSIDE_FILE ) );

	if ( into.module.empty ( ) || !os::file_exists ( asked.outside ) )
		return;

	code::outside_apply ( asked, said );
	into.switches = stock::move ( asked.defines );

	for ( const code::source_define& one : into.switches )
		coloring_name ( into.names, one.name, COLORING_NAME_MACRO );

}

void workshop::suggesting_keywords ( suggestion_index& into ) {

	const char* keywords [ ] = { "auto", "bool", "break", "case", "char", "class", "const", "constexpr", "continue", "default", "delete", "do", "double", "else", "enum", "false", "float", "for", "if", "inline", "int", "int8_t", "int16_t", "int32_t", "int64_t", "namespace", "new", "nullptr", "operator", "private", "public", "return", "sizeof", "static_cast", "struct", "switch", "template", "this", "true", "typename", "uint8_t", "uint16_t", "uint32_t", "uint64_t", "union", "unsigned", "using", "void", "while" };

	for ( const char* word : keywords )
		suggesting_add ( into, stock::text ( word ), stock::text ( "keyword" ), stock::text ( ), suggestion_kind::KEYWORD );

}

void workshop::suggesting_file ( suggestion_index& into, const stock::text& path ) {

	stock::list < uint8_t > bytes;
	code::source_file file;
	code::declared_unit unit;
	code::problems report;

	if ( os::file_load ( path, bytes ) != os::file_error::NONE )
		return;

	stock::list < stock::text > lines;

	coloring_split ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), lines );
	coloring_scan ( lines, into.names );

	stock::list < code::known_macro > known;
	code::source_options options;

	code::source_known ( &into.switches, known, options );

	if ( !code::source_read ( path.get ( ), reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), file, report, &options ) )
		return;

	unit.every_function = true;
	code::declare_read ( file, unit, report );

	for ( const code::declaration& one : unit.declarations ) {

		if ( one.name.empty ( ) )
			continue;

		stock::text space = one.space;
		int32_t last = space.find_last ( ':' );
		int32_t from = 0;

		for ( int32_t at = 0; at <= one.space.size ( ); at++ ) {

			if ( at < one.space.size ( ) && one.space [ at ] != ':' )
				continue;

			if ( at > from )
				coloring_name ( into.names, one.space.part ( from, at - from ), COLORING_NAME_SPACE );

			from = at + 1;

		}

		if ( last >= 0 )
			space = space.part ( last + 1, space.size ( ) - last - 1 );

		if ( one.kind == code::declared_kind::STRUCT || one.kind == code::declared_kind::ENUM ) {

			suggesting_add ( into, one.name, stock::text ( one.kind == code::declared_kind::STRUCT ? "struct" : "enum" ), space, suggestion_kind::TYPE );
			coloring_name ( into.names, one.name, one.kind == code::declared_kind::STRUCT ? COLORING_NAME_TYPE : COLORING_NAME_ENUM );

			if ( into.types.find ( one.name ) < 0 )
				into.types.push ( one.name );

		}

		if ( one.kind == code::declared_kind::STRUCT ) {

			for ( const code::declared_member& member : one.members ) {

				suggesting_add ( into, member.name, suggesting_type_name ( unit, member.type ), one.name, suggestion_kind::FIELD );
				coloring_name ( into.names, member.name, COLORING_NAME_FIELD );

			}

		} else if ( one.kind == code::declared_kind::ENUM ) {

			for ( const code::declared_value& value : one.values ) {

				suggesting_add ( into, value.name, stock::writer ( ).add ( "= " ).number ( value.value ).take ( ), one.name, suggestion_kind::VALUE );
				suggesting_add ( into, value.name, stock::writer ( ).add ( one.name ).add ( " = " ).number ( value.value ).take ( ), space, suggestion_kind::VALUE );
				coloring_name ( into.names, value.name, COLORING_NAME_VALUE );

			}

		} else {

			coloring_name ( into.names, one.name, COLORING_NAME_FUNCTION );

			stock::writer detail;

			stock::text returns = suggesting_type_name ( unit, one.returns );

			detail.add ( returns.empty ( ) ? "void" : returns.get ( ) ).letter ( ' ' ).add ( one.name ).add ( " ( " );

			for ( int32_t i = 0; i < one.parameters.count ( ); i++ )
				detail.add ( i > 0 ? ", " : "" ).add ( suggesting_type_name ( unit, one.parameters [ i ].type ) ).letter ( ' ' ).add ( one.parameters [ i ].name );

			detail.add ( one.parameters.empty ( ) ? ")" : " )" );
			suggesting_add ( into, one.name, stock::text ( detail.get ( ), detail.size ( ) ), space, suggestion_kind::FUNCTION );

		}

	}

}

stock::text workshop::suggesting_type_name ( const code::declared_unit& unit, int32_t index ) {

	return index >= 0 && index < unit.types.count ( ) ? unit.types [ index ].name : stock::text ( );

}

void workshop::suggesting_add ( suggestion_index& into, const stock::text& name, const stock::text& detail, const stock::text& owner, suggestion_kind kind ) {

	for ( const suggestion& one : into.items )
		if ( one.name == name && one.owner == owner && one.kind == kind )
			return;

	suggestion made;

	made.name = name;
	made.detail = detail;
	made.owner = owner;
	made.kind = kind;
	into.items.push ( stock::move ( made ) );

}

bool workshop::suggesting_context ( const text_document& doc, suggestion_ask& out ) {

	out = suggestion_ask ( );

	text_spot caret = writing_clamp ( doc, doc.caret );
	const stock::text& line = doc.lines [ caret.line ];
	int32_t start = caret.column;

	while ( start > 0 && writing_word_letter ( line [ start - 1 ] ) )
		start--;

	out.prefix = line.part ( start, caret.column - start );
	out.from = text_spot { caret.line, start };

	int32_t before = start;
	int32_t word_end = -1;

	if ( before >= 1 && line [ before - 1 ] == '.' ) {

		out.members = true;
		word_end = before - 1;

	} else if ( before >= 2 && line [ before - 2 ] == '-' && line [ before - 1 ] == '>' ) {

		out.members = true;
		word_end = before - 2;

	} else if ( before >= 2 && line [ before - 2 ] == ':' && line [ before - 1 ] == ':' ) {

		word_end = before - 2;

	}

	if ( word_end >= 0 ) {

		int32_t word_start = word_end;

		while ( word_start > 0 && writing_word_letter ( line [ word_start - 1 ] ) )
			word_start--;

		out.owner = line.part ( word_start, word_end - word_start );

	}

	return !out.prefix.empty ( ) || !out.owner.empty ( );

}

stock::text workshop::suggesting_type_of ( const text_document& doc, const suggestion_index& index, const stock::text& variable, int32_t before ) {

	if ( variable.empty ( ) )
		return stock::text ( );

	for ( int32_t line = stock::min ( before, doc.lines.count ( ) - 1 ); line >= 0 && line > before - SUGGESTING_BACK_LINES; line-- ) {

		const stock::text& here = doc.lines [ line ];

		for ( int32_t at = here.find ( variable.get ( ) ); at >= 0; at = here.find ( variable.get ( ), at + 1 ) ) {

			bool whole = ( at == 0 || !writing_word_letter ( here [ at - 1 ] ) ) && ( at + variable.size ( ) >= here.size ( ) || !writing_word_letter ( here [ at + variable.size ( ) ] ) );

			if ( !whole )
				continue;

			int32_t back = at - 1;

			while ( back >= 0 && ( here [ back ] == ' ' || here [ back ] == '\t' || here [ back ] == '&' || here [ back ] == '*' ) )
				back--;

			int32_t end = back + 1;

			while ( back >= 0 && writing_word_letter ( here [ back ] ) )
				back--;

			stock::text type = here.part ( back + 1, end - back - 1 );

			if ( !type.empty ( ) && index.types.find ( type ) >= 0 )
				return type;

		}

	}

	return stock::text ( );

}

void workshop::suggesting_find ( const suggestion_index& index, const text_document& doc, const suggestion_ask& ask, stock::list < suggestion >& out ) {

	stock::list < suggestion > found;
	stock::list < int32_t > scores;
	stock::text owner = ask.members ? suggesting_type_of ( doc, index, ask.owner, doc.caret.line ) : ask.owner;

	out.clear ( );

	for ( const suggestion& one : index.items ) {

		if ( ask.members && !( owner.empty ( ) ? one.kind == suggestion_kind::FIELD : one.owner == owner ) )
			continue;

		if ( !ask.members && !ask.owner.empty ( ) && !( one.owner == ask.owner ) )
			continue;

		if ( !ask.members && ask.owner.empty ( ) && ( one.kind == suggestion_kind::FIELD || ( one.kind == suggestion_kind::VALUE && !one.detail.starts ( "=" ) ) ) && ask.prefix.size ( ) < 2 )
			continue;

		int32_t score = suggesting_score ( one.name, ask.prefix );

		if ( score < 0 || suggesting_has ( found, one.name ) || one.name == ask.prefix )
			continue;

		found.push ( one );
		scores.push ( score );

	}

	if ( !ask.members && ( ask.owner.empty ( ) ? ask.prefix.size ( ) >= 1 : found.empty ( ) ) ) {

		int32_t words = 0;
		stock::text after = stock::writer ( ).add ( ask.owner ).add ( "::" ).take ( );

		for ( int32_t line = 0; line < doc.lines.count ( ) && words < SUGGESTING_WORDS_MOST; line++ ) {

			const stock::text& here = doc.lines [ line ];
			int32_t at = 0;

			while ( at < here.size ( ) ) {

				if ( !coloring_name_first ( here [ at ] ) ) {

					at++;

					continue;

				}

				int32_t start = at;

				while ( at < here.size ( ) && writing_word_letter ( here [ at ] ) )
					at++;

				words++;

				if ( at - start < SUGGESTING_WORD_LEAST || ( line == ask.from.line && start == ask.from.column ) )
					continue;

				if ( !ask.owner.empty ( ) && ( start < after.size ( ) || !( here.part ( start - after.size ( ), after.size ( ) ) == after ) ) )
					continue;

				stock::text word = here.part ( start, at - start );
				int32_t score = suggesting_score ( word, ask.prefix );

				if ( score < 0 || suggesting_has ( found, word ) || word == ask.prefix )
					continue;

				suggestion made;

				made.name = word;
				made.kind = suggestion_kind::WORD;
				found.push ( made );
				scores.push ( score );

			}

		}

	}

	for ( int32_t i = 1; i < found.count ( ); i++ ) {

		for ( int32_t j = i; j > 0; j-- ) {

			bool better = scores [ j ] > scores [ j - 1 ] || ( scores [ j ] == scores [ j - 1 ] && ( found [ j ].name.size ( ) < found [ j - 1 ].name.size ( ) || ( found [ j ].name.size ( ) == found [ j - 1 ].name.size ( ) && found [ j ].name < found [ j - 1 ].name ) ) );

			if ( !better )
				break;

			suggestion moved = stock::move ( found [ j ] );
			int32_t score = scores [ j ];

			found [ j ] = stock::move ( found [ j - 1 ] );
			scores [ j ] = scores [ j - 1 ];
			found [ j - 1 ] = stock::move ( moved );
			scores [ j - 1 ] = score;

		}

	}

	for ( int32_t i = 0; i < found.count ( ) && i < SUGGESTING_SHOWN; i++ )
		out.push ( found [ i ] );

}

int32_t workshop::suggesting_score ( const stock::text& name, const stock::text& prefix ) {

	if ( prefix.empty ( ) )
		return 100;

	if ( prefix.size ( ) > name.size ( ) )
		return -1;

	if ( name.starts ( prefix.get ( ) ) )
		return 400;

	bool folded = true;

	for ( int32_t i = 0; folded && i < prefix.size ( ); i++ )
		folded = stock::lower ( name [ i ] ) == stock::lower ( prefix [ i ] );

	if ( folded )
		return 300;

	int32_t at = 0;
	int32_t gaps = 0;

	for ( int32_t i = 0; i < name.size ( ) && at < prefix.size ( ); i++ ) {

		if ( stock::lower ( name [ i ] ) == stock::lower ( prefix [ at ] ) )
			at++;
		else if ( at > 0 )
			gaps++;

	}

	if ( at < prefix.size ( ) || stock::lower ( name [ 0 ] ) != stock::lower ( prefix [ 0 ] ) )
		return -1;

	return stock::max ( 1, 200 - gaps * 4 );

}

bool workshop::suggesting_has ( const stock::list < suggestion >& list, const stock::text& name ) {

	for ( const suggestion& one : list )
		if ( one.name == name )
			return true;

	return false;

}