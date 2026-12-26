#include "code/compile/front/expand/expand.h"
#include "code/compile/front/imports/imports.h"
#include "code/compile/front/pragmas/pragmas.h"
#include "code/compile/front/own_headers/own_headers.h"
#include "code/compile/front/predefined/predefined.h"
#include "code/compile/front/supplied/supplied.h"
#include "code/reflect/gather/gather.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"

void code::expand_begin ( const expand_settings& settings, name_table& names, expander& into, problems& report ) {

	into.names = &names;
	into.settings = &settings;
	into.report = &report;
	into.made.tag = stock::memory_tag::CODE;
	into.digests = settings.digests;
	into.system = settings.system;
	into.processor = settings.processor;
	into.c_year = predefined_c_year ( settings.language );

	if ( names.entries.empty ( ) )
		names_start ( names, settings.system );

	for ( const stock::text& folder : settings.folders )
		into.folders.push ( gather_forward_slashes ( stock::path_normalize ( folder ) ) );

	into.modules.emplace ( );
	imports_enter ( into, 0 );
	expand_fresh ( into );

	for ( const char* opening : settings.openings ) {

		expand_run_text ( into, EXPAND_OPENING, opening, stock::length ( opening ), true );
		into.out.pop ( );

	}

	into.opened = into.out.count ( );
	expand_given ( into );

}

void code::expand_fresh ( expander& into ) {

	const expand_settings& settings = *into.settings;

	const char* builtin_names [ 7 ] = { "__FILE__", "__LINE__", "__COUNTER__", "__DATE__", "__TIME__", "_Pragma", "__pragma" };
	expand_builtin builtin_kinds [ 7 ] = { expand_builtin::FILE_NAME, expand_builtin::LINE, expand_builtin::COUNTER, expand_builtin::DATE, expand_builtin::TIME, expand_builtin::PRAGMA, expand_builtin::PRAGMA_WORDS };

	for ( int32_t i = 0; i < 7; i++ ) {

		int32_t made = expand_new_macro ( into, names_intern ( *into.names, builtin_names [ i ] ) );

		into.macros [ made ].builtin = builtin_kinds [ i ];
		into.macros [ made ].file = -1;

	}

	if ( settings.predefined ) {

		stock::writer text;

		predefined_write ( settings.language, settings.system, settings.processor, settings.hosted, settings.strict, text );
		expand_run_text ( into, EXPAND_BUILT_IN, text.get ( ), text.size ( ), false );

	}

}

void code::expand_given ( expander& into ) {

	const expand_settings& settings = *into.settings;
	stock::writer lines;

	for ( const stock::text& name : settings.undefines )
		lines.add ( "#undef " ).add ( name ).letter ( '\n' );

	for ( const stock::text& define : settings.defines ) {

		int32_t equals = define.find ( "=" );

		if ( equals < 0 )
			lines.add ( "#define " ).add ( define ).add ( " 1\n" );
		else
			lines.add ( "#define " ).add ( define.get ( ), equals ).letter ( ' ' ).add ( define.get ( ) + equals + 1, define.size ( ) - equals - 1 ).letter ( '\n' );

	}

	for ( const stock::text& path : settings.includes )
		lines.add ( "#include \"" ).add ( path ).add ( "\"\n" );

	if ( lines.size ( ) == 0 )
		return;

	expand_run_text ( into, EXPAND_COMMAND_LINE, lines.get ( ), lines.size ( ), true );
	into.out.pop ( );

}

bool code::expand_path ( const stock::text& path, const expand_settings& settings, name_table& names, expander& into, problems& report ) {

	int32_t errors = report.errors;
	stock::list < uint8_t > bytes;
	stock::text plain = gather_forward_slashes ( stock::path_normalize ( path ) );

	expand_begin ( settings, names, into, report );

	os::file_error bad = expand_read ( plain, FILES_LOAD_MOST, EXPAND_MOST_FILE_BYTES, bytes );

	if ( bad != os::file_error::NONE ) {

		report.add ( problem_level::ERROR, plain.get ( ), 0, 0, bad == os::file_error::TOO_LARGE ? "the source file is too large" : "cannot read the source file" );

		return false;

	}

	into.main_file = expand_add_file ( into, plain, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );
	expand_push_file ( into, into.main_file, nullptr );
	expand_run ( into, true );

	return report.errors == errors;

}

bool code::expand_text ( const char* name, const char* letters, int32_t size, const expand_settings& settings, name_table& names, expander& into, problems& report ) {

	int32_t errors = report.errors;

	expand_begin ( settings, names, into, report );
	into.main_file = expand_add_file ( into, stock::text ( name ), letters, size );
	expand_push_file ( into, into.main_file, nullptr );
	expand_run ( into, true );

	return report.errors == errors;

}

void code::expand_run_text ( expander& into, const char* name, const char* letters, int32_t size, bool keep ) {

	int32_t file = expand_add_file ( into, stock::text ( name ), letters, size );

	into.files [ file ].folder = stock::text ( );
	expand_push_file ( into, file, nullptr );
	expand_run ( into, keep );

}

int32_t code::expand_add_file ( expander& into, const stock::text& path, const char* letters, int32_t size ) {

	expand_file& made = into.files.emplace ( );

	made.path = path;
	made.folder = path.find_last ( '/' ) >= 0 ? stock::path_parent ( path ) : stock::text ( );
	made.source.name = path;
	source_splice ( letters, size > 0 ? size : 0, made.source );

	if ( into.digests )
		stock::sha256_of ( letters, size, made.digest );

	return into.files.count ( ) - 1;

}

bool code::expand_push_file ( expander& into, int32_t file, const piece* at ) {

	if ( into.levels.count ( ) >= EXPAND_MOST_INCLUDES ) {

		if ( at )
			expand_problem ( into, *at, "#include nests too deeply" );

		return false;

	}

	expand_level& level = into.levels.emplace ( );
	const expand_file& one = into.files [ file ];

	level.file = file;
	level.shown = file;
	level.branches = into.branches.count ( );
	lex_start ( level.state, one.source.text ( ), one.source.size ( ), one.path.get ( ), into.report );
	level.state.loose = true;
	level.state.splices = one.source.splices.data ( );
	level.state.splice_count = one.source.splices.count ( );
	imports_seen ( into, file );

	return true;

}

void code::expand_run ( expander& into, bool keep ) {

	int32_t depth = into.levels.count ( ) - 1;
	piece one;

	while ( into.levels.count ( ) > depth || !into.contexts.empty ( ) || !into.held.empty ( ) ) {

		if ( !expand_next ( into, one ) )
			break;

		if ( keep && one.kind == token_kind::OTHER )
			expand_problem ( into, one, stock::writer ( ).add ( "unexpected character 0x" ).hex ( static_cast < uint8_t > ( one.letters [ 0 ] ), 2 ) );
		else if ( keep && !imports_drops ( into, one ) )
			into.out.push ( one );

	}

	if ( !keep )
		return;

	piece ending;

	ending.file = into.last_file;
	ending.line = into.last_line;
	ending.column = 1;
	ending.kind = token_kind::END;
	into.out.push ( ending );

}

void code::expand_problem ( expander& into, const piece& at, const char* message ) {

	into.errors++;

	if ( into.errors > EXPAND_MOST_ERRORS )
		return;

	if ( into.errors == EXPAND_MOST_ERRORS ) {

		into.report->add ( problem_level::ERROR, expand_file_path ( into, at.file ), at.line, at.column, "too many problems; the rest are left out" );
		into.stopped = true;

		return;

	}

	into.report->add ( problem_level::ERROR, expand_file_path ( into, at.file ), at.line, at.column, message );

}

void code::expand_problem ( expander& into, const piece& at, const stock::writer& message ) {

	expand_problem ( into, at, stock::text ( message.get ( ), message.size ( ) ).get ( ) );

}

