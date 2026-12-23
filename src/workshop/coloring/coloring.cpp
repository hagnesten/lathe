#include "workshop/coloring/coloring.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

void workshop::coloring_lines ( const stock::list < stock::text >& lines, const code_names* names, stock::list < code_line >& out ) {

	code_reading reading;

	coloring_read ( lines, names, reading );
	out.clear ( );
	out.resize ( lines.count ( ) );

	for ( const code_token& one : reading.tokens )
		if ( one.line >= 0 && one.line < out.count ( ) )
			coloring_add ( out [ one.line ], one.from, one.to, one.tone );

}

void workshop::coloring_read ( const stock::list < stock::text >& lines, const code_names* names, code_reading& reading ) {

	reading.lines = &lines;
	reading.names = names;
	coloring_lex ( lines, reading.tokens );
	coloring_directives ( reading );
	coloring_brackets ( reading );
	coloring_declare ( reading );
	coloring_classify ( reading );

}

void workshop::coloring_scan ( const stock::list < stock::text >& lines, code_names& into ) {

	code_reading reading;

	reading.lines = &lines;
	reading.names = &into;
	coloring_lex ( lines, reading.tokens );
	coloring_directives ( reading );
	coloring_brackets ( reading );
	coloring_declare ( reading );
	coloring_names_merge ( reading.file, into );

}

void workshop::coloring_split ( const char* letters, int64_t size, stock::list < stock::text >& out ) {

	int64_t from = 0;

	out.clear ( );

	for ( int64_t at = 0; at <= size; at++ ) {

		if ( at < size && letters [ at ] != '\n' )
			continue;

		int64_t end = at;

		if ( end > from && letters [ end - 1 ] == '\r' )
			end--;

		out.push ( stock::text ( letters + from, static_cast < int32_t > ( end - from ) ) );
		from = at + 1;

	}

}

void workshop::coloring_token ( stock::list < code_token >& out, int32_t row, int32_t from, int32_t to, code_token_kind kind, code_tone tone, bool directive ) {

	if ( to <= from )
		return;

	code_token made;

	made.line = row;
	made.from = from;
	made.to = to;
	made.kind = kind;
	made.tone = tone;
	made.directive = directive;
	made.settled = kind != code_token_kind::WORD;
	out.push ( made );

}

void workshop::coloring_lex ( const stock::list < stock::text >& lines, stock::list < code_token >& out ) {

	code_lexing state;

	out.clear ( );

	for ( int32_t row = 0; row < lines.count ( ); row++ )
		coloring_lex_line ( lines [ row ], row, state, out );

}

int32_t workshop::coloring_literal ( const char* letters, int32_t size, int32_t at, int32_t row, int32_t prefix, code_lexing& state, bool directive, stock::list < code_token >& out ) {

	char quote = letters [ at ];

	if ( quote == '"' && prefix < at && letters [ at - 1 ] == 'R' ) {

		int32_t open = at + 1;

		while ( open < size && open - at <= 17 && letters [ open ] != '(' && letters [ open ] != ' ' && letters [ open ] != '"' )
			open++;

		if ( open < size && letters [ open ] == '(' ) {

			state.raw_end = stock::writer ( ).letter ( ')' ).add ( letters + at + 1, open - at - 1 ).letter ( '"' ).take ( );
			coloring_token ( out, row, prefix, open + 1, code_token_kind::TEXT, code_tone::QUOTE, directive );

			return coloring_raw ( letters, size, open + 1, row, state, directive, out );

		}

	}

	coloring_token ( out, row, prefix, at + 1, code_token_kind::TEXT, code_tone::QUOTE, directive );

	int32_t i = at + 1;
	int32_t body = i;

	while ( i < size && letters [ i ] != quote ) {

		if ( letters [ i ] != '\\' || i + 1 >= size ) {

			i++;

			continue;

		}

		coloring_token ( out, row, body, i, code_token_kind::TEXT, code_tone::STRING, directive );

		int32_t end = i + coloring_escape_size ( letters + i, size - i );

		coloring_token ( out, row, i, end, code_token_kind::TEXT, code_tone::ESCAPE, directive );
		i = end;
		body = i;

	}

	coloring_token ( out, row, body, i, code_token_kind::TEXT, code_tone::STRING, directive );

	if ( i < size ) {

		coloring_token ( out, row, i, i + 1, code_token_kind::TEXT, code_tone::QUOTE, directive );

		return i + 1;

	}

	return size;

}

int32_t workshop::coloring_raw ( const char* letters, int32_t size, int32_t from, int32_t row, code_lexing& state, bool directive, stock::list < code_token >& out ) {

	int32_t close = stock::text ( letters + from, size - from ).find ( state.raw_end.get ( ) );

	if ( close < 0 ) {

		coloring_token ( out, row, from, size, code_token_kind::TEXT, code_tone::STRING, directive );
		state.in_raw = true;

		return size;

	}

	int32_t end = from + close + state.raw_end.size ( );

	coloring_token ( out, row, from, from + close, code_token_kind::TEXT, code_tone::STRING, directive );
	coloring_token ( out, row, from + close, end, code_token_kind::TEXT, code_tone::QUOTE, directive );

	return end;

}

int32_t workshop::coloring_escape_size ( const char* letters, int32_t size ) {

	char kind = letters [ 1 ];
	bool octal = kind >= '0' && kind <= '7';
	int32_t most = kind == 'x' ? size : kind == 'u' ? 6 : kind == 'U' ? 10 : octal ? 4 : 2;
	int32_t end = 2;

	while ( end < size && end < most && ( octal ? letters [ end ] >= '0' && letters [ end ] <= '7' : stock::scan_hex_digit ( letters [ end ] ) >= 0 ) )
		end++;

	return end;

}

int32_t workshop::coloring_resume ( const stock::text& line, int32_t row, code_lexing& state, stock::list < code_token >& out ) {

	if ( state.in_comment ) {

		int32_t end = line.find ( "*/" );

		state.in_comment = end < 0;
		end = end < 0 ? line.size ( ) : end + 2;
		coloring_token ( out, row, 0, end, code_token_kind::COMMENT, code_tone::COMMENT, state.in_directive );

		return end;

	}

	if ( !state.in_raw )
		return 0;

	int32_t end = line.find ( state.raw_end.get ( ) );

	coloring_token ( out, row, 0, end < 0 ? line.size ( ) : end, code_token_kind::TEXT, code_tone::STRING, false );

	if ( end < 0 )
		return line.size ( );

	coloring_token ( out, row, end, end + state.raw_end.size ( ), code_token_kind::TEXT, code_tone::QUOTE, false );
	state.in_raw = false;

	return end + state.raw_end.size ( );

}

int32_t workshop::coloring_number_size ( const char* letters, int32_t size ) {

	bool hex = size > 1 && letters [ 0 ] == '0' && ( letters [ 1 ] == 'x' || letters [ 1 ] == 'X' );

	for ( int32_t i = 0; i < size; i++ ) {

		char c = letters [ i ];
		char before = i > 0 ? letters [ i - 1 ] : ' ';
		bool power = hex ? before == 'p' || before == 'P' : before == 'e' || before == 'E';
		bool joined = c == '\'' && i + 1 < size && coloring_name_letter ( letters [ i + 1 ] );

		if ( !( coloring_name_letter ( c ) || c == '.' || joined || ( power && ( c == '+' || c == '-' ) ) ) )
			return i;

	}

	return size;

}

int32_t workshop::coloring_mark_size ( const char* letters, int32_t size ) {

	const char* marks [ 20 ] = { "...", "::", "->", "&&", "||", "==", "!=", "<=", ">=", "++", "--", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "##" };

	for ( const char* mark : marks ) {

		int32_t wide = mark [ 2 ] ? 3 : 2;

		if ( wide <= size && stock::bytes_compare ( mark, letters, wide ) == 0 )
			return wide;

	}

	return 1;

}

