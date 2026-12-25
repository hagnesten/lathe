#include "code/reflect/source/source.h"
#include "sdk/lathe/lathe.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit const code::known_macro code::source_known_macros [ SOURCE_KNOWN_MACRO_COUNT ] = {

	{ "_WIN32", 1 },
	{ "_WIN64", 1 },
	{ "_M_X64", 100 },
	{ "_M_AMD64", 100 },
	{ "__x86_64__", 1 },
	{ "__clang__", 1 },
	{ "__cplusplus", 202002 },
	{ "LATHE", 1 },
	{ "LATHE_REFLECT", 1 },
	{ "LATHE_SDK_VERSION", LATHE_SDK_VERSION }

};

const char* code::source_file::text ( ) const {

	return letters.count ( ) > 0 ? letters.data ( ) : "";

}

int32_t code::source_file::size ( ) const {

	return letters.count ( ) > 0 ? letters.count ( ) - 1 : 0;

}

void code::source_known ( const stock::list < source_define >* defines, stock::list < known_macro >& known, source_options& out ) {

	known.clear ( );

	for ( const known_macro& one : source_known_macros )
		known.push ( one );

	for ( int32_t i = 0; defines && i < defines->count ( ); i++ )
		known.push ( known_macro { ( *defines ) [ i ].name.get ( ), ( *defines ) [ i ].value } );

	out.known = known.data ( );
	out.known_count = known.count ( );

}

void code::source_splice ( const char* letters, int32_t size, source_file& into ) {

	into.letters.clear ( );
	into.splices.clear ( );
	into.letters.reserve ( size + 1 );

	int32_t from = 0;

	for ( int32_t at = 0; at < size; at++ ) {

		if ( letters [ at ] != '\\' )
			continue;

		int32_t look = at + 1;

		while ( look < size && ( letters [ look ] == ' ' || letters [ look ] == '\t' ) )
			look++;

		if ( look + 1 < size && letters [ look ] == '\r' && letters [ look + 1 ] == '\n' )
			look++;

		if ( look >= size || letters [ look ] != '\n' )
			continue;

		into.letters.add ( letters + from, at - from );
		into.splices.push ( into.letters.count ( ) );
		from = look + 1;
		at = look;

	}

	into.letters.add ( letters + from, size - from );
	into.letters.push ( 0 );

}

bool code::source_read ( const char* name, const char* letters, int32_t size, source_file& into, problems& report, const source_options* options ) {

	source_options plain;
	source_reader reader;
	int32_t errors = report.errors;

	into.name = stock::text ( name ? name : "" );
	into.tokens.clear ( );
	into.includes.clear ( );
	into.macros.clear ( );
	into.macro_tokens.clear ( );
	into.pragma_once = false;
	source_splice ( letters, size > 0 ? size : 0, into );

	reader.file = &into;
	reader.report = &report;
	reader.options = options ? options : &plain;
	lex_start ( reader.state, into.text ( ), into.size ( ), into.name.get ( ), &report );
	reader.state.splices = into.splices.data ( );
	reader.state.splice_count = into.splices.count ( );
	into.tokens.reserve ( into.size ( ) / 5 + 16 );

	token one;

	for ( ;; ) {

		reader.state.quiet = source_skipping ( reader );

		if ( !lex ( reader.state, one ) )
			break;

		if ( ( one.flags & TOKENS_LINE_START ) && token_mark ( one, "#" ) ) {

			reader.directive = one;
			reader.line.clear ( );

			for ( ;; ) {

				uint8_t flags = lex_space ( reader.state );

				if ( reader.state.at >= reader.state.size || ( flags & TOKENS_LINE_START ) )
					break;

				token next;

				lex ( reader.state, next );
				reader.line.push ( next );

			}

			source_directive ( reader );

			continue;

		}

		if ( !source_skipping ( reader ) )
			into.tokens.push ( one );

	}

	into.tokens.push ( one );
	into.lines = reader.state.line;

	for ( const source_branch& open : reader.branches ) {

		token where;

		where.line = open.line;
		where.column = open.column;
		source_report ( reader, problem_level::ERROR, where, "#if is not closed by an #endif" );

	}

	return report.errors == errors;

}

bool code::source_skipping ( const source_reader& reader ) {

	return reader.branches.count ( ) > 0 && !reader.branches.back ( ).taking;

}