void code::expand_warning ( expander& into, const piece& at, const stock::writer& message ) {

	into.report->add ( problem_level::WARNING, expand_file_path ( into, at.file ), at.line, at.column, message );

}

code::piece code::expand_piece ( expander& into, const expand_level& level, const token& one ) {

	piece made;

	made.letters = into.files [ level.file ].source.text ( ) + one.at;
	made.size = one.size;
	made.file = level.shown;
	made.line = one.line;
	made.column = one.column;
	made.mark = one.mark;
	made.kind = one.kind;
	made.flags = one.flags;

	if ( one.kind == token_kind::NAME )
		made.name = names_intern ( *into.names, made.letters, made.size );

	return made;

}

bool code::expand_file_token ( expander& into, piece& out ) {

	for ( ;; ) {

		if ( into.stopped || into.levels.empty ( ) )
			return false;

		expand_level& level = into.levels.back ( );
		token one;

		level.state.quiet = expand_skipping ( into );

		if ( !lex ( level.state, one ) ) {

			into.last_file = level.shown;
			into.last_line = level.state.line;

			while ( into.branches.count ( ) > level.branches ) {

				const source_branch& open = into.branches.back ( );
				piece where;

				where.file = level.shown;
				where.line = open.line;
				where.column = open.column;
				expand_problem ( into, where, "#if is not closed by an #endif" );
				into.branches.pop ( );

			}

			into.levels.pop ( );

			continue;

		}

		if ( ( one.flags & TOKENS_LINE_START ) && token_mark ( one, "#" ) ) {

			piece hash = expand_piece ( into, level, one );
			stock::list < piece > line;

			expand_read_line ( into, line );
			expand_directive ( into, hash, line );

			continue;

		}

		if ( expand_skipping ( into ) )
			continue;

		out = expand_piece ( into, level, one );

		if ( ( one.flags & TOKENS_LINE_START ) && one.kind == token_kind::NAME && into.c_year == 0 && imports_take ( into, out ) )
			continue;

		return true;

	}

}

void code::expand_read_line ( expander& into, stock::list < piece >& line ) {

	for ( ;; ) {

		expand_level& level = into.levels.back ( );
		uint8_t flags = lex_space ( level.state );

		if ( level.state.at >= level.state.size || ( flags & TOKENS_LINE_START ) )
			break;

		token next;
		lex ( level.state, next );
		line.push ( expand_piece ( into, level, next ) );

	}

}

bool code::expand_skipping ( const expander& into ) {

	return !into.branches.empty ( ) && !into.branches.back ( ).taking;

}

void code::expand_directive ( expander& into, const piece& hash, stock::list < piece >& line ) {

	if ( line.empty ( ) )
		return;

	piece name = line [ 0 ];
	bool skipping = expand_skipping ( into );

	if ( name.kind == token_kind::NUMBER ) {

		if ( !skipping )
			expand_line ( into, line, 0 );

		return;

	}

	if ( name.kind != token_kind::NAME ) {

		if ( !skipping )
			expand_problem ( into, name, "a directive needs a name after #" );

		return;

	}

	if ( piece_is ( name, "if" ) || piece_is ( name, "ifdef" ) || piece_is ( name, "ifndef" ) || piece_is ( name, "elif" ) || piece_is ( name, "elifdef" ) || piece_is ( name, "elifndef" ) || piece_is ( name, "else" ) || piece_is ( name, "endif" ) ) {

		expand_conditional ( into, name, line, skipping );

		return;

	}

	if ( skipping )
		return;

	if ( piece_is ( name, "include" ) || piece_is ( name, "include_next" ) ) {

		expand_include ( into, hash, line, piece_is ( name, "include_next" ) );

	} else if ( piece_is ( name, "embed" ) ) {

		expand_embed ( into, hash, line );

	} else if ( piece_is ( name, "define" ) ) {

		expand_define ( into, line );

	} else if ( piece_is ( name, "undef" ) ) {

		expand_undefine ( into, line );

	} else if ( piece_is ( name, "pragma" ) ) {

		expand_pragma ( into, name, line.data ( ) + 1, line.count ( ) - 1 );

	} else if ( piece_is ( name, "error" ) || piece_is ( name, "warning" ) ) {

		stock::writer message;

		message.add ( piece_is ( name, "error" ) ? "#error" : "#warning" );

		for ( int32_t i = 1; i < line.count ( ); i++ )
			message.add ( i == 1 ? ": " : ( line [ i ].flags & TOKENS_SPACE_BEFORE ) ? " " : "" ).add ( line [ i ].letters, line [ i ].size );

		if ( piece_is ( name, "error" ) )
			expand_problem ( into, hash, message );
		else
			expand_warning ( into, hash, message );

	} else if ( piece_is ( name, "line" ) ) {

		expand_line ( into, line, 1 );

	} else if ( !piece_is ( name, "ident" ) && !piece_is ( name, "sccs" ) ) {

		stock::writer message;

		message.add ( "unknown directive #" ).add ( name.letters, name.size );
		expand_problem ( into, name, message );

	}

}

void code::expand_conditional ( expander& into, const piece& name, stock::list < piece >& line, bool skipping ) {

	bool is_if = piece_is ( name, "if" );
	bool is_ifdef = piece_is ( name, "ifdef" );
	bool is_ifndef = piece_is ( name, "ifndef" );

	if ( is_if || is_ifdef || is_ifndef ) {

		source_branch made;

		made.line = name.line;
		made.column = name.column;

		if ( skipping ) {

			made.taken = true;
			into.branches.push ( made );

			return;

		}

		bool taking = false;

		if ( is_if )
			taking = expand_condition ( into, name, line, 1 );
		else if ( line.count ( ) >= 2 && line [ 1 ].kind == token_kind::NAME )
			taking = expand_defined ( into, line [ 1 ].name ) == is_ifdef;
		else
			expand_problem ( into, name, "#ifdef and #ifndef need a macro name" );

		made.taking = taking;
		made.taken = taking;
		into.branches.push ( made );

		return;

	}

	if ( into.branches.count ( ) <= ( into.levels.empty ( ) ? 0 : into.levels.back ( ).branches ) ) {

		stock::writer message;

		message.letter ( '#' ).add ( name.letters, name.size ).add ( " without an #if" );
		expand_problem ( into, name, message );

		return;

	}

	source_branch& top = into.branches.back ( );

	if ( piece_is ( name, "endif" ) ) {

		into.branches.pop ( );

		return;

	}

	if ( piece_is ( name, "else" ) ) {

		if ( top.seen_else )
			expand_problem ( into, name, "a second #else for one #if" );

		top.seen_else = true;
		top.taking = !top.taken;
		top.taken = true;

		return;

	}

	if ( top.seen_else )
		expand_problem ( into, name, "#elif after #else" );

	if ( top.taken ) {

		top.taking = false;

		return;

	}

	bool is_elif = piece_is ( name, "elif" );
	bool taking = false;

	if ( is_elif )
		taking = expand_condition ( into, name, line, 1 );
	else if ( line.count ( ) >= 2 && line [ 1 ].kind == token_kind::NAME )
		taking = expand_defined ( into, line [ 1 ].name ) == piece_is ( name, "elifdef" );
	else
		expand_problem ( into, name, "#elifdef and #elifndef need a macro name" );

	into.branches.back ( ).taking = taking;
	into.branches.back ( ).taken = taking;

}