void workshop::coloring_lex_line ( const stock::text& line, int32_t row, code_lexing& state, stock::list < code_token >& out ) {

	const char* letters = line.get ( );
	int32_t size = line.size ( );
	int32_t at = coloring_resume ( line, row, state, out );

	if ( state.in_comment || state.in_raw )
		return;

	const char* includes [ 3 ] = { "include", "include_next", "import" };
	bool fresh = !state.in_directive && coloring_directive_starts ( letters + at, size - at );
	bool directive = state.in_directive || fresh;
	bool include = false;

	while ( at < size ) {

		char c = letters [ at ];
		char after = at + 1 < size ? letters [ at + 1 ] : '\0';
		int32_t start = at;

		if ( c == ' ' || c == '\t' || c == '\r' ) {

			at++;

		} else if ( c == '/' && ( after == '/' || after == '*' ) ) {

			at = coloring_comment ( line, row, at, state, directive, out );

		} else if ( include && c == '<' ) {

			while ( at < size && letters [ at ] != '>' )
				at++;

			at = at < size ? at + 1 : size;
			coloring_token ( out, row, start, at, code_token_kind::TEXT, code_tone::STRING, directive );

		} else if ( coloring_name_first ( c ) ) {

			while ( at < size && coloring_name_letter ( letters [ at ] ) )
				at++;

			if ( coloring_prefixes ( letters, size, start, at ) ) {

				at = coloring_literal ( letters, size, at, row, start, state, directive, out );

				continue;

			}

			coloring_token ( out, row, start, at, code_token_kind::WORD, code_tone::PLAIN, directive );
			include = include || ( fresh && coloring_listed ( includes, 3, letters + start, at - start ) );
			fresh = false;

		} else if ( stock::scan_digit ( c ) || ( c == '.' && stock::scan_digit ( after ) ) ) {

			at += coloring_number_size ( letters + at, size - at );
			coloring_token ( out, row, start, at, code_token_kind::NUMBER, code_tone::NUMBER, directive );

		} else if ( c == '"' || c == '\'' ) {

			at = coloring_literal ( letters, size, at, row, at, state, directive, out );

		} else {

			at += coloring_mark_size ( letters + at, size - at );
			coloring_token ( out, row, start, at, code_token_kind::MARK, code_tone::OPERATOR, directive );

		}

	}

	int32_t last = size - 1;

	while ( last >= 0 && ( letters [ last ] == ' ' || letters [ last ] == '\t' || letters [ last ] == '\r' ) )
		last--;

	state.in_directive = directive && last >= 0 && letters [ last ] == '\\' && !state.in_comment;

}

bool workshop::coloring_directive_starts ( const char* letters, int32_t size ) {

	int32_t first = 0;

	while ( first < size && ( letters [ first ] == ' ' || letters [ first ] == '\t' ) )
		first++;

	return first < size && letters [ first ] == '#';

}

bool workshop::coloring_prefixes ( const char* letters, int32_t size, int32_t from, int32_t quote ) {

	const char* prefixes [ 9 ] = { "L", "u", "U", "u8", "R", "LR", "uR", "UR", "u8R" };

	if ( quote >= size || ( letters [ quote ] != '"' && letters [ quote ] != '\'' ) )
		return false;

	return coloring_listed ( prefixes, 9, letters + from, quote - from ) && !( letters [ quote ] == '\'' && letters [ quote - 1 ] == 'R' );

}

int32_t workshop::coloring_comment ( const stock::text& line, int32_t row, int32_t at, code_lexing& state, bool directive, stock::list < code_token >& out ) {

	int32_t end = line.size ( );

	if ( line [ at + 1 ] == '*' ) {

		int32_t close = line.find ( "*/", at + 2 );

		state.in_comment = close < 0;
		end = close < 0 ? end : close + 2;

	}

	coloring_token ( out, row, at, end, code_token_kind::COMMENT, code_tone::COMMENT, directive );

	return end;

}

stock::text workshop::coloring_text ( const code_reading& reading, int32_t at ) {

	if ( at < 0 || at >= reading.tokens.count ( ) )
		return stock::text ( );

	const code_token& one = reading.tokens [ at ];

	return stock::text ( ( *reading.lines ) [ one.line ].get ( ) + one.from, one.to - one.from );

}

bool workshop::coloring_is ( const code_reading& reading, int32_t at, const char* word ) {

	if ( at < 0 || at >= reading.tokens.count ( ) )
		return false;

	const code_token& one = reading.tokens [ at ];
	int32_t size = one.to - one.from;

	return stock::length ( word ) == size && stock::bytes_compare ( ( *reading.lines ) [ one.line ].get ( ) + one.from, word, size ) == 0;

}

bool workshop::coloring_mark ( const code_reading& reading, int32_t at, const char* mark ) {

	return at >= 0 && at < reading.tokens.count ( ) && reading.tokens [ at ].kind == code_token_kind::MARK && coloring_is ( reading, at, mark );

}

int32_t workshop::coloring_next ( const code_reading& reading, int32_t at ) {

	for ( int32_t i = at + 1; i < reading.tokens.count ( ); i++ ) {

		const code_token& one = reading.tokens [ i ];

		if ( one.kind != code_token_kind::COMMENT && !one.directive && !one.excluded )
			return i;

	}

	return -1;

}

int32_t workshop::coloring_previous ( const code_reading& reading, int32_t at ) {

	for ( int32_t i = at - 1; i >= 0; i-- ) {

		const code_token& one = reading.tokens [ i ];

		if ( one.kind != code_token_kind::COMMENT && !one.directive && !one.excluded )
			return i;

	}

	return -1;

}

uint32_t workshop::coloring_kind_of ( const code_reading& reading, const stock::text& name ) {

	uint32_t kind = 0;
	const uint32_t* own = reading.file.kinds.find ( name );

	if ( own )
		kind |= *own;

	if ( reading.names ) {

		const uint32_t* known = reading.names->kinds.find ( name );

		if ( known )
			kind |= *known;

	}

	return kind;

}

void workshop::coloring_name ( code_names& into, const stock::text& name, uint32_t kind ) {

	if ( name.empty ( ) )
		return;

	into.kinds.at_or_add ( name ) |= kind;

}

void workshop::coloring_names_merge ( const code_names& from, code_names& into ) {

	for ( int32_t i = 0; i < from.kinds.keys.count ( ); i++ )
		coloring_name ( into, from.kinds.keys [ i ], from.kinds.values [ i ] );

}

void workshop::coloring_names_platform ( code_names& out ) {

	const char* macros [ 9 ] = { "_WIN32", "_WIN64", "_M_X64", "_M_AMD64", "__x86_64__", "_MSC_VER", "__clang__", "__cplusplus", "_DEBUG" };
	const char* types [ 14 ] = { "int8_t", "int16_t", "int32_t", "int64_t", "uint8_t", "uint16_t", "uint32_t", "uint64_t", "size_t", "ptrdiff_t", "intptr_t", "uintptr_t", "nullptr_t", "max_align_t" };

	for ( const char* one : macros )
		coloring_name ( out, stock::text ( one ), COLORING_NAME_MACRO );

	for ( const char* one : types )
		coloring_name ( out, stock::text ( one ), COLORING_NAME_TYPE );

}

bool workshop::coloring_condition_primary ( code_condition& state, bool& value ) {

	if ( state.at >= state.end )
		return false;

	const code_token& one = ( *state.tokens ) [ state.at ];
	stock::text word = coloring_condition_text ( state, state.at );

	if ( one.kind == code_token_kind::COMMENT ) {

		state.at++;

		return coloring_condition_primary ( state, value );

	}

	if ( one.kind == code_token_kind::MARK && word == "(" ) {

		state.at++;

		if ( !coloring_condition_or ( state, value ) || state.at >= state.end || !( coloring_condition_text ( state, state.at ) == ")" ) )
			return false;

		state.at++;

		return true;

	}

	if ( one.kind == code_token_kind::NUMBER ) {

		value = false;

		for ( int32_t i = one.from; i < one.to; i++ ) {

			char d = ( *state.lines ) [ one.line ] [ i ];

			if ( d >= '1' && d <= '9' )
				value = true;

			if ( d == 'x' || d == 'X' || d == 'u' || d == 'U' || d == 'l' || d == 'L' )
				break;

		}

		state.at++;

		return true;

	}

	if ( one.kind != code_token_kind::WORD )
		return false;

	if ( word == "defined" )
		return coloring_condition_defined ( state, value );

	if ( word == "true" || word == "false" ) {

		value = word == "true";
		state.at++;

		return true;

	}

	value = coloring_condition_macro ( state, word );
	state.unknown = state.unknown || value;
	state.at++;

	return true;

}

