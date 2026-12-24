#include "code/compile/front/imports/imports.h"
#include "code/compile/front/pragmas/pragmas.h"
#include "code/reflect/gather/gather.h"
#include "stock/strings/paths/paths.h"

void code::imports_exchange ( expander& into, imports_state& other ) {

	stock::swap ( into.macros, other.macros );
	stock::swap ( into.macro_of, other.macro_of );
	stock::swap ( into.levels, other.levels );
	stock::swap ( into.branches, other.branches );
	stock::swap ( into.contexts, other.contexts );
	stock::swap ( into.pool, other.pool );
	stock::swap ( into.held, other.held );
	stock::swap ( into.packing.pushed, other.packing );
	stock::swap ( into.hiding.pushed, other.hiding );

}

void code::imports_enter ( expander& into, int32_t entered ) {

	into.reading = entered;
	into.segments.push ( { into.out.count ( ), entered } );

}

void code::imports_layer ( expand_layers& layers, int32_t token, int32_t value ) {

	if ( layers.changes.empty ( ) || layers.changes.back ( ).value == value )
		return;

	expand_pack& made = layers.changes.emplace ( );

	made.at = token;
	made.value = value;

}

bool code::imports_take ( expander& into, const piece& word ) {

	bool exports = piece_is ( word, "export" );

	if ( !into.settings->follows || ( !exports && !piece_is ( word, "module" ) && !piece_is ( word, "import" ) ) )
		return false;

	stock::list < piece > line;
	int32_t first = exports ? 1 : 0;

	expand_read_line ( into, line );

	const piece* verb = !exports ? &word : line.empty ( ) ? nullptr : &line [ 0 ];
	bool imports = verb && piece_is ( *verb, "import" );
	bool declares = verb && piece_is ( *verb, "module" );
	bool marks = line.count ( ) > first && line.back ( ).kind == token_kind::MARK && piece_mark ( line.back ( ), ";" );
	stock::writer name;
	bool part = false;

	if ( declares && marks && !exports && line.count ( ) == 1 )
		return true;

	if ( declares && marks && line.count ( ) == first + 3 && piece_mark ( line [ first ], ":" ) && piece_is ( line [ first + 1 ], "private" ) ) {

		if ( into.reading > 0 )
			into.levels.pop ( );

		return true;

	}

	if ( imports && marks && ( line [ first ].kind == token_kind::STRING || piece_mark ( line [ first ], "<" ) ) ) {

		stock::list < piece > path;

		path.push ( *verb );
		path.add ( line.data ( ) + first, line.count ( ) - first - 1 );
		expand_include ( into, word, path, false );

		return true;

	}

	if ( ( imports || declares ) && marks && imports_words ( line, first, name, part ) ) {

		stock::text called ( name.get ( ), name.size ( ) );

		if ( imports && part )
			called = stock::text ( stock::writer ( ).add ( imports_primary ( into.modules [ into.reading ].name ) ).add ( called ).get ( ) );

		if ( imports )
			imports_import ( into, *verb, called, exports );
		else
			imports_declare ( into, *verb, called, exports );

		return true;

	}

	for ( int32_t i = line.count ( ) - 1; i >= 0; i-- )
		into.held.push ( line [ i ] );

	return false;

}

bool code::imports_words ( const stock::list < piece >& line, int32_t first, stock::writer& name, bool& part ) {

	int32_t at = first;
	bool parted = false;

	part = piece_mark ( line [ at ], ":" );

	for ( ;; ) {

		if ( at < line.count ( ) && !parted && piece_mark ( line [ at ], ":" ) ) {

			parted = true;
			name.letter ( ':' );
			at++;

		}

		if ( at >= line.count ( ) || line [ at ].kind != token_kind::NAME )
			return false;

		name.add ( line [ at ].letters, line [ at ].size );
		at++;

		if ( at < line.count ( ) && piece_mark ( line [ at ], "." ) ) {

			name.letter ( '.' );
			at++;

			continue;

		}

		if ( at < line.count ( ) && !parted && piece_mark ( line [ at ], ":" ) )
			continue;

		return at < line.count ( ) && ( piece_mark ( line [ at ], ";" ) || piece_mark ( line [ at ], "[" ) );

	}

}