void code::expand_define ( expander& into, const stock::list < piece >& line ) {

	if ( line.count ( ) < 2 || line [ 1 ].kind != token_kind::NAME ) {

		expand_problem ( into, line [ 0 ], "#define needs a macro name" );

		return;

	}

	piece called = line [ 1 ];

	if ( called.name == KEYWORD_DEFINED || called.name == KEYWORD_VA_ARGS || called.name == KEYWORD_VA_OPT ) {

		expand_problem ( into, called, "this name cannot be a macro" );

		return;

	}

	stock::list < int32_t > parameters;
	bool function_like = line.count ( ) > 2 && piece_mark ( line [ 2 ], "(" ) && ( line [ 2 ].flags & TOKENS_SPACE_BEFORE ) == 0;
	bool variadic = false;
	int32_t first = 2;

	if ( function_like ) {

		int32_t at = 3;
		bool closed = false;

		while ( at < line.count ( ) ) {

			const piece& one = line [ at ];

			if ( piece_mark ( one, ")" ) && ( parameters.empty ( ) || variadic ) ) {

				closed = true;
				at++;

				break;

			}

			if ( piece_mark ( one, "..." ) ) {

				variadic = true;

				if ( parameters.empty ( ) || piece_mark ( line [ at - 1 ], "," ) )
					parameters.push ( KEYWORD_VA_ARGS );

				at++;

				if ( at < line.count ( ) && piece_mark ( line [ at ], ")" ) ) {

					closed = true;
					at++;

				}

				break;

			}

			if ( one.kind != token_kind::NAME || one.name == KEYWORD_VA_ARGS ) {

				expand_problem ( into, one, "a macro parameter must be a name" );

				return;

			}

			if ( parameters.has ( one.name ) ) {

				expand_problem ( into, one, "a macro parameter is named twice" );

				return;

			}

			if ( parameters.count ( ) >= EXPAND_MOST_PARAMETERS ) {

				expand_problem ( into, one, "a macro has too many parameters" );

				return;

			}

			parameters.push ( one.name );
			at++;

			if ( at < line.count ( ) && piece_mark ( line [ at ], "," ) ) {

				at++;

				continue;

			}

			if ( at < line.count ( ) && piece_mark ( line [ at ], ")" ) ) {

				closed = true;
				at++;

				break;

			}

			if ( at < line.count ( ) && piece_mark ( line [ at ], "..." ) )
				continue;

			break;

		}

		if ( !closed ) {

			expand_problem ( into, called, "the macro's parameter list is not closed" );

			return;

		}

		first = at;

	}

	stock::list < piece > body;

	for ( int32_t i = first; i < line.count ( ); i++ ) {

		piece one = line [ i ];

		one.flags &= static_cast < uint8_t > ( ~TOKENS_LINE_START );
		one.slot = -1;

		if ( i == first )
			one.flags &= static_cast < uint8_t > ( ~TOKENS_SPACE_BEFORE );

		if ( one.kind == token_kind::NAME ) {

			int32_t slot = function_like ? parameters.find ( one.name ) : -1;

			if ( slot >= 0 )
				one.slot = static_cast < int16_t > ( slot );
			else if ( one.name == KEYWORD_VA_ARGS || one.name == KEYWORD_VA_OPT ) {

				if ( !variadic ) {

					expand_problem ( into, one, "__VA_ARGS__ and __VA_OPT__ can only appear in a variadic macro" );

					return;

				}

			}

		}

		if ( piece_mark ( one, "##" ) )
			one.slot = -2;

		body.push ( one );

	}

	if ( !body.empty ( ) && ( body [ 0 ].slot == -2 || body.back ( ).slot == -2 ) ) {

		expand_problem ( into, body [ 0 ].slot == -2 ? body [ 0 ] : body.back ( ), "## cannot be at either end of a macro" );

		return;

	}

	if ( function_like ) {

		for ( int32_t i = 0; i < body.count ( ); i++ ) {

			if ( !piece_mark ( body [ i ], "#" ) )
				continue;

			if ( i + 1 >= body.count ( ) || body [ i + 1 ].slot < 0 ) {

				expand_problem ( into, body [ i ], "# must be followed by a macro parameter" );

				return;

			}

		}

	}

	int32_t before = expand_find ( into, called.name );

	if ( before >= 0 ) {

		const expand_macro& old = into.macros [ before ];

		if ( old.builtin != expand_builtin::NONE ) {

			expand_problem ( into, called, "a built-in macro cannot be defined again" );

			return;

		}

		bool same = old.function_like == function_like && old.variadic == variadic && old.parameters == parameters.count ( ) && old.count == body.count ( );

		for ( int32_t i = 0; same && i < body.count ( ); i++ )
			same = piece_same ( into.bodies [ old.first + i ], body [ i ] ) && into.bodies [ old.first + i ].slot == body [ i ].slot;

		if ( !same ) {

			stock::writer message;

			message.add ( "macro " ).add ( called.letters, called.size ).add ( " is defined again differently" );
			expand_warning ( into, called, message );

		}

	}

	int32_t index = expand_new_macro ( into, called.name );
	expand_macro& made = into.macros [ index ];

	made.first = into.bodies.count ( );
	made.count = body.count ( );
	made.parameters = parameters.count ( );
	made.function_like = function_like;
	made.variadic = variadic;
	made.file = called.file;
	made.line = called.line;
	into.bodies.add ( body.data ( ), body.count ( ) );

}

void code::expand_undefine ( expander& into, const stock::list < piece >& line ) {

	if ( line.count ( ) < 2 || line [ 1 ].kind != token_kind::NAME ) {

		expand_problem ( into, line [ 0 ], "#undef needs a macro name" );

		return;

	}

	int32_t found = expand_find ( into, line [ 1 ].name );

	if ( found < 0 )
		return;

	if ( into.macros [ found ].builtin != expand_builtin::NONE ) {

		expand_problem ( into, line [ 1 ], "a built-in macro cannot be removed" );

		return;

	}

	into.macros [ found ].removed = true;

}

int32_t code::expand_renamed ( expander& into, const stock::text& path ) {

	int32_t current = into.levels.back ( ).file;

	if ( into.files [ current ].path == path )
		return current;

	for ( int32_t i = 0; i < into.files.count ( ); i++ )
		if ( into.files [ i ].renamed && into.files [ i ].path == path )
			return i;

	expand_file& made = into.files.emplace ( );

	made.path = path;
	made.renamed = true;

	return into.files.count ( ) - 1;

}

void code::expand_line ( expander& into, const stock::list < piece >& line, int32_t first ) {

	stock::list < piece > words;
	uint32_t number = 0;

	expand_isolated ( into, line.data ( ) + first, line.count ( ) - first, words );

	stock::scanned read;

	if ( !words.empty ( ) )
		read = stock::scan_natural ( words [ 0 ].letters, words [ 0 ].size, number );

	if ( !read.fine || read.used != words [ 0 ].size || number > EXPAND_MOST_LINE ) {

		expand_problem ( into, line [ 0 ], "#line needs a line number up to 2147483647" );

		return;

	}

	expand_level& level = into.levels.back ( );

	if ( words.count ( ) > 1 ) {

		stock::text path;

		if ( words [ 1 ].kind != token_kind::STRING || words [ 1 ].letters [ 0 ] != '"' || !string_value ( words [ 1 ].letters, words [ 1 ].size, path ) ) {

			expand_problem ( into, words [ 1 ], "#line takes a file name in plain quotes after the number" );

			return;

		}

		if ( first == 1 && words.count ( ) > 2 )
			expand_warning ( into, words [ 2 ], stock::writer ( ).add ( "#line takes nothing after the file name" ) );

		level.shown = expand_renamed ( into, path );
		level.state.file = into.files [ level.shown ].path.get ( );

	}

	level.state.line += static_cast < int32_t > ( number ) - line.back ( ).line - 1;

}