bool workshop::coloring_condition_defined ( code_condition& state, bool& value ) {

	state.at++;

	bool wrapped = state.at < state.end && ( *state.tokens ) [ state.at ].kind == code_token_kind::MARK && coloring_condition_text ( state, state.at ) == "(";

	if ( wrapped )
		state.at++;

	if ( state.at >= state.end || ( *state.tokens ) [ state.at ].kind != code_token_kind::WORD )
		return false;

	value = coloring_condition_macro ( state, coloring_condition_text ( state, state.at ) );
	state.at++;

	if ( !wrapped )
		return true;

	if ( state.at >= state.end )
		return false;

	state.at++;

	return true;

}

bool workshop::coloring_condition_macro ( const code_condition& state, const stock::text& name ) {

	const uint32_t* own = state.file->kinds.find ( name );
	const uint32_t* known = state.names ? state.names->kinds.find ( name ) : nullptr;

	return ( ( ( own ? *own : 0u ) | ( known ? *known : 0u ) ) & COLORING_NAME_MACRO ) != 0;

}

stock::text workshop::coloring_condition_text ( const code_condition& state, int32_t at ) {

	const code_token& one = ( *state.tokens ) [ at ];

	return stock::text ( ( *state.lines ) [ one.line ].get ( ) + one.from, one.to - one.from );

}

bool workshop::coloring_condition_unary ( code_condition& state, bool& value ) {

	if ( state.at < state.end ) {

		const code_token& one = ( *state.tokens ) [ state.at ];

		if ( one.kind == code_token_kind::MARK && one.to - one.from == 1 && ( *state.lines ) [ one.line ] [ one.from ] == '!' ) {

			state.at++;

			if ( !coloring_condition_unary ( state, value ) )
				return false;

			value = !value;

			return true;

		}

	}

	return coloring_condition_primary ( state, value );

}

bool workshop::coloring_condition_and ( code_condition& state, bool& value ) {

	if ( !coloring_condition_unary ( state, value ) )
		return false;

	while ( state.at < state.end ) {

		const code_token& one = ( *state.tokens ) [ state.at ];

		if ( !( one.kind == code_token_kind::MARK && stock::text ( ( *state.lines ) [ one.line ].get ( ) + one.from, one.to - one.from ) == "&&" ) )
			break;

		bool right = false;

		state.at++;

		if ( !coloring_condition_unary ( state, right ) )
			return false;

		value = value && right;

	}

	return true;

}

bool workshop::coloring_condition_or ( code_condition& state, bool& value ) {

	if ( !coloring_condition_and ( state, value ) )
		return false;

	while ( state.at < state.end ) {

		const code_token& one = ( *state.tokens ) [ state.at ];

		if ( !( one.kind == code_token_kind::MARK && stock::text ( ( *state.lines ) [ one.line ].get ( ) + one.from, one.to - one.from ) == "||" ) )
			break;

		bool right = false;

		state.at++;

		if ( !coloring_condition_and ( state, right ) )
			return false;

		value = value || right;

	}

	return true;

}

bool workshop::coloring_condition_value ( code_condition& state, bool& value ) {

	value = true;

	bool fine = coloring_condition_or ( state, value );

	while ( state.at < state.end && ( *state.tokens ) [ state.at ].kind == code_token_kind::COMMENT )
		state.at++;

	if ( !fine || state.at != state.end || state.unknown ) {

		value = true;

		return false;

	}

	return true;

}

void workshop::coloring_branches ( code_reading& reading, int32_t name, int32_t end, stock::list < code_branch >& branches ) {

	stock::text word = coloring_text ( reading, name );
	code_condition state;
	bool value = true;

	state.lines = reading.lines;
	state.tokens = &reading.tokens;
	state.names = reading.names;
	state.file = &reading.file;
	state.at = name + 1;
	state.end = end;

	if ( word == "if" || word == "ifdef" || word == "ifndef" ) {

		code_branch made;

		if ( word == "if" )
			coloring_condition_value ( state, value );
		else if ( name + 1 < end && reading.tokens [ name + 1 ].kind == code_token_kind::WORD )
			value = ( ( coloring_kind_of ( reading, coloring_text ( reading, name + 1 ) ) & COLORING_NAME_MACRO ) != 0 ) == ( word == "ifdef" );

		made.parent = branches.empty ( ) || branches.back ( ).active;
		made.active = made.parent && value;
		made.taken = value;
		branches.push ( made );

		return;

	}

	if ( branches.empty ( ) )
		return;

	code_branch& last = branches.back ( );

	if ( word == "elif" && last.taken ) {

		last.active = false;

	} else if ( word == "elif" ) {

		coloring_condition_value ( state, value );
		last.active = last.parent && value;
		last.taken = value;

	} else if ( word == "else" ) {

		last.active = last.parent && !last.taken;
		last.taken = true;

	} else if ( word == "endif" ) {

		branches.pop ( );

	}

}

workshop::code_tone workshop::coloring_directive_word ( const code_reading& reading, const stock::text& directive, int32_t at, bool first ) {

	stock::text text = coloring_text ( reading, at );
	uint32_t kind = coloring_kind_of ( reading, text );
	bool defining = directive == "define";

	if ( directive == "pragma" || text == "defined" || text == "__has_include" )
		return code_tone::DIRECTIVE;

	if ( ( first && ( defining || directive == "undef" ) ) || ( kind & COLORING_NAME_MACRO ) )
		return code_tone::MACRO;

	if ( coloring_control ( text.get ( ), text.size ( ) ) )
		return code_tone::CONTROL;

	if ( coloring_keyword ( text.get ( ), text.size ( ) ) )
		return code_tone::KEYWORD;

	if ( defining && ( kind & COLORING_NAME_ENUM ) )
		return code_tone::ENUM;

	if ( defining && ( kind & COLORING_NAME_TYPE ) )
		return code_tone::TYPE;

	return defining && ( kind & COLORING_NAME_FUNCTION ) ? code_tone::FUNCTION : code_tone::PLAIN;

}

void workshop::coloring_directives ( code_reading& reading ) {

	stock::list < code_token >& tokens = reading.tokens;
	stock::list < code_branch > branches;

	for ( int32_t i = 0; i + 2 < tokens.count ( ); i++ ) {

		bool starts = tokens [ i ].directive && tokens [ i ].kind == code_token_kind::MARK && coloring_is ( reading, i, "#" ) && ( i == 0 || tokens [ i - 1 ].line != tokens [ i ].line || !tokens [ i - 1 ].directive );

		if ( starts && coloring_is ( reading, i + 1, "define" ) && tokens [ i + 2 ].kind == code_token_kind::WORD && tokens [ i + 2 ].directive )
			coloring_name ( reading.file, coloring_text ( reading, i + 2 ), COLORING_NAME_MACRO );

	}

	int32_t i = 0;

	while ( i < tokens.count ( ) ) {

		if ( !tokens [ i ].directive ) {

			if ( !branches.empty ( ) && !branches.back ( ).active ) {

				coloring_settle ( tokens [ i ], code_tone::EXCLUDED );
				tokens [ i ].excluded = true;

			}

			i++;

			continue;

		}

		int32_t start = i;

		i++;

		while ( i < tokens.count ( ) && tokens [ i ].directive && !( tokens [ i ].kind == code_token_kind::MARK && coloring_is ( reading, i, "#" ) && tokens [ i - 1 ].line != tokens [ i ].line ) )
			i++;

		if ( tokens [ start ].kind != code_token_kind::MARK || !coloring_is ( reading, start, "#" ) )
			continue;

		int32_t name = start + 1;

		while ( name < i && tokens [ name ].kind == code_token_kind::COMMENT )
			name++;

		coloring_settle ( tokens [ start ], code_tone::DIRECTIVE );

		if ( name >= i || tokens [ name ].kind != code_token_kind::WORD )
			continue;

		coloring_settle ( tokens [ name ], code_tone::DIRECTIVE );
		coloring_branches ( reading, name, i, branches );

		stock::text word = coloring_text ( reading, name );

		for ( int32_t k = name + 1; k < i; k++ )
			if ( tokens [ k ].kind == code_token_kind::WORD )
				coloring_settle ( tokens [ k ], coloring_directive_word ( reading, word, k, k == name + 1 ) );

	}

}