stock::text code::imports_primary ( const stock::text& name ) {

	int32_t colon = name.find ( ":" );

	return colon < 0 ? name : stock::text ( name.get ( ), colon );

}

void code::imports_declare ( expander& into, const piece& at, const stock::text& name, bool interface ) {

	if ( into.levels.count ( ) != 1 )
		return expand_problem ( into, at, "a module is declared in the source file itself, not in a file it includes" );

	if ( into.modules [ into.reading ].purview >= 0 )
		return expand_problem ( into, at, "this file declares its module twice" );

	into.modules [ into.reading ].name = name;
	into.modules [ into.reading ].interface = interface;

	if ( !interface && name.find ( ":" ) < 0 )
		imports_import ( into, at, name, false );

	into.modules [ into.reading ].purview = into.out.count ( );

}

void code::imports_import ( expander& into, const piece& at, const stock::text& name, bool passed ) {

	int32_t asking = into.reading;
	int32_t found = -1;

	for ( int32_t i = 1; i < into.modules.count ( ) && found < 0; i++ )
		if ( into.modules [ i ].wanted == name )
			found = i;

	if ( found >= 0 && into.modules [ found ].open )
		return expand_problem ( into, at, stock::writer ( ).add ( "module " ).add ( name ).add ( " imports itself" ) );

	if ( found < 0 )
		found = imports_read ( into, at, name );

	if ( found < 0 )
		return;

	into.modules [ asking ].given.push ( found );

	if ( passed )
		into.modules [ asking ].passed.push ( found );

}

bool code::imports_find ( expander& into, const stock::text& name, stock::text& found ) {

	for ( const stock::text& one : into.settings->modules ) {

		int32_t equals = one.find ( "=" );

		if ( equals == name.size ( ) && one.starts ( name.get ( ) ) ) {

			found = gather_forward_slashes ( stock::path_normalize ( stock::text ( one.get ( ) + equals + 1, one.size ( ) - equals - 1 ) ) );

			return true;

		}

	}

	stock::writer plain;

	for ( int32_t i = 0; i < name.size ( ); i++ )
		plain.letter ( name [ i ] == ':' ? '-' : name [ i ] );

	const char* endings [ 2 ] = { ".ixx", ".cppm" };

	for ( int32_t i = -1; i < into.folders.count ( ); i++ ) {

		const stock::text& folder = i < 0 ? into.files [ into.levels.back ( ).file ].folder : into.folders [ i ];

		for ( int32_t k = 0; k < 4; k++ ) {

			stock::text file ( stock::writer ( ).add ( plain.get ( ) ).add ( endings [ k % 2 ] ).get ( ) );
			stock::text inside = k < 2 ? file : stock::path_join ( stock::text ( "../modules" ), file );
			stock::text candidate = gather_forward_slashes ( stock::path_normalize ( folder.empty ( ) ? inside : stock::path_join ( folder, inside ) ) );

			if ( os::file_exists ( candidate ) && !os::file_is_folder ( candidate ) ) {

				found = candidate;

				return true;

			}

		}

	}

	return false;

}

int32_t code::imports_read ( expander& into, const piece& at, const stock::text& name ) {

	stock::text path;
	stock::list < uint8_t > bytes;

	if ( into.modules.count ( ) >= EXPAND_MOST_MODULES || !imports_find ( into, name, path ) ) {

		expand_problem ( into, at, stock::writer ( ).add ( "cannot find the interface of module " ).add ( name ).add ( ", a file with its name and .ixx or .cppm" ) );

		return -1;

	}

	if ( expand_read ( path, FILES_LOAD_MOST, EXPAND_MOST_FILE_BYTES, bytes ) != os::file_error::NONE ) {

		expand_problem ( into, at, stock::writer ( ).add ( "cannot read the module interface \"" ).add ( path ).letter ( '"' ) );

		return -1;

	}

	imports_state outside;
	int32_t asking = into.reading;
	int32_t packed = into.packing.changes.empty ( ) ? 0 : into.packing.changes.back ( ).value;
	int32_t hidden = into.hiding.changes.empty ( ) ? 0 : into.hiding.changes.back ( ).value;
	int32_t made = into.modules.count ( );

	into.modules.emplace ( );
	into.modules [ made ].wanted = name;
	into.modules [ made ].open = true;
	into.included.push ( path );
	imports_exchange ( into, outside );
	imports_layer ( into.packing, into.out.count ( ), 0 );
	imports_layer ( into.hiding, into.out.count ( ), PRAGMAS_HIDE_OVERRIDDEN );
	imports_enter ( into, made );
	expand_fresh ( into );
	expand_given ( into );
	expand_push_file ( into, expand_add_file ( into, path, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ), nullptr );
	expand_run ( into, true );
	into.out.pop ( );
	imports_exchange ( into, outside );
	imports_layer ( into.packing, into.out.count ( ), packed );
	imports_layer ( into.hiding, into.out.count ( ), hidden );
	imports_enter ( into, asking );
	into.modules [ made ].open = false;

	if ( into.modules [ made ].purview < 0 || into.modules [ made ].name != name )
		expand_problem ( into, at, stock::writer ( ).letter ( '"' ).add ( path ).add ( "\" does not declare module " ).add ( name ) );

	return made;

}