void code::expand_include ( expander& into, const piece& at, stock::list < piece >& line, bool next ) {

	stock::text path;
	stock::text found;
	bool angled = false;
	int32_t found_in = -1;

	if ( !expand_include_path ( into, line [ 0 ], line, 1, path, angled ) )
		return;

	if ( !expand_find_include ( into, path, angled, next, found, found_in ) ) {

		stock::writer message;

		message.add ( "cannot find the included file \"" ).add ( path ).letter ( '"' );
		expand_problem ( into, line [ 0 ], message );

		return;

	}

	int32_t file = -1;

	for ( int32_t i = 0; i < into.files.count ( ) && file < 0; i++ )
		if ( !into.files [ i ].renamed && into.files [ i ].path == found )
			file = i;

	if ( file >= 0 && into.files [ file ].once && into.files [ file ].seen.has ( into.reading ) )
		return;

	if ( file < 0 ) {

		const char* own = own_headers_text ( found );
		stock::list < uint8_t > bytes;
		os::file_error bad = own ? os::file_error::NONE : expand_read ( found, FILES_LOAD_MOST, EXPAND_MOST_FILE_BYTES, bytes );

		if ( bad == os::file_error::TOO_LARGE ) {

			expand_problem ( into, line [ 0 ], "the included file is too large" );

			return;

		}

		if ( bad != os::file_error::NONE ) {

			stock::writer message;

			message.add ( "cannot read the included file \"" ).add ( found ).letter ( '"' );
			expand_problem ( into, line [ 0 ], message );

			return;

		}

		file = own ? expand_add_file ( into, found, own, stock::length ( own ) ) : expand_add_file ( into, found, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );
		into.files [ file ].found_in = found_in;

		if ( !own )
			into.included.push ( found );

	}

	expand_push_file ( into, file, &at );

}

void code::expand_embed_words ( const stock::list < piece >& line, const char* name, stock::writer& out ) {

	int32_t at = 1;

	while ( at + 1 < line.count ( ) && !( piece_is ( line [ at ], name ) && piece_mark ( line [ at + 1 ], "(" ) ) )
		at++;

	int32_t depth = 1;

	for ( at += 2; at < line.count ( ); at++ ) {

		if ( piece_mark ( line [ at ], "(" ) )
			depth++;
		else if ( piece_mark ( line [ at ], ")" ) && --depth == 0 )
			return;

		out.add ( line [ at ].letters, line [ at ].size ).letter ( ' ' );

	}

}

void code::expand_embed ( expander& into, const piece& at, stock::list < piece >& line ) {

	stock::text path;
	stock::text found;
	bool angled = false;
	int32_t found_in = -1;
	int64_t limit = FILES_LOAD_MOST;

	if ( !expand_include_path ( into, line [ 0 ], line, 1, path, angled ) )
		return;

	for ( int32_t i = 1; i + 3 < line.count ( ); i++ ) {

		if ( !piece_is ( line [ i ], "limit" ) || !piece_mark ( line [ i + 1 ], "(" ) || line [ i + 2 ].kind != token_kind::NUMBER || !piece_mark ( line [ i + 3 ], ")" ) )
			continue;

		limit = 0;

		for ( int32_t k = 0; k < line [ i + 2 ].size && limit >= 0; k++ ) {

			char letter = line [ i + 2 ].letters [ k ];

			if ( letter == '\'' )
				continue;

			limit = letter >= '0' && letter <= '9' && limit < EXPAND_MOST_EMBED_BYTES ? limit * 10 + ( letter - '0' ) : -2;

		}

		if ( limit < 0 ) {

			expand_problem ( into, line [ i + 2 ], "the limit of #embed must be a decimal number" );

			return;

		}

	}

	if ( !expand_find_include ( into, path, angled, false, found, found_in ) ) {

		stock::writer message;

		message.add ( "cannot find the embedded file \"" ).add ( path ).letter ( '"' );
		expand_problem ( into, line [ 0 ], message );

		return;

	}

	stock::list < uint8_t > bytes;

	os::file_error bad = expand_read ( found, limit, EXPAND_MOST_EMBED_BYTES, bytes );

	if ( bad == os::file_error::TOO_LARGE ) {

		expand_problem ( into, line [ 0 ], "the embedded file is too large" );

		return;

	}

	if ( bad != os::file_error::NONE ) {

		stock::writer message;

		message.add ( "cannot read the embedded file \"" ).add ( found ).letter ( '"' );
		expand_problem ( into, line [ 0 ], message );

		return;

	}

	into.included.push ( found );

	stock::writer text;
	stock::writer name;

	expand_embed_words ( line, bytes.empty ( ) ? "if_empty" : "prefix", text );

	for ( int32_t i = 0; i < bytes.count ( ); i++ ) {

		if ( i > 0 )
			text.letter ( ',' );

		text.number ( bytes [ i ] );

	}

	if ( !bytes.empty ( ) )
		expand_embed_words ( line, "suffix", text );

	text.letter ( '\n' );
	name.add ( found ).add ( "#embed" ).number ( into.files.count ( ) );

	int32_t file = expand_add_file ( into, stock::text ( name.get ( ), name.size ( ) ), text.get ( ), text.size ( ) );

	expand_push_file ( into, file, &at );

}

os::file_error code::expand_read ( const stock::text& path, int64_t limit, int64_t most, stock::list < uint8_t >& out ) {

	os::file from;
	int64_t size = 0;
	int64_t got = 0;
	os::file_error bad = from.open ( path, os::file_mode::READ );

	if ( bad == os::file_error::NONE )
		bad = from.size ( size );

	if ( bad != os::file_error::NONE )
		return bad;

	size = stock::min ( size, limit );

	if ( size > most )
		return os::file_error::TOO_LARGE;

	out.resize ( static_cast < int32_t > ( size ) );
	bad = from.read ( out.data ( ), size, got );
	out.cut ( bad == os::file_error::NONE ? static_cast < int32_t > ( got ) : 0 );

	return bad;

}

bool code::expand_include_path ( expander& into, const piece& at, const stock::list < piece >& line, int32_t first, stock::text& path, bool& angled ) {

	if ( line.count ( ) <= first ) {

		expand_problem ( into, at, "#include needs a path" );

		return false;

	}

	const piece& one = line [ first ];

	if ( one.kind == token_kind::STRING && one.size >= 2 && one.letters [ 0 ] == '"' ) {

		angled = false;

		if ( !string_value ( one.letters, one.size, path ) ) {

			expand_problem ( into, one, "the #include path cannot be read" );

			return false;

		}

		return true;

	}

	if ( piece_mark ( one, "<" ) ) {

		stock::writer joined;

		for ( int32_t i = first + 1; i < line.count ( ); i++ ) {

			if ( piece_mark ( line [ i ], ">" ) ) {

				angled = true;
				path = stock::text ( joined.get ( ), joined.size ( ) );

				return true;

			}

			if ( i > first + 1 && ( line [ i ].flags & TOKENS_SPACE_BEFORE ) )
				joined.letter ( ' ' );

			joined.add ( line [ i ].letters, line [ i ].size );

		}

		expand_problem ( into, one, "the #include path has no closing >" );

		return false;

	}

	stock::list < piece > expanded;

	expand_isolated ( into, line.data ( ) + first, line.count ( ) - first, expanded );

	if ( !expanded.empty ( ) && ( expanded [ 0 ].kind == token_kind::STRING || piece_mark ( expanded [ 0 ], "<" ) ) )
		return expand_include_path ( into, at, expanded, 0, path, angled );

	expand_problem ( into, one, "#include needs \"file\" or <file>" );

	return false;

}