void workshop::coloring_brackets ( code_reading& reading ) {

	stock::list < code_token >& tokens = reading.tokens;
	stock::list < int32_t > open;
	stock::list < int32_t > kinds;

	for ( int32_t i = 0; i < tokens.count ( ); i++ ) {

		code_token& one = tokens [ i ];

		if ( one.kind != code_token_kind::MARK || one.directive || one.excluded || one.to - one.from != 1 )
			continue;

		char c = ( *reading.lines ) [ one.line ] [ one.from ];

		if ( c == '(' || c == '[' || c == '{' ) {

			open.push ( i );

			continue;

		}

		char wanted = c == ')' ? '(' : c == ']' ? '[' : c == '}' ? '{' : 0;

		if ( !wanted )
			continue;

		int32_t found = open.count ( ) - 1;

		while ( found >= 0 && found >= open.count ( ) - 4 ) {

			const code_token& start = tokens [ open [ found ] ];

			if ( ( *reading.lines ) [ start.line ] [ start.from ] == wanted )
				break;

			found--;

		}

		if ( found < 0 || found < open.count ( ) - 4 )
			continue;

		tokens [ open [ found ] ].mate = i;
		one.mate = open [ found ];
		open.resize ( found );

	}

	for ( int32_t i = 0; i < tokens.count ( ); i++ ) {

		code_token& one = tokens [ i ];

		if ( one.kind != code_token_kind::MARK || one.directive || one.excluded || one.mate < 0 )
			continue;

		if ( coloring_is ( reading, i, "}" ) ) {

			if ( !kinds.empty ( ) )
				kinds.pop ( );

			continue;

		}

		if ( !coloring_is ( reading, i, "{" ) )
			continue;

		int32_t kind = !kinds.empty ( ) && kinds.back ( ) == COLORING_SCOPE_LIST ? COLORING_SCOPE_LIST : coloring_scope_of ( reading, i );

		one.scope = kind;
		tokens [ one.mate ].scope = kind;
		kinds.push ( kind );

	}

}

int32_t workshop::coloring_signature ( const code_reading& reading, int32_t brace ) {

	const char* qualifiers [ 6 ] = { "const", "noexcept", "override", "final", "mutable", "volatile" };
	int32_t p = coloring_previous ( reading, brace );

	while ( p >= 0 ) {

		int32_t mate = coloring_mark ( reading, p, ")" ) ? reading.tokens [ p ].mate : -1;
		int32_t named = mate >= 0 ? coloring_previous ( reading, mate ) : -1;

		if ( coloring_word_of ( reading, p, qualifiers, 6 ) || coloring_mark ( reading, p, "&" ) || coloring_mark ( reading, p, "&&" ) )
			p = coloring_previous ( reading, p );
		else if ( named >= 0 && coloring_is ( reading, named, "noexcept" ) )
			p = coloring_previous ( reading, named );
		else
			break;

	}

	p = coloring_before_result ( reading, p );

	if ( p < 0 )
		return -1;

	if ( coloring_mark ( reading, p, "]" ) )
		return p;

	if ( !coloring_mark ( reading, p, ")" ) || reading.tokens [ p ].mate < 0 )
		return -1;

	int32_t open = reading.tokens [ p ].mate;
	int32_t q = coloring_previous ( reading, open );

	if ( q < 0 )
		return -1;

	if ( coloring_mark ( reading, q, "]" ) || coloring_mark ( reading, q, ">" ) )
		return open;

	if ( reading.tokens [ q ].kind == code_token_kind::WORD ) {

		const char* refused [ 11 ] = { "sizeof", "alignof", "decltype", "noexcept", "return", "typeid", "static_assert", "alignas", "__declspec", "__attribute__", "requires" };
		stock::text text = coloring_text ( reading, q );

		if ( coloring_control ( text.get ( ), text.size ( ) ) || coloring_listed ( refused, 11, text.get ( ), text.size ( ) ) )
			return -1;

		return open;

	}

	if ( reading.tokens [ q ].kind == code_token_kind::MARK && coloring_is ( reading, coloring_previous ( reading, q ), "operator" ) )
		return open;

	return -1;

}

int32_t workshop::coloring_before_result ( const code_reading& reading, int32_t at ) {

	if ( coloring_mark ( reading, at, ")" ) || coloring_mark ( reading, at, "]" ) )
		return at;

	int32_t back = at;

	for ( int32_t steps = 0; back >= 0 && steps < COLORING_RESULT_TOKENS; steps++ ) {

		if ( coloring_mark ( reading, back, "->" ) ) {

			int32_t before = coloring_previous ( reading, back );

			return coloring_mark ( reading, before, ")" ) ? before : at;

		}

		if ( coloring_mark ( reading, back, ";" ) || coloring_mark ( reading, back, "{" ) || coloring_mark ( reading, back, "}" ) || coloring_mark ( reading, back, "(" ) )
			return at;

		back = coloring_previous ( reading, back );

	}

	return at;

}

bool workshop::coloring_word_of ( const code_reading& reading, int32_t at, const char* const* words, int32_t count ) {

	if ( at < 0 || reading.tokens [ at ].kind != code_token_kind::WORD )
		return false;

	stock::text text = coloring_text ( reading, at );

	return coloring_listed ( words, count, text.get ( ), text.size ( ) );

}

int32_t workshop::coloring_scope_of ( code_reading& reading, int32_t brace ) {

	int32_t p = coloring_previous ( reading, brace );

	if ( p < 0 )
		return COLORING_SCOPE_BLOCK;

	if ( coloring_mark ( reading, p, "=" ) || coloring_mark ( reading, p, "," ) || coloring_mark ( reading, p, "(" ) || coloring_mark ( reading, p, "[" ) || coloring_mark ( reading, p, "?" ) || coloring_is ( reading, p, "return" ) )
		return COLORING_SCOPE_LIST;

	if ( coloring_signature ( reading, brace ) >= 0 )
		return COLORING_SCOPE_FUNCTION;

	bool space = false;
	bool type = false;
	bool listed = false;
	int32_t back = p;

	for ( int32_t steps = 0; back >= 0 && steps < COLORING_LOOK_BACK; steps++ ) {

		const code_token& one = reading.tokens [ back ];

		if ( one.kind == code_token_kind::MARK && ( coloring_is ( reading, back, ";" ) || coloring_is ( reading, back, "{" ) || coloring_is ( reading, back, "}" ) ) )
			break;

		if ( one.kind == code_token_kind::MARK && ( coloring_is ( reading, back, ")" ) || coloring_is ( reading, back, "]" ) ) && one.mate >= 0 ) {

			back = coloring_previous ( reading, one.mate );

			continue;

		}

		if ( one.kind == code_token_kind::WORD ) {

			if ( coloring_is ( reading, back, "namespace" ) || coloring_is ( reading, back, "extern" ) )
				space = true;
			else if ( coloring_is ( reading, back, "enum" ) )
				listed = true;
			else if ( coloring_is ( reading, back, "struct" ) || coloring_is ( reading, back, "class" ) || coloring_is ( reading, back, "union" ) )
				type = true;

		}

		back = coloring_previous ( reading, back );

	}

	if ( listed )
		return COLORING_SCOPE_ENUM;

	if ( type )
		return COLORING_SCOPE_TYPE;

	if ( space )
		return COLORING_SCOPE_SPACE;

	return COLORING_SCOPE_BLOCK;

}