void code::source_directive ( source_reader& reader ) {

	if ( reader.line.empty ( ) )
		return;

	const char* letters = reader.file->text ( );
	const token& name = reader.line [ 0 ];
	bool skipping = source_skipping ( reader );

	if ( name.kind != token_kind::NAME )
		return;

	bool is_if = token_is ( letters, name, "if" );
	bool is_ifdef = token_is ( letters, name, "ifdef" );
	bool is_ifndef = token_is ( letters, name, "ifndef" );

	if ( is_if || is_ifdef || is_ifndef ) {

		source_branch& made = reader.branches.emplace ( );

		made.line = reader.directive.line;
		made.column = reader.directive.column;

		if ( skipping ) {

			made.taken = true;

			return;

		}

		bool taking = false;

		if ( is_if ) {

			taking = source_condition ( reader, 1 );

		} else if ( reader.line.count ( ) >= 2 && reader.line [ 1 ].kind == token_kind::NAME ) {

			taking = source_macro_defined ( &reader, letters + reader.line [ 1 ].at, reader.line [ 1 ].size ) == is_ifdef;

		} else {

			source_report ( reader, problem_level::ERROR, name, "#ifdef and #ifndef need a macro name" );

		}

		reader.branches.back ( ).taking = taking;
		reader.branches.back ( ).taken = taking;

		return;

	}

	bool is_elif = token_is ( letters, name, "elif" );
	bool is_elifdef = token_is ( letters, name, "elifdef" );
	bool is_elifndef = token_is ( letters, name, "elifndef" );

	if ( is_elif || is_elifdef || is_elifndef ) {

		if ( reader.branches.empty ( ) ) {

			source_report ( reader, problem_level::ERROR, name, "#elif without an #if" );

			return;

		}

		if ( reader.branches.back ( ).seen_else )
			source_report ( reader, problem_level::ERROR, name, "#elif after #else" );

		if ( reader.branches.back ( ).taken ) {

			reader.branches.back ( ).taking = false;

			return;

		}

		bool taking = false;

		if ( is_elif )
			taking = source_condition ( reader, 1 );
		else if ( reader.line.count ( ) >= 2 && reader.line [ 1 ].kind == token_kind::NAME )
			taking = source_macro_defined ( &reader, letters + reader.line [ 1 ].at, reader.line [ 1 ].size ) == is_elifdef;
		else
			source_report ( reader, problem_level::ERROR, name, "#elifdef and #elifndef need a macro name" );

		reader.branches.back ( ).taking = taking;
		reader.branches.back ( ).taken = taking;

		return;

	}

	if ( token_is ( letters, name, "else" ) ) {

		if ( reader.branches.empty ( ) ) {

			source_report ( reader, problem_level::ERROR, name, "#else without an #if" );

			return;

		}

		source_branch& top = reader.branches.back ( );

		if ( top.seen_else )
			source_report ( reader, problem_level::ERROR, name, "a second #else for one #if" );

		top.seen_else = true;
		top.taking = !top.taken;
		top.taken = true;

		return;

	}

	if ( token_is ( letters, name, "endif" ) ) {

		if ( reader.branches.empty ( ) )
			source_report ( reader, problem_level::ERROR, name, "#endif without an #if" );
		else
			reader.branches.pop ( );

		return;

	}

	if ( skipping )
		return;

	if ( token_is ( letters, name, "include" ) || token_is ( letters, name, "include_next" ) ) {

		source_include_line ( reader );

	} else if ( token_is ( letters, name, "pragma" ) ) {

		if ( reader.line.count ( ) >= 2 && token_is ( letters, reader.line [ 1 ], "once" ) )
			reader.file->pragma_once = true;

	} else if ( token_is ( letters, name, "define" ) ) {

		source_define_line ( reader );

	} else if ( token_is ( letters, name, "undef" ) ) {

		if ( reader.line.count ( ) >= 2 && reader.line [ 1 ].kind == token_kind::NAME ) {

			source_macro& gone = reader.file->macros.emplace ( );

			gone.name_at = reader.line [ 1 ].at;
			gone.name_size = reader.line [ 1 ].size;
			gone.line = name.line;
			gone.removed = true;

		} else {

			source_report ( reader, problem_level::ERROR, name, "#undef needs a macro name" );

		}

	} else if ( token_is ( letters, name, "error" ) || token_is ( letters, name, "warning" ) ) {

		bool error = token_is ( letters, name, "error" );
		stock::writer message;

		message.add ( error ? "#error" : "#warning" );

		if ( reader.line.count ( ) >= 2 ) {

			const token& last = reader.line.back ( );

			message.add ( ": " ).add ( letters + reader.line [ 1 ].at, last.at + last.size - reader.line [ 1 ].at );

		}

		reader.report->add ( error ? problem_level::ERROR : problem_level::WARNING, reader.file->name.get ( ), reader.directive.line, reader.directive.column, message );

	}

}

void code::source_include_line ( source_reader& reader ) {

	const char* letters = reader.file->text ( );
	const token& name = reader.line [ 0 ];

	if ( reader.line.count ( ) < 2 ) {

		source_report ( reader, problem_level::ERROR, name, "#include needs a path" );

		return;

	}

	const token& first = reader.line [ 1 ];
	source_include made;

	made.line = reader.directive.line;
	made.column = reader.directive.column;

	if ( first.kind == token_kind::STRING ) {

		if ( !string_value ( letters + first.at, first.size, made.path ) ) {

			source_report ( reader, problem_level::ERROR, first, "the #include path cannot be read" );

			return;

		}

		reader.file->includes.push ( stock::move ( made ) );

		return;

	}

	if ( token_mark ( first, "<" ) ) {

		for ( int32_t i = 2; i < reader.line.count ( ); i++ ) {

			const token& close = reader.line [ i ];

			if ( token_mark ( close, ">" ) || token_mark ( close, ">>" ) ) {

				made.path = stock::text ( letters + first.at + 1, close.at - first.at - 1 );
				made.angled = true;
				reader.file->includes.push ( stock::move ( made ) );

				return;

			}

		}

		source_report ( reader, problem_level::ERROR, first, "the #include path has no closing >" );

		return;

	}

	source_report ( reader, problem_level::NOTE, first, "an #include through a macro is not followed" );

}