bool code::expand_find_include ( expander& into, const stock::text& asked, bool angled, bool next, stock::text& found, int32_t& found_in ) {

	found_in = -1;

	if ( asked.empty ( ) )
		return false;

	stock::text plain = gather_forward_slashes ( asked );

	if ( stock::path_is_absolute ( plain ) ) {

		found = gather_forward_slashes ( stock::path_normalize ( plain ) );

		return os::file_exists ( found ) && !os::file_is_folder ( found );

	}

	int32_t current = into.levels.empty ( ) ? -1 : into.levels.back ( ).file;
	int32_t start = 0;

	if ( !angled && !next && current >= 0 ) {

		stock::text candidate = into.files [ current ].folder.empty ( ) ? gather_forward_slashes ( stock::path_normalize ( plain ) ) : gather_forward_slashes ( stock::path_normalize ( stock::path_join ( into.files [ current ].folder, plain ) ) );

		if ( os::file_exists ( candidate ) && !os::file_is_folder ( candidate ) ) {

			found = candidate;
			found_in = into.files [ current ].found_in;

			return true;

		}

	}

	if ( angled && !next && own_headers_find ( into, plain, false, found ) )
		return true;

	if ( next && current >= 0 )
		start = into.files [ current ].found_in + 1;

	for ( int32_t i = start; i < into.folders.count ( ); i++ ) {

		stock::text candidate = gather_forward_slashes ( stock::path_normalize ( stock::path_join ( into.folders [ i ], plain ) ) );

		if ( os::file_exists ( candidate ) && !os::file_is_folder ( candidate ) ) {

			found = candidate;
			found_in = i;

			return true;

		}

	}

	return !next && own_headers_find ( into, plain, true, found );

}

bool code::expand_tests ( expander& into, const stock::list < piece >& line, int32_t first, stock::list < piece >& ready ) {

	for ( int32_t i = first; i < line.count ( ); i++ ) {

		piece one = line [ i ];

		if ( one.kind != token_kind::NAME ) {

			ready.push ( one );

			continue;

		}

		if ( one.name == KEYWORD_DEFINED ) {

			bool paren = i + 1 < line.count ( ) && piece_mark ( line [ i + 1 ], "(" );
			int32_t named = i + 1 + ( paren ? 1 : 0 );

			if ( named >= line.count ( ) || line [ named ].kind != token_kind::NAME ) {

				expand_problem ( into, one, "defined needs a macro name" );

				return false;

			}

			bool value = expand_defined ( into, line [ named ].name );

			if ( paren && ( named + 1 >= line.count ( ) || !piece_mark ( line [ named + 1 ], ")" ) ) ) {

				expand_problem ( into, one, "expected ) after defined" );

				return false;

			}

			i = paren ? named + 1 : named;
			ready.push ( expand_number ( into, one, value ? 1 : 0 ) );

			continue;

		}

		bool has_include = one.name == KEYWORD_HAS_INCLUDE || one.name == KEYWORD_HAS_INCLUDE_NEXT || one.name == KEYWORD_HAS_EMBED;
		bool has_other = one.name == KEYWORD_HAS_ATTRIBUTE || one.name == KEYWORD_HAS_CPP_ATTRIBUTE || one.name == KEYWORD_HAS_C_ATTRIBUTE || one.name == KEYWORD_HAS_BUILTIN || one.name == KEYWORD_HAS_FEATURE;

		if ( !has_include && !has_other ) {

			ready.push ( one );

			continue;

		}

		if ( i + 1 >= line.count ( ) || !piece_mark ( line [ i + 1 ], "(" ) ) {

			expand_problem ( into, one, "expected ( after this name" );

			return false;

		}

		int32_t close = i + 2;
		int32_t depth = 0;

		while ( close < line.count ( ) && !( depth == 0 && piece_mark ( line [ close ], ")" ) ) ) {

			if ( piece_mark ( line [ close ], "(" ) )
				depth++;
			else if ( piece_mark ( line [ close ], ")" ) )
				depth--;

			close++;

		}

		if ( close >= line.count ( ) ) {

			expand_problem ( into, one, "expected ) to close this test" );

			return false;

		}

		int64_t value = 0;

		if ( has_include ) {

			stock::list < piece > inner;
			stock::text path;
			stock::text found;
			bool angled = false;
			int32_t found_in = -1;

			inner.add ( line.data ( ) + i + 2, close - i - 2 );

			if ( !expand_include_path ( into, one, inner, 0, path, angled ) )
				return false;

			value = expand_find_include ( into, path, angled, one.name == KEYWORD_HAS_INCLUDE_NEXT, found, found_in ) ? 1 : 0;

			stock::list < uint8_t > first;

			if ( value == 1 && one.name == KEYWORD_HAS_EMBED && expand_read ( found, 1, 1, first ) == os::file_error::NONE && first.empty ( ) )
				value = 2;

		} else {

			stock::writer asked;

			for ( int32_t k = i + 2; k < close; k++ )
				asked.add ( line [ k ].letters, line [ k ].size );

			if ( one.name == KEYWORD_HAS_BUILTIN )
				value = names_supplied ( names_find ( *into.names, asked.get ( ), asked.size ( ) ) ) ? 1 : 0;
			else if ( one.name == KEYWORD_HAS_CPP_ATTRIBUTE )
				value = expand_known_attribute ( asked.get ( ), asked.size ( ), false ) ? 201603 : 0;
			else if ( one.name == KEYWORD_HAS_C_ATTRIBUTE )
				value = expand_known_attribute ( asked.get ( ), asked.size ( ), true ) ? 202311 : 0;
			else if ( one.name == KEYWORD_HAS_ATTRIBUTE )
				value = expand_known_attribute ( asked.get ( ), asked.size ( ), false ) ? 1 : 0;

		}

		ready.push ( expand_number ( into, one, value ) );
		i = close;

	}

	return true;

}

bool code::expand_condition ( expander& into, const piece& at, stock::list < piece >& line, int32_t first ) {

	stock::list < piece > ready;
	stock::list < piece > spread;
	stock::list < piece > expanded;

	if ( !expand_tests ( into, line, first, ready ) )
		return false;

	expand_isolated ( into, ready.data ( ), ready.count ( ), spread );

	if ( !expand_tests ( into, spread, 0, expanded ) )
		return false;

	if ( expanded.empty ( ) ) {

		expand_problem ( into, at, "#if needs a condition" );

		return false;

	}

	stock::writer letters;
	stock::list < int32_t > offsets;
	stock::list < token > tokens;

	for ( const piece& one : expanded ) {

		offsets.push ( letters.size ( ) );
		letters.add ( one.letters, one.size ).letter ( ' ' );

	}

	for ( int32_t i = 0; i < expanded.count ( ); i++ ) {

		token& made = tokens.emplace ( );

		made.at = offsets [ i ];
		made.size = expanded [ i ].size;
		made.line = expanded [ i ].line;
		made.column = expanded [ i ].column;
		made.mark = expanded [ i ].mark;
		made.kind = expanded [ i ].kind;
		made.flags = expanded [ i ].flags;

	}

	constant_names names;

	names.value = expand_zero_value;
	names.context = &into;

	constant_result result = constant_evaluate ( letters.get ( ), tokens.data ( ), tokens.count ( ), &names, 0 );

	if ( result.state == constant_state::CONSTANT )
		return result.value.value != 0;

	stock::writer message;
	const piece& where = result.why_token >= 0 && result.why_token < expanded.count ( ) ? expanded [ result.why_token ] : at;

	message.add ( "the #if condition cannot be read: " ).add ( result.why );
	expand_problem ( into, where, message );

	return false;

}

bool code::expand_defined ( const expander& into, int32_t name ) {

	return expand_find ( into, name ) >= 0 || ( name >= KEYWORD_HAS_INCLUDE && name <= KEYWORD_HAS_FEATURE );

}

int32_t code::expand_find ( const expander& into, int32_t name ) {

	if ( name < 0 || name >= into.macro_of.count ( ) )
		return -1;

	int32_t found = into.macro_of [ name ];

	return found >= 0 && !into.macros [ found ].removed ? found : -1;

}

int32_t code::expand_new_macro ( expander& into, int32_t name ) {

	while ( into.macro_of.count ( ) <= name )
		into.macro_of.push ( -1 );

	expand_macro& made = into.macros.emplace ( );

	made.name = name;
	into.macro_of [ name ] = into.macros.count ( ) - 1;

	return into.macros.count ( ) - 1;

}