void workshop::coloring_params ( code_reading& reading, int32_t open ) {

	stock::list < code_token >& tokens = reading.tokens;
	int32_t close = tokens [ open ].mate;
	int32_t start = open + 1;

	if ( close < 0 )
		return;

	while ( start < close ) {

		int32_t depth = 0;
		int32_t angle = 0;
		int32_t end = start;
		int32_t cut = -1;

		for ( ; end < close; end++ ) {

			const code_token& one = tokens [ end ];

			if ( one.kind != code_token_kind::MARK || one.directive || one.excluded )
				continue;

			stock::text mark = coloring_text ( reading, end );

			if ( mark == "(" || mark == "[" || mark == "{" )
				depth++;
			else if ( mark == ")" || mark == "]" || mark == "}" )
				depth--;
			else if ( mark == "<" && depth == 0 )
				angle++;
			else if ( mark == ">" && depth == 0 && angle > 0 )
				angle--;

			if ( depth == 0 && angle == 0 && mark == "," )
				break;

			if ( cut < 0 && ( ( depth == 0 && angle == 0 && mark == "=" ) || ( depth == 1 && mark == "[" ) ) )
				cut = end;

		}

		int32_t last = ( cut >= 0 ? cut : end ) - 1;
		int32_t named = -1;

		for ( int32_t k = start; k + 3 <= last; k++ )
			if ( coloring_mark ( reading, k, "(" ) && ( coloring_mark ( reading, k + 1, "*" ) || coloring_mark ( reading, k + 1, "&" ) ) && tokens [ k + 2 ].kind == code_token_kind::WORD && coloring_mark ( reading, k + 3, ")" ) )
				named = k + 2;

		while ( named < 0 && last >= start && ( tokens [ last ].kind == code_token_kind::COMMENT || tokens [ last ].directive ) )
			last--;

		if ( named < 0 && last > start && tokens [ last ].kind == code_token_kind::WORD ) {

			stock::text text = coloring_text ( reading, last );
			uint32_t kind = coloring_kind_of ( reading, text );

			if ( !coloring_keyword ( text.get ( ), text.size ( ) ) && !( kind & ( COLORING_NAME_TYPE | COLORING_NAME_ENUM | COLORING_NAME_MACRO ) ) && !coloring_mark ( reading, coloring_previous ( reading, last ), "::" ) )
				named = last;

		}

		if ( named >= 0 )
			coloring_settle ( tokens [ named ], code_tone::PARAMETER );

		start = end + 1;

	}

}

int32_t workshop::coloring_local ( const stock::list < code_local >& locals, const stock::text& name ) {

	for ( int32_t i = locals.count ( ) - 1; i >= 0; i-- )
		if ( locals [ i ].name == name )
			return i;

	return -1;

}

int32_t workshop::coloring_type_before ( const code_reading& reading, int32_t at, const stock::list < code_local >* locals ) {

	const char* skipped [ 6 ] = { "const", "volatile", "constexpr", "static", "inline", "extern" };
	int32_t p = coloring_previous ( reading, at );

	while ( coloring_mark ( reading, p, "*" ) || coloring_mark ( reading, p, "&" ) || coloring_mark ( reading, p, "&&" ) || coloring_mark ( reading, p, "..." ) || coloring_word_of ( reading, p, skipped, 6 ) )
		p = coloring_previous ( reading, p );

	if ( p < 0 )
		return 0;

	if ( coloring_mark ( reading, p, ">" ) )
		return coloring_template_before ( reading, p ) ? 2 : 0;

	if ( reading.tokens [ p ].kind != code_token_kind::WORD )
		return 0;

	stock::text text = coloring_text ( reading, p );

	if ( coloring_type_keyword ( text.get ( ), text.size ( ) ) )
		return 2;

	if ( coloring_keyword ( text.get ( ), text.size ( ) ) || coloring_control ( text.get ( ), text.size ( ) ) )
		return 0;

	if ( locals && coloring_local ( *locals, text ) >= 0 )
		return 0;

	if ( reading.tokens [ p ].settled && reading.tokens [ p ].tone != code_tone::TYPE && reading.tokens [ p ].tone != code_tone::ENUM )
		return 0;

	int32_t before = coloring_previous ( reading, p );

	if ( coloring_mark ( reading, before, "." ) || coloring_mark ( reading, before, "->" ) )
		return 0;

	uint32_t kind = coloring_kind_of ( reading, text );

	if ( kind & ( COLORING_NAME_TYPE | COLORING_NAME_ENUM ) )
		return 2;

	if ( kind & ( COLORING_NAME_MACRO | COLORING_NAME_FUNCTION | COLORING_NAME_SPACE | COLORING_NAME_VALUE | COLORING_NAME_GLOBAL ) )
		return 0;

	return 1;

}

bool workshop::coloring_template_before ( const code_reading& reading, int32_t close ) {

	const char* ends [ 7 ] = { ";", "{", "}", "(", ")", "&&", "||" };
	int32_t depth = 0;

	for ( int32_t back = close, steps = 0; back >= 0 && steps < COLORING_LOOK_BACK; back = coloring_previous ( reading, back ), steps++ ) {

		if ( coloring_mark ( reading, back, ">" ) )
			depth++;

		if ( coloring_mark ( reading, back, "<" ) && --depth == 0 ) {

			int32_t named = coloring_previous ( reading, back );

			return named >= 0 && reading.tokens [ named ].kind == code_token_kind::WORD;

		}

		for ( const char* end : ends )
			if ( coloring_mark ( reading, back, end ) )
				return false;

	}

	return false;

}

bool workshop::coloring_declarator ( const code_reading& reading, int32_t at, int32_t strength ) {

	int32_t n = coloring_next ( reading, at );

	if ( n < 0 || reading.tokens [ n ].kind != code_token_kind::MARK )
		return false;

	stock::text mark = coloring_text ( reading, n );

	if ( mark == "=" || mark == ";" || mark == "," || mark == "[" || mark == "{" || mark == ")" || mark == ":" )
		return true;

	return mark == "(" && strength >= 2;

}

bool workshop::coloring_template_after ( const code_reading& reading, int32_t at ) {

	int32_t n = coloring_next ( reading, at );

	if ( !coloring_mark ( reading, n, "<" ) )
		return false;

	int32_t depth = 1;
	int32_t parens = 0;

	for ( int32_t k = coloring_next ( reading, n ), steps = 0; k >= 0 && steps < COLORING_LOOK_BACK; k = coloring_next ( reading, k ), steps++ ) {

		if ( reading.tokens [ k ].kind != code_token_kind::MARK )
			continue;

		stock::text mark = coloring_text ( reading, k );

		if ( mark == ";" || mark == "{" || mark == "}" || mark == "&&" || mark == "||" || mark == "?" )
			return false;

		if ( mark == "(" ) {

			parens++;

		} else if ( mark == ")" ) {

			if ( --parens < 0 )
				return false;

		} else if ( mark == "<" && parens == 0 ) {

			depth++;

		} else if ( mark == ">" && parens == 0 && --depth == 0 ) {

			int32_t after = coloring_next ( reading, k );

			if ( after < 0 )
				return false;

			if ( reading.tokens [ after ].kind == code_token_kind::WORD )
				return true;

			stock::text follow = coloring_text ( reading, after );

			return reading.tokens [ after ].kind == code_token_kind::MARK && ( follow == "&" || follow == "*" || follow == "&&" || follow == "::" || follow == "(" || follow == ">" || follow == "," || follow == ")" || follow == "..." || follow == "{" );

		}

	}

	return false;

}

int32_t workshop::coloring_typedef ( const code_reading& reading, int32_t from ) {

	int32_t named = -1;
	int32_t depth = 0;

	for ( int32_t k = from; k >= 0; k = coloring_next ( reading, k ) ) {

		if ( reading.tokens [ k ].kind == code_token_kind::MARK ) {

			if ( coloring_is ( reading, k, "(" ) || coloring_is ( reading, k, "[" ) )
				depth++;
			else if ( coloring_is ( reading, k, ")" ) || coloring_is ( reading, k, "]" ) )
				depth--;
			else if ( coloring_is ( reading, k, ";" ) && depth <= 0 )
				break;

			continue;

		}

		if ( reading.tokens [ k ].kind != code_token_kind::WORD )
			continue;

		if ( depth == 1 && coloring_mark ( reading, coloring_previous ( reading, k ), "*" ) )
			return k;

		if ( depth == 0 )
			named = k;

	}

	return named;

}