void code::source_define_line ( source_reader& reader ) {

	const token& name = reader.line [ 0 ];

	if ( reader.line.count ( ) < 2 || reader.line [ 1 ].kind != token_kind::NAME ) {

		source_report ( reader, problem_level::ERROR, name, "#define needs a macro name" );

		return;

	}

	const token& called = reader.line [ 1 ];
	source_macro& made = reader.file->macros.emplace ( );
	int32_t first = 2;

	made.name_at = called.at;
	made.name_size = called.size;
	made.line = called.line;

	if ( reader.line.count ( ) > 2 && token_mark ( reader.line [ 2 ], "(" ) && reader.line [ 2 ].at == called.at + called.size ) {

		made.function_like = true;
		first = 3;

		while ( first < reader.line.count ( ) && !token_mark ( reader.line [ first ], ")" ) )
			first++;

		if ( first >= reader.line.count ( ) )
			source_report ( reader, problem_level::ERROR, called, "the macro's parameter list is not closed" );

		first++;

	}

	made.first = reader.file->macro_tokens.count ( );

	for ( int32_t i = first; i < reader.line.count ( ); i++ )
		reader.file->macro_tokens.push ( reader.line [ i ] );

	made.count = reader.file->macro_tokens.count ( ) - made.first;

}

bool code::source_condition ( source_reader& reader, int32_t first ) {

	constant_names names;

	names.context = &reader;
	names.value = source_macro_value;
	names.defined = source_macro_defined;

	int32_t count = reader.line.count ( ) - first;
	constant_result result = constant_evaluate ( reader.file->text ( ), reader.line.data ( ) + first, count, &names, 0 );

	if ( result.state == constant_state::CONSTANT )
		return result.value.value != 0;

	const token& where = result.why_token >= 0 && result.why_token < count ? reader.line [ first + result.why_token ] : reader.line [ 0 ];
	stock::writer message;

	if ( result.state == constant_state::BROKEN ) {

		message.add ( "the #if condition cannot be read: " ).add ( result.why );
		reader.report->add ( problem_level::ERROR, reader.file->name.get ( ), where.line, where.column, message );

	} else {

		message.add ( "the #if condition is not a constant the reader knows, so its branch is skipped: " ).add ( result.why );
		reader.report->add ( problem_level::NOTE, reader.file->name.get ( ), where.line, where.column, message );

	}

	return false;

}

void code::source_report ( source_reader& reader, problem_level level, const token& at, const char* message ) {

	reader.report->add ( level, reader.file->name.get ( ), at.line, at.column, message );

}

const code::source_macro* code::source_find_macro ( const source_file& file, const char* name, int32_t size ) {

	const char* letters = file.text ( );

	for ( int32_t i = file.macros.count ( ) - 1; i >= 0; i-- ) {

		const source_macro& each = file.macros [ i ];

		if ( each.name_size == size && stock::bytes_equal ( letters + each.name_at, name, size ) )
			return &each;

	}

	return nullptr;

}

const code::known_macro* code::source_find_known ( const source_options& options, const char* name, int32_t size ) {

	for ( int32_t i = 0; i < options.known_count; i++ ) {

		const known_macro& each = options.known [ i ];

		if ( stock::length ( each.name ) == size && stock::bytes_equal ( each.name, name, size ) )
			return &each;

	}

	return nullptr;

}

code::constant_state code::source_macro_value ( void* context, const char* name, int32_t size, int32_t depth, constant& out ) {

	source_reader& reader = *static_cast < source_reader* > ( context );
	const source_macro* found = source_find_macro ( *reader.file, name, size );

	out = constant { };

	if ( found && !found->removed ) {

		if ( found->function_like )
			return constant_state::NOT_CONSTANT;

		if ( found->count == 0 )
			return constant_state::CONSTANT;

		constant_names names;

		names.context = context;
		names.value = source_macro_value;
		names.defined = source_macro_defined;

		constant_result result = constant_evaluate ( reader.file->text ( ), reader.file->macro_tokens.data ( ) + found->first, found->count, &names, depth );

		out = result.value;

		return result.state;

	}

	const known_macro* known = found ? nullptr : source_find_known ( *reader.options, name, size );

	if ( known )
		out.value = known->value;

	return constant_state::CONSTANT;

}

bool code::source_macro_defined ( void* context, const char* name, int32_t size ) {

	source_reader& reader = *static_cast < source_reader* > ( context );
	const source_macro* found = source_find_macro ( *reader.file, name, size );

	if ( found )
		return !found->removed;

	return source_find_known ( *reader.options, name, size ) != nullptr;

}