bool code::expand_raw ( expander& into, piece& out, bool& from_context ) {

	for ( ;; ) {

		if ( into.stopped )
			return false;

		if ( !into.contexts.empty ( ) ) {

			expand_context& top = into.contexts.back ( );

			if ( top.at < top.count ) {

				out = into.pool [ top.first + top.at ];
				top.at++;
				from_context = true;

				return true;

			}

			if ( top.barrier )
				return false;

			if ( top.macro >= 0 )
				into.macros [ top.macro ].active = false;

			into.pool.cut ( top.first );
			into.contexts.pop ( );

			continue;

		}

		from_context = false;

		if ( !into.held.empty ( ) ) {

			out = into.held.back ( );
			into.held.pop ( );

			return true;

		}

		return expand_file_token ( into, out );

	}

}

void code::expand_unread ( expander& into, const piece& one, bool from_context ) {

	if ( from_context && !into.contexts.empty ( ) )
		into.contexts.back ( ).at--;
	else
		into.held.push ( one );

}

bool code::expand_next ( expander& into, piece& out ) {

	for ( ;; ) {

		bool from_context = false;

		if ( !expand_raw ( into, out, from_context ) )
			return false;

		if ( out.kind != token_kind::NAME || ( out.flags & EXPAND_PAINTED ) )
			return true;

		int32_t macro = expand_find ( into, out.name );

		if ( macro < 0 )
			return true;

		if ( into.macros [ macro ].active ) {

			out.flags |= EXPAND_PAINTED;

			return true;

		}

		if ( into.macros [ macro ].builtin != expand_builtin::NONE ) {

			if ( expand_builtin_value ( into, macro, out ) )
				continue;

			return true;

		}

		if ( into.macros [ macro ].function_like ) {

			piece next;
			bool next_context = false;

			if ( !expand_raw ( into, next, next_context ) )
				return true;

			if ( !piece_mark ( next, "(" ) ) {

				expand_unread ( into, next, next_context );

				return true;

			}

		}

		expand_invoke ( into, macro, out );

	}

}

bool code::expand_invoke ( expander& into, int32_t macro, const piece& name ) {

	expand_macro def = into.macros [ macro ];
	stock::list < piece > result;

	if ( into.contexts.empty ( ) )
		into.produced = 0;

	if ( def.function_like ) {

		stock::list < piece > tokens;
		stock::list < int32_t > starts;

		if ( !expand_arguments ( into, name, def, tokens, starts ) )
			return false;

		expand_substitute ( into, def, into.bodies.data ( ) + def.first, def.count, tokens, starts, result );

	} else {

		result.add ( into.bodies.data ( ) + def.first, def.count );

	}

	expand_paste_all ( into, name, result );

	stock::list < piece > kept;

	for ( int32_t i = 0; i < result.count ( ); i++ ) {

		piece one = result [ i ];

		if ( one.flags & EXPAND_PLACEMARKER )
			continue;

		one.file = name.file;
		one.line = name.line;
		one.column = name.column;
		one.slot = -1;
		one.flags &= static_cast < uint8_t > ( ~TOKENS_LINE_START );

		if ( kept.empty ( ) )
			one.flags = static_cast < uint8_t > ( ( one.flags & ~TOKENS_SPACE_BEFORE ) | ( name.flags & ( TOKENS_SPACE_BEFORE | TOKENS_LINE_START ) ) );

		kept.push ( one );

	}

	into.produced += kept.count ( ) + 1;

	if ( into.produced > EXPAND_MOST_PIECES ) {

		expand_problem ( into, name, "macro expansion makes too many tokens" );
		into.stopped = true;

		return false;

	}

	into.macros [ macro ].active = true;

	if ( !expand_push_context ( into, kept.data ( ), kept.count ( ), macro, false, name ) ) {

		into.macros [ macro ].active = false;

		return false;

	}

	return true;

}

bool code::expand_arguments ( expander& into, const piece& name, const expand_macro& macro, stock::list < piece >& tokens, stock::list < int32_t >& starts ) {

	int32_t depth = 0;

	starts.push ( 0 );

	for ( ;; ) {

		piece one;
		bool from_context = false;

		if ( !expand_raw ( into, one, from_context ) ) {

			stock::writer message;

			message.add ( "the call of macro " ).add ( name.letters, name.size ).add ( " is not closed" );
			expand_problem ( into, name, message );

			return false;

		}

		if ( piece_mark ( one, "(" ) ) {

			depth++;

		} else if ( piece_mark ( one, ")" ) ) {

			if ( depth == 0 )
				break;

			depth--;

		} else if ( piece_mark ( one, "," ) && depth == 0 && !( macro.variadic && starts.count ( ) >= macro.parameters ) ) {

			starts.push ( tokens.count ( ) );

			continue;

		}

		if ( one.flags & TOKENS_LINE_START )
			one.flags = static_cast < uint8_t > ( ( one.flags & ~TOKENS_LINE_START ) | TOKENS_SPACE_BEFORE );

		tokens.push ( one );

		if ( tokens.count ( ) > EXPAND_MOST_PIECES ) {

			expand_problem ( into, name, "a macro argument is too long" );
			into.stopped = true;

			return false;

		}

	}

	int32_t given = starts.count ( );

	if ( macro.parameters == 0 ) {

		if ( given == 1 && tokens.empty ( ) ) {

			starts.clear ( );

			return true;

		}

		stock::writer message;

		message.add ( "macro " ).add ( name.letters, name.size ).add ( " takes no arguments" );
		expand_problem ( into, name, message );

		return false;

	}

	if ( macro.variadic && given == macro.parameters - 1 )
		return true;

	if ( given != macro.parameters ) {

		stock::writer message;

		message.add ( "macro " ).add ( name.letters, name.size ).add ( " takes " ).number ( macro.variadic ? macro.parameters - 1 : macro.parameters ).add ( macro.variadic ? " or more" : "" ).add ( " arguments but " ).number ( given ).add ( " were given" );
		expand_problem ( into, name, message );

		return false;

	}

	return true;

}

void code::expand_argument_range ( const stock::list < piece >& tokens, const stock::list < int32_t >& starts, int32_t slot, int32_t& first, int32_t& end ) {

	first = slot < starts.count ( ) ? starts [ slot ] : tokens.count ( );
	end = slot + 1 < starts.count ( ) ? starts [ slot + 1 ] : tokens.count ( );

}

bool code::expand_joins_rest ( const expand_macro& macro, const piece* body, int32_t count, int32_t at ) {

	return macro.variadic && body [ at ].slot == -2 && at > 0 && at + 1 < count && piece_mark ( body [ at - 1 ], "," ) && body [ at + 1 ].slot == macro.parameters - 1;

}