bool workshop::coloring_declare_kind ( code_reading& reading, int32_t at ) {

	stock::text text = coloring_text ( reading, at );
	int32_t next = coloring_next ( reading, at );
	int32_t previous = coloring_previous ( reading, at );
	bool named = next >= 0 && reading.tokens [ next ].kind == code_token_kind::WORD;

	if ( ( text == "struct" || text == "class" || text == "union" ) && !coloring_is ( reading, previous, "enum" ) ) {

		stock::text name = coloring_text ( reading, next );

		if ( named && !coloring_keyword ( name.get ( ), name.size ( ) ) )
			coloring_declare_as ( reading, next, COLORING_NAME_TYPE, code_tone::TYPE );

		return true;

	}

	if ( text == "enum" ) {

		if ( coloring_is ( reading, next, "class" ) || coloring_is ( reading, next, "struct" ) )
			next = coloring_next ( reading, next );

		if ( next >= 0 && reading.tokens [ next ].kind == code_token_kind::WORD )
			coloring_declare_as ( reading, next, COLORING_NAME_ENUM, code_tone::ENUM );

		return true;

	}

	if ( text == "namespace" ) {

		while ( next >= 0 && reading.tokens [ next ].kind == code_token_kind::WORD ) {

			coloring_declare_as ( reading, next, COLORING_NAME_SPACE, code_tone::NAMESPACE );
			next = coloring_next ( reading, next );

			if ( !coloring_mark ( reading, next, "::" ) )
				break;

			next = coloring_next ( reading, next );

		}

		return true;

	}

	if ( text == "typedef" ) {

		next = coloring_typedef ( reading, next );

		if ( next >= 0 )
			coloring_declare_as ( reading, next, COLORING_NAME_TYPE, code_tone::TYPE );

		return true;

	}

	bool parameter = text == "typename" && ( coloring_mark ( reading, previous, "<" ) || coloring_mark ( reading, previous, "," ) ) && !coloring_mark ( reading, coloring_next ( reading, next ), "::" );
	bool alias = text == "using" && coloring_mark ( reading, coloring_next ( reading, next ), "=" );

	if ( !named || !( parameter || alias ) )
		return false;

	coloring_declare_as ( reading, next, COLORING_NAME_TYPE, code_tone::TYPE );

	return true;

}

void workshop::coloring_declare_name ( code_reading& reading, int32_t at, int32_t frame ) {

	stock::text text = coloring_text ( reading, at );
	int32_t next = coloring_next ( reading, at );
	int32_t previous = coloring_previous ( reading, at );

	if ( frame == COLORING_SCOPE_ENUM ) {

		if ( coloring_mark ( reading, previous, "{" ) || coloring_mark ( reading, previous, "," ) )
			coloring_declare_as ( reading, at, COLORING_NAME_VALUE, code_tone::ENUM );

		return;

	}

	if ( frame != COLORING_SCOPE_FILE && frame != COLORING_SCOPE_SPACE && frame != COLORING_SCOPE_TYPE )
		return;

	if ( reading.tokens [ at ].settled || coloring_keyword ( text.get ( ), text.size ( ) ) || coloring_control ( text.get ( ), text.size ( ) ) || ( coloring_kind_of ( reading, text ) & COLORING_NAME_MACRO ) )
		return;

	int32_t strength = coloring_type_before ( reading, at, nullptr );

	if ( coloring_mark ( reading, next, "(" ) ) {

		const char* follows [ 11 ] = { ";", "{", "const", "noexcept", "override", "final", "=", "->", ":", "&", "&&" };
		int32_t close = reading.tokens [ next ].mate;

		if ( close < 0 || !( strength > 0 || coloring_mark ( reading, previous, "::" ) || coloring_mark ( reading, previous, "~" ) ) )
			return;

		int32_t after = coloring_next ( reading, close );
		stock::text follow = coloring_text ( reading, after );

		coloring_name ( reading.file, text, COLORING_NAME_FUNCTION );

		if ( after < 0 || coloring_listed ( follows, 11, follow.get ( ), follow.size ( ) ) )
			coloring_params ( reading, next );

		return;

	}

	if ( strength > 0 && coloring_declarator ( reading, at, strength ) )
		coloring_declare_as ( reading, at, frame == COLORING_SCOPE_TYPE ? COLORING_NAME_FIELD : COLORING_NAME_GLOBAL, frame == COLORING_SCOPE_TYPE ? code_tone::FIELD : code_tone::GLOBAL );

}

void workshop::coloring_declare_as ( code_reading& reading, int32_t at, uint32_t kind, code_tone tone ) {

	coloring_name ( reading.file, coloring_text ( reading, at ), kind );
	coloring_settle ( reading.tokens [ at ], tone );

}

void workshop::coloring_settle ( code_token& token, code_tone tone ) {

	token.tone = tone;
	token.settled = true;

}

void workshop::coloring_declare ( code_reading& reading ) {

	stock::list < int32_t > frames;

	frames.push ( COLORING_SCOPE_FILE );

	for ( int32_t i = 0; i < reading.tokens.count ( ); i++ ) {

		const code_token& one = reading.tokens [ i ];

		if ( one.directive || one.excluded )
			continue;

		if ( one.kind == code_token_kind::WORD && !coloring_declare_kind ( reading, i ) )
			coloring_declare_name ( reading, i, frames.back ( ) );

		if ( coloring_mark ( reading, i, "{" ) ) {

			frames.push ( one.scope >= 0 ? one.scope : COLORING_SCOPE_BLOCK );

			int32_t signature = one.scope == COLORING_SCOPE_FUNCTION ? coloring_signature ( reading, i ) : -1;

			if ( coloring_mark ( reading, signature, "(" ) )
				coloring_params ( reading, signature );

		} else if ( coloring_mark ( reading, i, "}" ) && frames.count ( ) > 1 ) {

			frames.pop ( );

		}

	}

}