void code::imports_seen ( expander& into, int32_t file ) {

	if ( !into.files [ file ].seen.has ( into.reading ) )
		into.files [ file ].seen.push ( into.reading );

}

bool code::imports_guarded ( expander& into, int32_t file ) {

	expand_file& one = into.files [ file ];

	if ( one.once || one.guard >= 0 )
		return one.once || one.guard > 0;

	lexer state;
	token words [ 6 ];
	bool whole = true;

	lex_start ( state, one.source.text ( ), one.source.size ( ), one.path.get ( ), into.report );
	state.loose = true;
	state.quiet = true;

	for ( int32_t i = 0; i < 6 && whole; i++ )
		whole = lex ( state, words [ i ] );

	const char* text = one.source.text ( );
	bool tests = whole && token_mark ( words [ 0 ], "#" ) && token_is ( text, words [ 1 ], "ifndef" ) && token_mark ( words [ 3 ], "#" ) && token_is ( text, words [ 4 ], "define" );

	one.guard = tests && stock::text ( text + words [ 2 ].at, words [ 2 ].size ) == stock::text ( text + words [ 5 ].at, words [ 5 ].size ) ? 1 : 0;

	return one.guard > 0;

}

bool code::imports_drops ( expander& into, const piece& one ) {

	const stock::list < int32_t >& seen = into.files [ one.file ].seen;

	return !seen.empty ( ) && seen [ 0 ] != into.reading && imports_guarded ( into, one.file );

}

int32_t code::imports_module_of ( const expander& from, int32_t token ) {

	int32_t low = 0;
	int32_t high = from.segments.count ( ) - 1;

	while ( low < high ) {

		int32_t middle = ( low + high + 1 ) / 2;

		if ( from.segments [ middle ].first <= token )
			low = middle;
		else
			high = middle - 1;

	}

	return from.segments [ low ].module;

}

int32_t code::imports_attached ( const expander& from, int32_t token ) {

	int32_t home = imports_module_of ( from, token );

	return from.modules [ home ].purview >= 0 && token >= from.modules [ home ].purview ? home : -1;

}

bool code::imports_passes ( const expander& from, int32_t giving, int32_t wanted ) {

	for ( int32_t passed : from.modules [ giving ].passed )
		if ( passed == wanted || imports_passes ( from, passed, wanted ) )
			return true;

	return false;

}

bool code::imports_reaches ( const expander& from, int32_t asking, int32_t wanted ) {

	const expand_module& one = from.modules [ asking ];

	for ( int32_t given : one.given ) {

		bool same = !one.name.empty ( ) && imports_primary ( one.name ) == imports_primary ( from.modules [ given ].name );

		if ( given == wanted || imports_passes ( from, given, wanted ) || ( same && imports_reaches ( from, given, wanted ) ) )
			return true;

	}

	return false;

}

bool code::imports_sees ( const expander& from, int32_t asking, int32_t token, bool exported ) {

	int32_t home = imports_module_of ( from, token );

	if ( home == asking || token < from.opened || from.files [ from.out [ token ].file ].seen.has ( asking ) )
		return true;

	const stock::text& name = from.modules [ home ].name;
	bool same = !name.empty ( ) && imports_primary ( name ) == imports_primary ( from.modules [ asking ].name );

	return ( same || exported ) && imports_reaches ( from, asking, home );

}