void code::expand_substitute ( expander& into, const expand_macro& macro, const piece* body, int32_t count, const stock::list < piece >& tokens, const stock::list < int32_t >& starts, stock::list < piece >& out ) {

	bool omitted = starts.count ( ) < macro.parameters || ( macro.parameters == 1 && tokens.empty ( ) );

	for ( int32_t i = 0; i < count; i++ ) {

		piece one = body [ i ];

		if ( expand_joins_rest ( macro, body, count, i ) ) {

			if ( omitted ) {

				out.pop ( );
				i++;

			}

			continue;

		}

		if ( piece_mark ( one, "#" ) && i + 1 < count && body [ i + 1 ].slot >= 0 ) {

			int32_t first = 0;
			int32_t end = 0;

			expand_argument_range ( tokens, starts, body [ i + 1 ].slot, first, end );

			piece made = expand_stringize ( into, one, tokens.data ( ) + first, end - first );

			made.flags = one.flags & TOKENS_SPACE_BEFORE;
			out.push ( made );
			i++;

			continue;

		}

		if ( one.kind == token_kind::NAME && one.name == KEYWORD_VA_OPT && macro.variadic ) {

			if ( i + 1 >= count || !piece_mark ( body [ i + 1 ], "(" ) ) {

				expand_problem ( into, one, "__VA_OPT__ needs ( after it" );

				return;

			}

			int32_t close = i + 2;
			int32_t depth = 0;

			while ( close < count && !( depth == 0 && piece_mark ( body [ close ], ")" ) ) ) {

				if ( piece_mark ( body [ close ], "(" ) )
					depth++;
				else if ( piece_mark ( body [ close ], ")" ) )
					depth--;

				close++;

			}

			if ( close >= count ) {

				expand_problem ( into, one, "__VA_OPT__ is not closed" );

				return;

			}

			int32_t first = 0;
			int32_t end = 0;
			stock::list < piece > spread;

			expand_argument_range ( tokens, starts, macro.parameters - 1, first, end );
			expand_isolated ( into, tokens.data ( ) + first, end - first, spread );

			if ( spread.empty ( ) ) {

				piece mark = one;

				mark.flags = EXPAND_PLACEMARKER;
				out.push ( mark );

			} else {

				expand_substitute ( into, macro, body + i + 2, close - i - 2, tokens, starts, out );

			}

			i = close;

			continue;

		}

		if ( one.slot < 0 ) {

			out.push ( one );

			continue;

		}

		int32_t first = 0;
		int32_t end = 0;
		bool pasted = ( i > 0 && body [ i - 1 ].slot == -2 && !expand_joins_rest ( macro, body, count, i - 1 ) ) || ( i + 1 < count && body [ i + 1 ].slot == -2 );

		expand_argument_range ( tokens, starts, one.slot, first, end );

		if ( pasted ) {

			if ( first == end ) {

				piece mark = one;

				mark.flags = EXPAND_PLACEMARKER;
				out.push ( mark );

				continue;

			}

			for ( int32_t k = first; k < end; k++ ) {

				piece copied = tokens [ k ];

				copied.slot = -1;

				if ( k == first )
					copied.flags = static_cast < uint8_t > ( ( copied.flags & ~TOKENS_SPACE_BEFORE ) | ( one.flags & TOKENS_SPACE_BEFORE ) );

				out.push ( copied );

			}

			continue;

		}

		stock::list < piece > spread;

		expand_isolated ( into, tokens.data ( ) + first, end - first, spread );

		for ( int32_t k = 0; k < spread.count ( ); k++ ) {

			piece copied = spread [ k ];

			copied.slot = -1;

			if ( k == 0 )
				copied.flags = static_cast < uint8_t > ( ( copied.flags & ~TOKENS_SPACE_BEFORE ) | ( one.flags & TOKENS_SPACE_BEFORE ) );

			out.push ( copied );

		}

	}

}

void code::expand_paste_all ( expander& into, const piece& name, stock::list < piece >& list ) {

	bool any = false;

	for ( const piece& one : list )
		any = any || one.slot == -2;

	if ( !any )
		return;

	stock::list < piece > done;

	for ( int32_t i = 0; i < list.count ( ); i++ ) {

		if ( list [ i ].slot == -2 && !done.empty ( ) && i + 1 < list.count ( ) ) {

			piece left = done.back ( );
			piece right = list [ i + 1 ];
			piece joined;

			if ( left.flags & EXPAND_PLACEMARKER )
				joined = right;
			else if ( right.flags & EXPAND_PLACEMARKER )
				joined = left;
			else if ( !expand_paste ( into, left, right, joined ) ) {

				stock::writer message;

				message.add ( "pasting " ).add ( left.letters, left.size ).add ( " and " ).add ( right.letters, right.size ).add ( " does not give a valid token" );
				expand_problem ( into, name, message );
				joined = left;

			}

			done.back ( ) = joined;
			i++;

			continue;

		}

		done.push ( list [ i ] );

	}

	list = stock::move ( done );

}

void code::expand_split ( expander& into, const stock::text& letters, const piece& at, stock::list < piece >& out ) {

	char* kept = static_cast < char* > ( stock::arena_take ( into.made, letters.size ( ) + 1, 1 ) );
	lexer state;
	token one;

	stock::bytes_copy ( kept, letters.get ( ), letters.size ( ) );
	kept [ letters.size ( ) ] = 0;
	lex_start ( state, kept, letters.size ( ), "", nullptr );
	state.quiet = true;
	state.loose = true;

	while ( lex ( state, one ) ) {

		piece& made = out.emplace ( );

		made = at;
		made.letters = kept + one.at;
		made.size = one.size;
		made.kind = one.kind;
		made.mark = one.mark;
		made.name = one.kind == token_kind::NAME ? names_intern ( *into.names, made.letters, made.size ) : -1;
		made.flags = one.flags;

	}

}

void code::expand_pragma ( expander& into, const piece& at, const piece* words, int32_t count ) {

	if ( count == 0 )
		return;

	if ( piece_is ( words [ 0 ], "once" ) && !into.levels.empty ( ) )
		into.files [ into.levels.back ( ).file ].once = true;

	if ( piece_is ( words [ 0 ], "push_macro" ) || piece_is ( words [ 0 ], "pop_macro" ) )
		expand_pragma_macro ( into, words, count );

	bool packs = piece_is ( words [ 0 ], "pack" );
	bool layers = packs || piece_is ( words [ 0 ], "vtordisp" );

	if ( !layers && !piece_is ( words [ 0 ], "comment" ) )
		return;

	stock::list < piece > said;

	expand_isolated ( into, words + 1, count - 1, said );

	if ( layers )
		pragmas_layers ( into, at, said.data ( ), said.count ( ), packs );
	else
		expand_pragma_comment ( into, said.data ( ), said.count ( ) );

}

void code::expand_pragma_macro ( expander& into, const piece* words, int32_t count ) {

	stock::text letters;

	if ( count < 4 || words [ 2 ].kind != token_kind::STRING || !string_value ( words [ 2 ].letters, words [ 2 ].size, letters ) )
		return;

	int32_t name = names_intern ( *into.names, letters.get ( ), letters.size ( ) );

	if ( piece_is ( words [ 0 ], "push_macro" ) ) {

		expand_pushed& kept = into.pushed.emplace ( );

		kept.name = name;
		kept.macro = expand_find ( into, name );

		return;

	}

	for ( int32_t i = into.pushed.count ( ) - 1; i >= 0; i-- ) {

		if ( into.pushed [ i ].name != name )
			continue;

		int32_t before = into.pushed [ i ].macro;

		while ( into.macro_of.count ( ) <= name )
			into.macro_of.push ( -1 );

		into.macro_of [ name ] = before;

		if ( before >= 0 )
			into.macros [ before ].removed = false;

		into.pushed.remove ( i );

		return;

	}

}

void code::expand_pragma_comment ( expander& into, const piece* words, int32_t count ) {

	stock::writer said;

	for ( int32_t i = 3; i < count - 1; i++ ) {

		stock::text part;

		if ( words [ i ].kind != token_kind::STRING || !string_value ( words [ i ].letters, words [ i ].size, part ) )
			return;

		said.add ( part );

	}

	if ( said.size ( ) == 0 )
		return;

	if ( piece_is ( words [ 1 ], "lib" ) )
		into.directives.add ( " /DEFAULTLIB:\"" ).add ( said.get ( ), said.size ( ) ).letter ( '"' );
	else if ( piece_is ( words [ 1 ], "linker" ) )
		into.directives.letter ( ' ' ).add ( said.get ( ), said.size ( ) );

}

bool code::expand_paste ( expander& into, const piece& left, const piece& right, piece& out ) {

	int32_t size = left.size + right.size;
	char* kept = static_cast < char* > ( stock::arena_take ( into.made, size + 1, 1 ) );

	if ( !kept )
		return false;

	stock::bytes_copy ( kept, left.letters, left.size );
	stock::bytes_copy ( kept + left.size, right.letters, right.size );
	kept [ size ] = 0;

	lexer state;
	token one;

	lex_start ( state, kept, size, "", nullptr );
	state.quiet = true;
	state.loose = true;

	if ( !lex ( state, one ) || one.at != 0 || one.size != size || ( one.flags & TOKENS_BROKEN ) != 0 )
		return false;

	out = left;
	out.letters = kept;
	out.size = size;
	out.kind = one.kind;
	out.mark = one.mark;
	out.slot = -1;
	out.name = one.kind == token_kind::NAME ? names_intern ( *into.names, kept, size ) : -1;
	out.flags = static_cast < uint8_t > ( ( left.flags & TOKENS_SPACE_BEFORE ) | ( one.flags & ( TOKENS_FLOATING | TOKENS_RAW ) ) );

	return true;

}