workshop::code_tone workshop::coloring_word ( code_reading& reading, int32_t at, stock::list < code_local >& locals, const stock::list < code_frame >& frames ) {

	stock::text text = coloring_text ( reading, at );

	if ( coloring_control ( text.get ( ), text.size ( ) ) )
		return code_tone::CONTROL;

	if ( coloring_keyword ( text.get ( ), text.size ( ) ) )
		return code_tone::KEYWORD;

	uint32_t kind = coloring_kind_of ( reading, text );

	if ( kind & COLORING_NAME_MACRO )
		return code_tone::MACRO;

	int32_t previous = coloring_previous ( reading, at );
	int32_t next = coloring_next ( reading, at );

	if ( coloring_mark ( reading, previous, "." ) || coloring_mark ( reading, previous, "->" ) )
		return coloring_mark ( reading, next, "(" ) ? code_tone::FUNCTION : code_tone::FIELD;

	if ( coloring_mark ( reading, next, "::" ) )
		return ( kind & COLORING_NAME_ENUM ) ? code_tone::ENUM : ( kind & COLORING_NAME_TYPE ) ? code_tone::TYPE : code_tone::NAMESPACE;

	if ( coloring_mark ( reading, previous, "::" ) )
		return coloring_word_inside ( reading, at, kind );

	int32_t local = coloring_local ( locals, text );

	if ( local >= 0 )
		return locals [ local ].parameter ? code_tone::PARAMETER : code_tone::LOCAL;

	int32_t frame = frames.empty ( ) ? COLORING_SCOPE_FILE : frames.back ( ).kind;
	bool inside = frame == COLORING_SCOPE_FUNCTION || frame == COLORING_SCOPE_BLOCK;
	int32_t strength = coloring_type_before ( reading, at, &locals );
	bool called = coloring_mark ( reading, next, "(" );

	if ( strength > 0 && coloring_declarator ( reading, at, strength ) && !( called && !inside ) ) {

		if ( inside ) {

			code_local made;

			made.name = text;
			locals.push ( made );
			reading.declaring = reading.depth;

			return code_tone::LOCAL;

		}

		if ( frame == COLORING_SCOPE_TYPE )
			return code_tone::FIELD;

		if ( frame == COLORING_SCOPE_FILE || frame == COLORING_SCOPE_SPACE )
			return code_tone::GLOBAL;

	}

	if ( inside && reading.declaring >= 0 && reading.declaring == reading.depth && coloring_mark ( reading, previous, "," ) && coloring_declarator ( reading, at, 1 ) ) {

		code_local made;

		made.name = text;
		locals.push ( made );

		return code_tone::LOCAL;

	}

	if ( kind & COLORING_NAME_TYPE )
		return code_tone::TYPE;

	if ( kind & ( COLORING_NAME_ENUM | COLORING_NAME_VALUE ) )
		return code_tone::ENUM;

	if ( coloring_mark ( reading, next, "(" ) || ( kind & COLORING_NAME_FUNCTION ) )
		return code_tone::FUNCTION;

	if ( kind & COLORING_NAME_GLOBAL )
		return code_tone::GLOBAL;

	if ( kind & COLORING_NAME_SPACE )
		return code_tone::NAMESPACE;

	if ( coloring_template_after ( reading, at ) )
		return code_tone::TYPE;

	if ( next >= 0 && reading.tokens [ next ].kind == code_token_kind::WORD ) {

		stock::text after = coloring_text ( reading, next );

		if ( !coloring_keyword ( after.get ( ), after.size ( ) ) && !coloring_control ( after.get ( ), after.size ( ) ) && !( coloring_kind_of ( reading, after ) & COLORING_NAME_MACRO ) && coloring_declarator ( reading, next, 1 ) )
			return code_tone::TYPE;

	}

	if ( coloring_mark ( reading, next, "&" ) || coloring_mark ( reading, next, "&&" ) || coloring_mark ( reading, next, "*" ) ) {

		int32_t named = coloring_next ( reading, next );
		int32_t follow = coloring_next ( reading, named );

		if ( named >= 0 && reading.tokens [ named ].kind == code_token_kind::WORD && ( coloring_mark ( reading, follow, "=" ) || coloring_mark ( reading, follow, "," ) || coloring_mark ( reading, follow, ")" ) || coloring_mark ( reading, follow, ":" ) ) && coloring_local ( locals, coloring_text ( reading, named ) ) < 0 )
			return code_tone::TYPE;

	}

	return code_tone::PLAIN;

}

workshop::code_tone workshop::coloring_word_inside ( const code_reading& reading, int32_t at, uint32_t kind ) {

	int32_t next = coloring_next ( reading, at );
	int32_t owner = coloring_previous ( reading, coloring_previous ( reading, at ) );
	uint32_t owned = owner >= 0 && reading.tokens [ owner ].kind == code_token_kind::WORD ? coloring_kind_of ( reading, coloring_text ( reading, owner ) ) : 0u;
	int32_t after = coloring_next ( reading, next );

	if ( owned & COLORING_NAME_ENUM )
		return code_tone::ENUM;

	if ( kind & COLORING_NAME_TYPE )
		return code_tone::TYPE;

	if ( kind & COLORING_NAME_ENUM )
		return code_tone::ENUM;

	if ( coloring_mark ( reading, next, "(" ) || ( kind & COLORING_NAME_FUNCTION ) )
		return code_tone::FUNCTION;

	if ( kind & COLORING_NAME_VALUE )
		return code_tone::ENUM;

	if ( coloring_template_after ( reading, at ) || ( next >= 0 && reading.tokens [ next ].kind == code_token_kind::WORD && !coloring_keyword ( coloring_text ( reading, next ).get ( ), coloring_text ( reading, next ).size ( ) ) ) )
		return code_tone::TYPE;

	if ( ( coloring_mark ( reading, next, "&" ) || coloring_mark ( reading, next, "*" ) || coloring_mark ( reading, next, "&&" ) ) && after >= 0 && reading.tokens [ after ].kind == code_token_kind::WORD && coloring_declarator ( reading, after, 1 ) )
		return code_tone::TYPE;

	return code_tone::GLOBAL;

}

void workshop::coloring_classify ( code_reading& reading ) {

	stock::list < code_token >& tokens = reading.tokens;
	stock::list < code_frame > frames;
	stock::list < code_local > locals;
	code_frame top;

	frames.push ( top );
	reading.depth = 0;
	reading.declaring = -1;

	for ( int32_t i = 0; i < tokens.count ( ); i++ ) {

		code_token& one = tokens [ i ];

		if ( one.excluded || one.directive || one.kind == code_token_kind::COMMENT )
			continue;

		if ( one.kind == code_token_kind::MARK ) {

			coloring_classify_mark ( reading, i, frames, locals );

			continue;

		}

		if ( one.kind != code_token_kind::WORD || one.settled )
			continue;

		one.tone = coloring_word ( reading, i, locals, frames );
		one.settled = true;

	}

}

void workshop::coloring_classify_mark ( code_reading& reading, int32_t at, stock::list < code_frame >& frames, stock::list < code_local >& locals ) {

	stock::text mark = coloring_text ( reading, at );

	if ( mark == "{" ) {

		coloring_open_scope ( reading, at, frames, locals );

	} else if ( mark == "}" ) {

		if ( frames.count ( ) > 1 ) {

			locals.resize ( frames.back ( ).first );
			frames.pop ( );

		}

		reading.declaring = -1;

	} else if ( mark == "(" || mark == "[" ) {

		if ( mark == "[" )
			coloring_bindings ( reading, at, locals );

		reading.depth++;

	} else if ( mark == ")" || mark == "]" ) {

		reading.depth--;

		if ( reading.declaring > reading.depth )
			reading.declaring = -1;

	} else if ( mark == ";" && reading.declaring >= reading.depth ) {

		reading.declaring = -1;

	}

}

void workshop::coloring_open_scope ( code_reading& reading, int32_t brace, stock::list < code_frame >& frames, stock::list < code_local >& locals ) {

	const stock::list < code_token >& tokens = reading.tokens;
	code_frame made;

	made.kind = tokens [ brace ].scope >= 0 ? tokens [ brace ].scope : COLORING_SCOPE_BLOCK;
	made.first = locals.count ( );
	frames.push ( made );
	reading.declaring = -1;

	if ( made.kind != COLORING_SCOPE_FUNCTION )
		return;

	int32_t signature = coloring_signature ( reading, brace );

	if ( !coloring_mark ( reading, signature, "(" ) )
		return;

	for ( int32_t k = signature + 1; k < tokens [ signature ].mate; k++ ) {

		if ( tokens [ k ].kind != code_token_kind::WORD || tokens [ k ].tone != code_tone::PARAMETER )
			continue;

		code_local param;

		param.name = coloring_text ( reading, k );
		param.parameter = true;
		locals.push ( param );

	}

}

void workshop::coloring_bindings ( code_reading& reading, int32_t open, stock::list < code_local >& locals ) {

	stock::list < code_token >& tokens = reading.tokens;
	int32_t before = coloring_previous ( reading, open );
	int32_t mate = tokens [ open ].mate;

	while ( coloring_mark ( reading, before, "&" ) || coloring_mark ( reading, before, "&&" ) )
		before = coloring_previous ( reading, before );

	int32_t after = mate >= 0 ? coloring_next ( reading, mate ) : -1;

	if ( !coloring_is ( reading, before, "auto" ) || !( coloring_mark ( reading, after, "=" ) || coloring_mark ( reading, after, ":" ) ) )
		return;

	for ( int32_t k = open + 1; k < mate; k++ ) {

		if ( tokens [ k ].kind != code_token_kind::WORD )
			continue;

		code_local bound;

		bound.name = coloring_text ( reading, k );
		locals.push ( bound );
		tokens [ k ].tone = code_tone::LOCAL;
		tokens [ k ].settled = true;

	}

}

void workshop::coloring_add ( code_line& out, int32_t from, int32_t to, code_tone tone ) {

	if ( to <= from )
		return;

	if ( !out.runs.empty ( ) && out.runs.back ( ).tone == tone && out.runs.back ( ).to == from ) {

		out.runs.back ( ).to = to;

		return;

	}

	code_run made;

	made.from = from;
	made.to = to;
	made.tone = tone;
	out.runs.push ( made );

}