code::piece code::expand_stringize ( expander& into, const piece& at, const piece* tokens, int32_t count ) {

	stock::writer made;

	made.letter ( '"' );

	for ( int32_t i = 0; i < count; i++ ) {

		const piece& one = tokens [ i ];

		if ( i > 0 && ( one.flags & ( TOKENS_SPACE_BEFORE | TOKENS_LINE_START ) ) )
			made.letter ( ' ' );

		if ( one.kind != token_kind::STRING && one.kind != token_kind::CHARACTER ) {

			made.add ( one.letters, one.size );

			continue;

		}

		for ( int32_t k = 0; k < one.size; k++ ) {

			if ( one.letters [ k ] == '"' || one.letters [ k ] == '\\' )
				made.letter ( '\\' );

			made.letter ( one.letters [ k ] );

		}

	}

	made.letter ( '"' );

	return expand_made ( into, at, made.get ( ), made.size ( ), token_kind::STRING );

}

void code::expand_isolated ( expander& into, const piece* in, int32_t count, stock::list < piece >& out ) {

	if ( count <= 0 )
		return;

	int32_t depth = into.contexts.count ( );

	if ( !expand_push_context ( into, in, count, -1, true, in [ 0 ] ) )
		return;

	piece one;

	while ( expand_next ( into, one ) )
		out.push ( one );

	while ( into.contexts.count ( ) > depth ) {

		const expand_context& top = into.contexts.back ( );

		if ( top.macro >= 0 )
			into.macros [ top.macro ].active = false;

		into.pool.cut ( top.first );
		into.contexts.pop ( );

	}

}

bool code::expand_push_context ( expander& into, const piece* items, int32_t count, int32_t macro, bool barrier, const piece& at ) {

	if ( into.contexts.count ( ) >= EXPAND_MOST_CONTEXTS ) {

		expand_problem ( into, at, "macro expansion nests too deeply" );
		into.stopped = true;

		return false;

	}

	expand_context made;

	made.first = into.pool.count ( );
	made.count = count;
	made.macro = macro;
	made.barrier = barrier;
	into.pool.add ( items, count );
	into.contexts.push ( made );

	return true;

}

bool code::expand_builtin_value ( expander& into, int32_t macro, const piece& name ) {

	expand_builtin kind = into.macros [ macro ].builtin;
	piece made;

	if ( kind == expand_builtin::PRAGMA ) {

		piece open;
		piece said;
		piece close;
		bool from_context = false;

		if ( !expand_raw ( into, open, from_context ) || !piece_mark ( open, "(" ) || !expand_raw ( into, said, from_context ) || said.kind != token_kind::STRING || !expand_raw ( into, close, from_context ) || !piece_mark ( close, ")" ) ) {

			expand_problem ( into, name, "_Pragma needs ( \"text\" )" );

			return true;

		}

		stock::text inside;

		if ( string_value ( said.letters, said.size, inside ) ) {

			stock::list < piece > words;

			expand_split ( into, inside, name, words );
			expand_pragma ( into, name, words.data ( ), words.count ( ) );

		}

		return true;

	}

	if ( kind == expand_builtin::PRAGMA_WORDS ) {

		stock::list < piece > words;
		piece one;
		int32_t depth = 0;
		bool from_context = false;

		do {

			if ( !expand_raw ( into, one, from_context ) || ( depth == 0 && !piece_mark ( one, "(" ) ) ) {

				expand_problem ( into, name, "__pragma needs ( words )" );

				return true;

			}

			depth += piece_mark ( one, "(" ) ? 1 : piece_mark ( one, ")" ) ? -1 : 0;
			words.push ( one );

		} while ( depth > 0 );

		expand_pragma ( into, name, words.data ( ) + 1, words.count ( ) - 2 );

		return true;

	}

	if ( kind == expand_builtin::FILE_NAME ) {

		stock::writer quoted;
		const char* path = expand_file_path ( into, name.file );

		quoted.letter ( '"' );

		for ( int32_t i = 0; path [ i ]; i++ ) {

			if ( path [ i ] == '"' || path [ i ] == '\\' )
				quoted.letter ( '\\' );

			quoted.letter ( path [ i ] );

		}

		quoted.letter ( '"' );
		made = expand_made ( into, name, quoted.get ( ), quoted.size ( ), token_kind::STRING );

	} else if ( kind == expand_builtin::LINE ) {

		made = expand_number ( into, name, name.line );

	} else if ( kind == expand_builtin::COUNTER ) {

		made = expand_number ( into, name, into.counter++ );

	} else if ( kind == expand_builtin::DATE ) {

		made = expand_made ( into, name, "\"Jan  1 2000\"", 13, token_kind::STRING );

	} else {

		made = expand_made ( into, name, "\"00:00:00\"", 10, token_kind::STRING );

	}

	made.flags = name.flags & TOKENS_SPACE_BEFORE;

	return expand_push_context ( into, &made, 1, -1, false, name );

}

code::piece code::expand_made ( expander& into, const piece& at, const char* letters, int32_t size, token_kind kind ) {

	char* kept = static_cast < char* > ( stock::arena_take ( into.made, size + 1, 1 ) );
	piece made = at;

	if ( kept ) {

		stock::bytes_copy ( kept, letters, size );
		kept [ size ] = 0;

	}

	made.letters = kept ? kept : "";
	made.size = kept ? size : 0;
	made.kind = kind;
	made.mark = 0;
	made.slot = -1;
	made.flags = 0;
	made.name = kind == token_kind::NAME && kept ? names_intern ( *into.names, kept, size ) : -1;

	return made;

}

code::piece code::expand_number ( expander& into, const piece& at, int64_t value ) {

	stock::writer digits;

	digits.number ( value );

	return expand_made ( into, at, digits.get ( ), digits.size ( ), token_kind::NUMBER );

}

bool code::piece_is ( const piece& one, const char* name ) {

	return one.kind == token_kind::NAME && one.size == stock::length ( name ) && stock::bytes_equal ( one.letters, name, one.size );

}

bool code::piece_mark ( const piece& one, const char* mark ) {

	return one.kind == token_kind::MARK && one.mark == mark_of ( mark );

}

stock::text code::piece_text ( const piece& one ) {

	return stock::text ( one.letters, one.size );

}

bool code::piece_same ( const piece& a, const piece& b ) {

	return a.kind == b.kind && a.size == b.size && stock::bytes_equal ( a.letters, b.letters, a.size ) && ( a.flags & TOKENS_SPACE_BEFORE ) == ( b.flags & TOKENS_SPACE_BEFORE );

}

code::constant_state code::expand_zero_value ( void* context, const char* name, int32_t size, int32_t depth, constant& out ) {

	out = constant { };

	return constant_state::CONSTANT;

}

bool code::expand_known_attribute ( const char* letters, int32_t size, bool in_c ) {

	const char* known [ 7 ] = { "nodiscard", "maybe_unused", "noreturn", "fallthrough", "deprecated", "likely", "unlikely" };

	for ( int32_t i = 0; i < ( in_c ? 5 : 7 ); i++ )
		if ( stock::length ( known [ i ] ) == size && stock::bytes_equal ( known [ i ], letters, size ) )
			return true;

	return false;

}

const char* code::expand_file_path ( const expander& into, int32_t file ) {

	return file >= 0 && file < into.files.count ( ) ? into.files [ file ].path.get ( ) : "";

}