bool workshop::coloring_listed ( const char* const* words, int32_t count, const char* letters, int32_t size ) {

	for ( int32_t i = 0; i < count; i++ ) {

		const char* word = words [ i ];
		int32_t length = 0;

		while ( word [ length ] )
			length++;

		if ( length == size && stock::bytes_compare ( word, letters, size ) == 0 )
			return true;

	}

	return false;

}

bool workshop::coloring_keyword ( const char* letters, int32_t size ) {

	const char* words [ ] = { "alignas", "alignof", "and", "and_eq", "asm", "__asm", "auto", "bitand", "bitor", "bool", "char", "char8_t", "char16_t", "char32_t", "class", "compl", "concept", "const", "consteval", "constexpr", "constinit", "const_cast", "decltype", "delete", "double", "dynamic_cast", "enum", "explicit", "export", "extern", "false", "final", "float", "friend", "inline", "int", "long", "mutable", "namespace", "new", "noexcept", "not", "not_eq", "nullptr", "operator", "or", "or_eq", "override", "private", "protected", "public", "register", "reinterpret_cast", "requires", "short", "signed", "sizeof", "static", "static_assert", "static_cast", "struct", "template", "this", "thread_local", "true", "typedef", "typeid", "typename", "union", "unsigned", "using", "virtual", "void", "volatile", "wchar_t", "xor", "xor_eq", "__declspec", "__forceinline", "__inline", "__int8", "__int16", "__int32", "__int64", "__cdecl", "__stdcall", "__fastcall", "__vectorcall", "__restrict", "__ptr64", "__unaligned", "__attribute__", "__thread" };

	return coloring_listed ( words, static_cast < int32_t > ( sizeof ( words ) / sizeof ( words [ 0 ] ) ), letters, size );

}

bool workshop::coloring_control ( const char* letters, int32_t size ) {

	const char* words [ ] = { "break", "case", "catch", "continue", "co_await", "co_return", "co_yield", "default", "do", "else", "for", "goto", "if", "return", "switch", "throw", "try", "while" };

	return coloring_listed ( words, static_cast < int32_t > ( sizeof ( words ) / sizeof ( words [ 0 ] ) ), letters, size );

}

bool workshop::coloring_type_keyword ( const char* letters, int32_t size ) {

	const char* words [ ] = { "auto", "bool", "char", "char8_t", "char16_t", "char32_t", "wchar_t", "short", "int", "long", "float", "double", "signed", "unsigned", "void", "__int8", "__int16", "__int32", "__int64" };

	return coloring_listed ( words, static_cast < int32_t > ( sizeof ( words ) / sizeof ( words [ 0 ] ) ), letters, size );

}

bool workshop::coloring_name_first ( char letter ) {

	return ( letter >= 'a' && letter <= 'z' ) || ( letter >= 'A' && letter <= 'Z' ) || letter == '_' || static_cast < uint8_t > ( letter ) >= 0x80u;

}

bool workshop::coloring_name_letter ( char letter ) {

	return coloring_name_first ( letter ) || ( letter >= '0' && letter <= '9' );

}

void workshop::coloring_hex ( uint32_t rgb, float* out ) {

	out [ 0 ] = static_cast < float > ( ( rgb >> 16 ) & 0xFFu ) / 255.0f;
	out [ 1 ] = static_cast < float > ( ( rgb >> 8 ) & 0xFFu ) / 255.0f;
	out [ 2 ] = static_cast < float > ( rgb & 0xFFu ) / 255.0f;
	out [ 3 ] = 1.0f;

}

void workshop::coloring_color ( int32_t scheme, code_tone tone, bool dark, float* out ) {

	const uint32_t schemes [ COLORING_SCHEMES ] [ 2 ] [ COLORING_TONES ] = {
		{ { 0xE3E6EBu, 0xFF7A90u, 0xFF7A90u, 0x5FD3BCu, 0x5FD3BCu, 0x7DB8FFu, 0xC9A2FFu, 0xE3E6EBu, 0xE3E6EBu, 0xC3CEDDu, 0x8A93A2u, 0xE3E6EBu, 0xF5A97Fu, 0xF0CB86u, 0xC9A96Bu, 0xF5A97Fu, 0x677182u, 0xC9A2FFu, 0x9BA4B3u, 0x535A67u }, { 0x24292Fu, 0xC62A47u, 0xC62A47u, 0x0B7A6Bu, 0x0B7A6Bu, 0x1A5FC4u, 0x7A3FC0u, 0x24292Fu, 0x24292Fu, 0x44546Au, 0x6A7482u, 0x24292Fu, 0xB4501Au, 0x8A5B00u, 0xA67C2Eu, 0xB4501Au, 0x7C8694u, 0x7A3FC0u, 0x59636Fu, 0xA3AAB4u } },
		{ { 0xDDE4EEu, 0x5CA9FFu, 0x5CA9FFu, 0x7FE0D0u, 0xA5D8FFu, 0xF2F5FAu, 0xFFB0A0u, 0xDDE4EEu, 0xDDE4EEu, 0xB4C4DAu, 0x8493A8u, 0xDDE4EEu, 0xFFC27Au, 0x9FE0A0u, 0x74B87Au, 0xFFC27Au, 0x62708Au, 0xFFB0A0u, 0x93A1B5u, 0x50596Au }, { 0x1E2A3Au, 0x0F5FCBu, 0x0F5FCBu, 0x007A78u, 0x2B6FA8u, 0x0B1B33u, 0xB0402Cu, 0x1E2A3Au, 0x1E2A3Au, 0x3F5674u, 0x6B7A90u, 0x1E2A3Au, 0xA85600u, 0x1F7A36u, 0x4D9A60u, 0xA85600u, 0x7788A0u, 0xB0402Cu, 0x55647Au, 0xA3AEBDu } },
		{ { 0xEAE4DCu, 0xFF9255u, 0xFF9255u, 0xFFD07Au, 0xE8BE7Cu, 0xF5EDE2u, 0xF08CA6u, 0xEAE4DCu, 0xEAE4DCu, 0xD3C8BAu, 0x9C9388u, 0xEAE4DCu, 0xF08CA6u, 0xAECB86u, 0x86A463u, 0xF08CA6u, 0x7D756Bu, 0xE39BC9u, 0xA89F93u, 0x5E5850u }, { 0x33291Fu, 0xBC4A08u, 0xBC4A08u, 0x8C5E00u, 0x8C5E00u, 0x2B1D10u, 0xA92C55u, 0x33291Fu, 0x33291Fu, 0x5E5142u, 0x857A6Du, 0x33291Fu, 0xA92C55u, 0x4C7A1Cu, 0x759B4Au, 0xA92C55u, 0x958B7Eu, 0x92358Au, 0x6C6256u, 0xB0A89Eu } },
		{ { 0xC9CFD9u, 0xF1F3F7u, 0xF1F3F7u, 0xA8C5EEu, 0xA8C5EEu, 0xDDE2EAu, 0xB9A9E0u, 0xC9CFD9u, 0xC9CFD9u, 0xB3BCCAu, 0x828B99u, 0xC9CFD9u, 0xE0B48Au, 0x9CCB9Fu, 0x78A37Cu, 0xE0B48Au, 0x616A78u, 0x8E97A6u, 0x8E97A6u, 0x505763u }, { 0x3A424Eu, 0x0B0E13u, 0x0B0E13u, 0x23539Bu, 0x23539Bu, 0x1F2630u, 0x5B3FA0u, 0x3A424Eu, 0x3A424Eu, 0x505B6Bu, 0x7A8492u, 0x3A424Eu, 0x9A5414u, 0x2D7335u, 0x5C9762u, 0x9A5414u, 0x8A939Fu, 0x66707Du, 0x66707Du, 0xA8AFB8u } }
	};
	int32_t at = static_cast < int32_t > ( tone );

	coloring_hex ( schemes [ scheme >= 0 && scheme < COLORING_SCHEMES ? scheme : 0 ] [ dark ? 0 : 1 ] [ at >= 0 && at < COLORING_TONES ? at : 0 ], out );

}