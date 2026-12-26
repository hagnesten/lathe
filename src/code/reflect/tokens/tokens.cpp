#include "code/reflect/tokens/tokens.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"
#include "stock/containers/list/list.h"

bool code::name_first ( char letter ) {

	uint8_t byte = static_cast < uint8_t > ( letter );

	return ( byte >= 'a' && byte <= 'z' ) || ( byte >= 'A' && byte <= 'Z' ) || byte == '_' || byte == '$' || byte >= 0x80;

}

bool code::name_letter ( char letter ) {

	return name_first ( letter ) || ( letter >= '0' && letter <= '9' );

}

bool code::digit_letter ( char letter ) {

	return letter >= '0' && letter <= '9';

}

int32_t code::digit_value ( char letter ) {

	if ( letter >= '0' && letter <= '9' )
		return letter - '0';

	if ( letter >= 'a' && letter <= 'z' )
		return letter - 'a' + 10;

	if ( letter >= 'A' && letter <= 'Z' )
		return letter - 'A' + 10;

	return -1;

}

void code::lex_start ( lexer& state, const char* letters, int32_t size, const char* file, problems* report ) {

	state = lexer { };
	state.letters = letters;
	state.size = size;
	state.file = file ? file : "";
	state.report = report;

	if ( size >= 3 && static_cast < uint8_t > ( letters [ 0 ] ) == 0xEF && static_cast < uint8_t > ( letters [ 1 ] ) == 0xBB && static_cast < uint8_t > ( letters [ 2 ] ) == 0xBF ) {

		state.at = 3;
		state.line_start = 3;

	}

}

void code::lex_problem ( lexer& state, int32_t line, int32_t column, const char* message ) {

	if ( state.quiet || !state.report )
		return;

	state.reported++;

	if ( state.reported < TOKENS_MOST_PROBLEMS )
		state.report->add ( problem_level::ERROR, state.file, line, column, message );
	else if ( state.reported == TOKENS_MOST_PROBLEMS )
		state.report->add ( problem_level::ERROR, state.file, line, column, "too many problems reading this file; the rest are left out" );

}

void code::lex_sync ( lexer& state ) {

	while ( state.splice_next < state.splice_count && state.splices [ state.splice_next ] <= state.at ) {

		state.line++;
		state.line_start = state.splices [ state.splice_next++ ];

	}

}

uint8_t code::lex_space ( lexer& state ) {

	uint8_t flags = state.pending;
	const char* letters = state.letters;

	for ( ;; ) {

		lex_sync ( state );

		if ( state.at >= state.size )
			break;

		char letter = letters [ state.at ];

		if ( letter == '\n' ) {

			state.at++;
			state.line++;
			state.line_start = state.at;
			flags |= TOKENS_LINE_START | TOKENS_SPACE_BEFORE;

			continue;

		}

		if ( letter == ' ' || letter == '\t' || letter == '\r' || letter == '\v' || letter == '\f' ) {

			state.at++;
			flags |= TOKENS_SPACE_BEFORE;

			continue;

		}

		if ( letter != '/' || state.at + 1 >= state.size )
			break;

		char next = letters [ state.at + 1 ];

		if ( next == '/' ) {

			state.at += 2;

			while ( state.at < state.size && letters [ state.at ] != '\n' )
				state.at++;

			flags |= TOKENS_SPACE_BEFORE;

			continue;

		}

		if ( next != '*' )
			break;

		int32_t line = state.line;
		int32_t column = state.at - state.line_start + 1;

		state.at += 2;

		for ( ;; ) {

			lex_sync ( state );

			if ( state.at >= state.size ) {

				lex_problem ( state, line, column, "comment is not closed" );

				break;

			}

			char inside = letters [ state.at ];

			if ( inside == '*' && state.at + 1 < state.size && letters [ state.at + 1 ] == '/' ) {

				state.at += 2;

				break;

			}

			state.at++;

			if ( inside == '\n' ) {

				state.line++;
				state.line_start = state.at;
				flags |= TOKENS_LINE_START;

			}

		}

		flags |= TOKENS_SPACE_BEFORE;

	}

	state.pending = flags;

	return flags;

}

bool code::lex ( lexer& state, token& out ) {

	uint8_t flags = lex_space ( state );

	state.pending = 0;

	if ( !state.begun ) {

		flags |= TOKENS_LINE_START;
		state.begun = true;

	}

	out = token { };
	out.at = state.at;
	out.line = state.line;
	out.column = state.at - state.line_start + 1;
	out.flags = flags;

	if ( state.at >= state.size )
		return false;

	char letter = state.letters [ state.at ];
	char next = state.at + 1 < state.size ? state.letters [ state.at + 1 ] : 0;

	if ( name_first ( letter ) ) {

		lex_name ( state );

		if ( state.at < state.size && ( state.letters [ state.at ] == '"' || state.letters [ state.at ] == '\'' ) && lex_literal_prefix ( state, out, state.at ) ) {

			out.size = state.at - out.at;

			return true;

		}

		out.kind = token_kind::NAME;

	} else if ( digit_letter ( letter ) || ( letter == '.' && digit_letter ( next ) ) ) {

		lex_number ( state, out );

	} else if ( letter == '"' || letter == '\'' ) {

		lex_quoted ( state, out );

	} else if ( !lex_mark ( state, out ) ) {

		out.kind = token_kind::OTHER;
		state.at++;

		if ( !state.loose ) {

			stock::writer message;

			message.add ( "unexpected character 0x" ).hex ( static_cast < uint8_t > ( letter ), 2 );
			lex_problem ( state, out.line, out.column, message.get ( ) );
			out.flags |= TOKENS_BROKEN;

		}

	}

	out.size = state.at - out.at;

	return true;

}

void code::lex_name ( lexer& state ) {

	const char* letters = state.letters;
	int32_t at = state.at;
	int32_t size = state.size;

	while ( at < size && name_letter ( letters [ at ] ) )
		at++;

	state.at = at;

}

bool code::lex_literal_prefix ( lexer& state, token& out, int32_t name_end ) {

	const char* prefix = state.letters + out.at;
	int32_t amount = name_end - out.at;
	char quote = state.letters [ name_end ];
	bool plain = false;
	bool raw = false;

	if ( amount == 1 && ( prefix [ 0 ] == 'u' || prefix [ 0 ] == 'U' || prefix [ 0 ] == 'L' ) )
		plain = true;
	else if ( amount == 2 && prefix [ 0 ] == 'u' && prefix [ 1 ] == '8' )
		plain = true;
	else if ( amount == 1 && prefix [ 0 ] == 'R' )
		raw = true;
	else if ( amount == 2 && prefix [ 1 ] == 'R' && ( prefix [ 0 ] == 'u' || prefix [ 0 ] == 'U' || prefix [ 0 ] == 'L' ) )
		raw = true;
	else if ( amount == 3 && prefix [ 0 ] == 'u' && prefix [ 1 ] == '8' && prefix [ 2 ] == 'R' )
		raw = true;

	if ( raw && quote == '"' ) {

		if ( lex_raw ( state, out ) )
			return true;

		lex_problem ( state, out.line, out.column, "raw string delimiter is not valid" );
		lex_quoted ( state, out );

		return true;

	}

	if ( !plain )
		return false;

	lex_quoted ( state, out );

	return true;

}

void code::lex_number ( lexer& state, token& out ) {

	const char* letters = state.letters;
	int32_t at = state.at + 1;
	int32_t size = state.size;

	while ( at < size ) {

		char letter = letters [ at ];

		if ( ( letter == '+' || letter == '-' ) && ( letters [ at - 1 ] == 'e' || letters [ at - 1 ] == 'E' || letters [ at - 1 ] == 'p' || letters [ at - 1 ] == 'P' ) )
			at++;
		else if ( name_letter ( letter ) || letter == '.' )
			at++;
		else if ( letter == '\'' && at + 1 < size && name_letter ( letters [ at + 1 ] ) )
			at++;
		else
			break;

	}

	number_form form;

	number_read ( letters + state.at, at - state.at, form );
	out.kind = token_kind::NUMBER;

	if ( form.floating )
		out.flags |= TOKENS_FLOATING;

	if ( !form.valid && !state.loose ) {

		stock::writer message;

		message.add ( "malformed number: " ).add ( form.why );
		lex_problem ( state, out.line, out.column, stock::text ( message.get ( ), message.size ( ) ).get ( ) );
		out.flags |= TOKENS_BROKEN;

	}

	state.at = at;

}

void code::lex_quoted ( lexer& state, token& out ) {

	const char* letters = state.letters;
	int32_t size = state.size;
	char quote = letters [ state.at ];
	int32_t at = state.at + 1;
	int32_t content = at;
	bool closed = false;

	while ( at < size ) {

		char letter = letters [ at ];

		if ( letter == '\n' )
			break;

		if ( letter == '\\' ) {

			at++;

			if ( at < size && letters [ at ] != '\n' )
				at++;

			continue;

		}

		at++;

		if ( letter == quote ) {

			closed = true;

			break;

		}

	}

	state.at = at;
	out.kind = quote == '"' ? token_kind::STRING : token_kind::CHARACTER;

	if ( !closed ) {

		lex_problem ( state, out.line, out.column, quote == '"' ? "string is not closed" : "character is not closed" );
		out.flags |= TOKENS_BROKEN;

		return;

	}

	if ( quote == '\'' && at - content == 1 ) {

		lex_problem ( state, out.line, out.column, "character literal is empty" );
		out.flags |= TOKENS_BROKEN;

	}

	lex_suffix ( state );

}

bool code::lex_raw ( lexer& state, token& out ) {

	const char* letters = state.letters;
	int32_t size = state.size;
	int32_t open = state.at + 1;
	int32_t at = open;

	while ( at < size && at - open <= TOKENS_RAW_DELIMITER_MOST && letters [ at ] != '(' ) {

		char letter = letters [ at ];

		if ( letter == ' ' || letter == '\t' || letter == '\v' || letter == '\f' || letter == '\n' || letter == '\r' || letter == ')' || letter == '\\' || letter == '"' )
			return false;

		at++;

	}

	if ( at >= size || letters [ at ] != '(' || at - open > TOKENS_RAW_DELIMITER_MOST )
		return false;

	int32_t delimiter = at - open;
	bool closed = false;

	state.at = at + 1;

	for ( ;; ) {

		lex_sync ( state );

		if ( state.at >= size )
			break;

		char letter = letters [ state.at ];

		if ( letter == ')' && state.at + 1 + delimiter < size && letters [ state.at + 1 + delimiter ] == '"' && stock::bytes_equal ( letters + state.at + 1, letters + open, delimiter ) ) {

			state.at += delimiter + 2;
			closed = true;

			break;

		}

		state.at++;

		if ( letter == '\n' ) {

			state.line++;
			state.line_start = state.at;

		}

	}

	out.kind = token_kind::STRING;
	out.flags |= TOKENS_RAW;

	if ( !closed ) {

		lex_problem ( state, out.line, out.column, "raw string is not closed" );
		out.flags |= TOKENS_BROKEN;

		return true;

	}

	lex_suffix ( state );

	return true;

}

void code::lex_suffix ( lexer& state ) {

	int32_t end = state.at;

	while ( end < state.size && name_letter ( state.letters [ end ] ) )
		end++;

	if ( suffix_is_named ( state.letters + state.at, end - state.at ) )
		lex_name ( state );

}

bool code::lex_mark ( lexer& state, token& out ) {

	const char* letters = state.letters;
	int32_t at = state.at;
	int32_t size = state.size;
	char first = letters [ at ];
	char n1 = at + 1 < size ? letters [ at + 1 ] : 0;
	char n2 = at + 2 < size ? letters [ at + 2 ] : 0;
	char n3 = at + 3 < size ? letters [ at + 3 ] : 0;
	const char* mark = nullptr;
	int32_t spelled = 1;

	auto take = [ & ] ( const char* canonical, int32_t length ) {

		mark = canonical;
		spelled = length;

	};

	switch ( first ) {

		case '{': take ( "{", 1 ); break;
		case '}': take ( "}", 1 ); break;
		case '[': take ( "[", 1 ); break;
		case ']': take ( "]", 1 ); break;
		case '(': take ( "(", 1 ); break;
		case ')': take ( ")", 1 ); break;
		case ';': take ( ";", 1 ); break;
		case ',': take ( ",", 1 ); break;
		case '?': take ( "?", 1 ); break;
		case '~': take ( "~", 1 ); break;

		case ':':

			if ( n1 == ':' )
				take ( "::", 2 );
			else if ( n1 == '>' )
				take ( "]", 2 );
			else
				take ( ":", 1 );

			break;

		case '.':

			if ( n1 == '.' && n2 == '.' )
				take ( "...", 3 );
			else if ( n1 == '*' )
				take ( ".*", 2 );
			else
				take ( ".", 1 );

			break;

		case '-':

			if ( n1 == '>' && n2 == '*' )
				take ( "->*", 3 );
			else if ( n1 == '>' )
				take ( "->", 2 );
			else if ( n1 == '-' )
				take ( "--", 2 );
			else if ( n1 == '=' )
				take ( "-=", 2 );
			else
				take ( "-", 1 );

			break;

		case '+':

			if ( n1 == '+' )
				take ( "++", 2 );
			else if ( n1 == '=' )
				take ( "+=", 2 );
			else
				take ( "+", 1 );

			break;

		case '*': n1 == '=' ? take ( "*=", 2 ) : take ( "*", 1 ); break;
		case '/': n1 == '=' ? take ( "/=", 2 ) : take ( "/", 1 ); break;
		case '^': n1 == '=' ? take ( "^=", 2 ) : take ( "^", 1 ); break;
		case '=': n1 == '=' ? take ( "==", 2 ) : take ( "=", 1 ); break;
		case '!': n1 == '=' ? take ( "!=", 2 ) : take ( "!", 1 ); break;
		case '#': n1 == '#' ? take ( "##", 2 ) : take ( "#", 1 ); break;

		case '%':

			if ( n1 == ':' && n2 == '%' && n3 == ':' )
				take ( "##", 4 );
			else if ( n1 == ':' )
				take ( "#", 2 );
			else if ( n1 == '>' )
				take ( "}", 2 );
			else if ( n1 == '=' )
				take ( "%=", 2 );
			else
				take ( "%", 1 );

			break;

		case '&':

			if ( n1 == '&' )
				take ( "&&", 2 );
			else if ( n1 == '=' )
				take ( "&=", 2 );
			else
				take ( "&", 1 );

			break;

		case '|':

			if ( n1 == '|' )
				take ( "||", 2 );
			else if ( n1 == '=' )
				take ( "|=", 2 );
			else
				take ( "|", 1 );

			break;

		case '<':

			if ( n1 == '=' && n2 == '>' )
				take ( "<=>", 3 );
			else if ( n1 == '<' && n2 == '=' )
				take ( "<<=", 3 );
			else if ( n1 == '<' )
				take ( "<<", 2 );
			else if ( n1 == '=' )
				take ( "<=", 2 );
			else if ( n1 == ':' && n2 == ':' && n3 != ':' && n3 != '>' )
				take ( "<", 1 );
			else if ( n1 == ':' )
				take ( "[", 2 );
			else if ( n1 == '%' )
				take ( "{", 2 );
			else
				take ( "<", 1 );

			break;

		case '>':

			if ( n1 == '>' && n2 == '=' )
				take ( ">>=", 3 );
			else if ( n1 == '>' )
				take ( ">>", 2 );
			else if ( n1 == '=' )
				take ( ">=", 2 );
			else
				take ( ">", 1 );

			break;

		default:

			break;

	}

	if ( !mark )
		return false;

	out.kind = token_kind::MARK;
	out.mark = mark_of ( mark );
	state.at += spelled;

	return true;

}

bool code::number_read ( const char* letters, int32_t size, number_form& form ) {

	form = number_form { };

	int32_t at = 0;
	int32_t digits_at = 0;
	int32_t digits_end = 0;
	bool broken_separator = false;

	auto run = [ & ] ( int32_t radix ) {

		int32_t count = 0;

		while ( at < size ) {

			char letter = letters [ at ];

			if ( letter == '\'' ) {

				int32_t after = at + 1 < size ? digit_value ( letters [ at + 1 ] ) : -1;

				if ( count == 0 || after < 0 || after >= radix ) {

					broken_separator = true;

					return count;

				}

				at++;

				continue;

			}

			int32_t value = digit_value ( letter );

			if ( value < 0 || value >= radix )
				break;

			count++;
			at++;

		}

		return count;

	};

	if ( size >= 2 && letters [ 0 ] == '0' && ( letters [ 1 ] == 'x' || letters [ 1 ] == 'X' ) ) {

		form.base = 16;
		at = 2;
		digits_at = 2;

		int32_t whole = run ( 16 );
		int32_t part = 0;

		digits_end = at;

		if ( at < size && letters [ at ] == '.' ) {

			form.floating = true;
			at++;
			part = run ( 16 );

		}

		if ( whole + part == 0 ) {

			form.why = "no digits after 0x";

			return false;

		}

		if ( at < size && ( letters [ at ] == 'p' || letters [ at ] == 'P' ) ) {

			form.floating = true;
			at++;

			if ( at < size && ( letters [ at ] == '+' || letters [ at ] == '-' ) )
				at++;

			if ( run ( 10 ) == 0 ) {

				form.why = "the exponent has no digits";

				return false;

			}

		} else if ( form.floating ) {

			form.why = "a hexadecimal floating number needs a p exponent";

			return false;

		}

	} else if ( size >= 2 && letters [ 0 ] == '0' && ( letters [ 1 ] == 'b' || letters [ 1 ] == 'B' ) ) {

		form.base = 2;
		at = 2;
		digits_at = 2;

		if ( run ( 2 ) == 0 ) {

			form.why = "no digits after 0b";

			return false;

		}

		digits_end = at;

	} else {

		int32_t whole = run ( 10 );
		int32_t part = 0;

		digits_end = at;

		if ( at < size && letters [ at ] == '.' ) {

			form.floating = true;
			at++;
			part = run ( 10 );

		}

		if ( whole + part == 0 ) {

			form.why = "no digits";

			return false;

		}

		if ( at < size && ( letters [ at ] == 'e' || letters [ at ] == 'E' ) ) {

			int32_t look = at + 1;

			if ( look < size && ( letters [ look ] == '+' || letters [ look ] == '-' ) )
				look++;

			if ( look < size && digit_letter ( letters [ look ] ) ) {

				form.floating = true;
				at = look;
				run ( 10 );

			} else if ( form.floating ) {

				form.why = "the exponent has no digits";

				return false;

			}

		}

		if ( !form.floating && letters [ 0 ] == '0' && digits_end > 1 ) {

			form.base = 8;

			for ( int32_t i = 0; i < digits_end; i++ ) {

				if ( letters [ i ] == '8' || letters [ i ] == '9' ) {

					form.why = "8 or 9 in an octal number";

					return false;

				}

			}

		}

	}

	if ( broken_separator ) {

		form.why = "a digit separator must sit between two digits";

		return false;

	}

	form.suffix_at = at;
	form.named = suffix_is_named ( letters + at, size - at );

	if ( !form.named && !number_suffix_valid ( letters + at, size - at, form.floating ) ) {

		form.why = form.floating ? "unknown suffix on a floating number" : "unknown suffix on an integer";

		return false;

	}

	if ( !form.floating ) {

		uint64_t value = 0;

		for ( int32_t i = digits_at; i < digits_end; i++ ) {

			if ( letters [ i ] == '\'' )
				continue;

			uint64_t times = 0;

			if ( __builtin_mul_overflow ( value, static_cast < uint64_t > ( form.base ), &times ) || __builtin_add_overflow ( times, static_cast < uint64_t > ( digit_value ( letters [ i ] ) ), &value ) ) {

				form.overflow = true;

				if ( form.named )
					break;

				form.why = "too large for any integer type";

				return false;

			}

		}

		form.value = value;
		form.is_unsigned = value > static_cast < uint64_t > ( LATHE_INT64_MOST );

		for ( int32_t i = at; i < size && !form.named; i++ )
			if ( letters [ i ] == 'u' || letters [ i ] == 'U' )
				form.is_unsigned = true;

	}

	form.valid = true;

	return true;

}

int32_t code::number_suffix_width ( const char* digits, int32_t size ) {

	const int32_t widths [ ] = { 8, 16, 32, 64, 128 };
	int32_t given = 0;

	for ( int32_t i = 0; i < size && i < 4; i++ )
		given = digit_letter ( digits [ i ] ) ? given * 10 + digits [ i ] - '0' : -1000;

	for ( int32_t width : widths )
		if ( width == given )
			return width;

	return 0;

}

bool code::suffix_is_named ( const char* suffix, int32_t size ) {

	const char* known [ ] = { "h", "min", "s", "ms", "us", "ns", "d", "y", "i", "il", "if", "sv" };

	if ( size > 0 && suffix [ 0 ] == '_' )
		return true;

	for ( const char* one : known )
		if ( stock::length ( one ) == size && stock::bytes_equal ( one, suffix, size ) )
			return true;

	return false;

}

bool code::number_suffix_valid ( const char* suffix, int32_t size, bool floating ) {

	if ( size == 0 )
		return true;

	if ( floating ) {

		const char* known [ ] = { "f", "l", "f16", "f32", "f64", "f128", "bf16", "f32x", "f64x", "q", "w" };

		for ( const char* each : known ) {

			int32_t amount = stock::length ( each );

			if ( amount != size )
				continue;

			bool same = true;

			for ( int32_t i = 0; i < amount; i++ )
				same = same && stock::lower ( suffix [ i ] ) == each [ i ];

			if ( same )
				return true;

		}

		return false;

	}

	bool seen_unsigned = false;
	bool seen_long = false;
	int32_t at = 0;

	while ( at < size ) {

		char letter = suffix [ at ];

		if ( ( letter == 'u' || letter == 'U' ) && !seen_unsigned ) {

			seen_unsigned = true;
			at++;

		} else if ( ( letter == 'l' || letter == 'L' ) && !seen_long ) {

			seen_long = true;
			at += at + 1 < size && suffix [ at + 1 ] == letter ? 2 : 1;

		} else if ( ( letter == 'i' || letter == 'I' ) && !seen_long ) {

			return number_suffix_width ( suffix + at + 1, size - at - 1 ) > 0;

		} else if ( ( letter == 'z' || letter == 'Z' ) && !seen_long ) {

			seen_long = true;
			at++;

		} else if ( ( letter == 'w' || letter == 'W' ) && !seen_long && at + 1 < size && suffix [ at + 1 ] == letter - ( 'w' - 'b' ) ) {

			seen_long = true;
			at += 2;

		} else {

			return false;

		}

	}

	return true;

}

bool code::escape_digits ( const char* letters, int32_t size, int32_t& at, uint32_t base, uint32_t& value ) {

	bool fenced = at < size && letters [ at ] == '{';
	int32_t count = 0;

	at += fenced ? 1 : 0;
	value = 0;

	for ( ; at < size; at++, count++ ) {

		int32_t digit = digit_value ( letters [ at ] );

		if ( digit < 0 || static_cast < uint32_t > ( digit ) >= base )
			break;

		if ( value > 0xFFFFFFFFu / base )
			return false;

		value = value * base + static_cast < uint32_t > ( digit );

	}

	if ( count == 0 || ( fenced && ( at >= size || letters [ at ] != '}' ) ) )
		return false;

	at += fenced ? 1 : 0;

	return true;

}

bool code::escape_read ( const char* letters, int32_t size, int32_t& at, uint32_t& value ) {

	if ( at >= size )
		return false;

	char letter = letters [ at++ ];

	switch ( letter ) {

		case '\'': value = '\''; return true;
		case '"': value = '"'; return true;
		case '?': value = '?'; return true;
		case '\\': value = '\\'; return true;
		case 'a': value = 7; return true;
		case 'b': value = 8; return true;
		case 'f': value = 12; return true;
		case 'n': value = 10; return true;
		case 'r': value = 13; return true;
		case 't': value = 9; return true;
		case 'v': value = 11; return true;
		default: break;

	}

	if ( letter >= '0' && letter <= '7' ) {

		value = static_cast < uint32_t > ( letter - '0' );

		for ( int32_t i = 0; i < 2 && at < size && letters [ at ] >= '0' && letters [ at ] <= '7'; i++ )
			value = value * 8 + static_cast < uint32_t > ( letters [ at++ ] - '0' );

		return true;

	}

	bool fenced = at < size && letters [ at ] == '{';

	if ( letter == 'x' || ( letter == 'o' && fenced ) )
		return escape_digits ( letters, size, at, letter == 'x' ? 16 : 8, value );

	if ( letter == 'u' && fenced )
		return escape_digits ( letters, size, at, 16, value ) && value <= 0x10FFFF;

	if ( letter == 'u' || letter == 'U' ) {

		int32_t wanted = letter == 'u' ? 4 : 8;

		value = 0;

		for ( int32_t i = 0; i < wanted; i++ ) {

			int32_t digit = at < size ? digit_value ( letters [ at ] ) : -1;

			if ( digit < 0 || digit >= 16 )
				return false;

			value = value * 16 + static_cast < uint32_t > ( digit );
			at++;

		}

		return value <= 0x10FFFF;

	}

	return false;

}

bool code::character_value ( const char* letters, int32_t size, int64_t& value ) {

	int32_t open = 0;

	while ( open < size && letters [ open ] != '\'' )
		open++;

	int32_t close = size - 1;

	while ( close > open && letters [ close ] != '\'' )
		close--;

	if ( open >= size || close <= open + 1 )
		return false;

	bool plain = open == 0;
	bool narrow = plain || ( open == 2 && letters [ 0 ] == 'u' );
	int32_t at = open + 1;
	int32_t count = 0;
	int64_t made = 0;

	while ( at < close ) {

		uint32_t code = 0;

		if ( letters [ at ] == '\\' ) {

			at++;

			if ( !escape_read ( letters, close, at, code ) )
				return false;

		} else if ( !narrow && static_cast < uint8_t > ( letters [ at ] ) >= 0x80 ) {

			int32_t used = stock::utf8_read ( letters + at, close - at, code );

			if ( used <= 0 )
				return false;

			at += used;

		} else {

			code = static_cast < uint8_t > ( letters [ at++ ] );

		}

		count++;

		if ( count == 1 )
			made = plain && code < 0x100 ? static_cast < int8_t > ( code ) : static_cast < int64_t > ( code );
		else if ( plain && count <= 4 )
			made = static_cast < int32_t > ( ( static_cast < uint32_t > ( made ) << 8 ) | ( code & 0xFF ) );
		else
			return false;

	}

	value = made;

	return count > 0;

}

bool code::string_value ( const char* letters, int32_t size, stock::text& out ) {

	int32_t open = 0;

	while ( open < size && letters [ open ] != '"' )
		open++;

	if ( open >= size )
		return false;

	bool raw = open > 0 && letters [ open - 1 ] == 'R';
	int32_t close = size - 1;

	while ( close > open && letters [ close ] != '"' )
		close--;

	if ( close <= open )
		return false;

	if ( raw ) {

		int32_t paren = open + 1;

		while ( paren < close && letters [ paren ] != '(' )
			paren++;

		int32_t delimiter = paren - open - 1;
		int32_t end = close - delimiter - 1;

		if ( paren >= close || end < paren + 1 || letters [ end ] != ')' )
			return false;

		out = stock::text ( letters + paren + 1, end - paren - 1 );

		return true;

	}

	stock::list < char > made;
	int32_t at = open + 1;

	while ( at < close ) {

		if ( letters [ at ] != '\\' ) {

			made.push ( letters [ at++ ] );

			continue;

		}

		at++;

		bool wide = letters [ at ] == 'u' || letters [ at ] == 'U';
		uint32_t code = 0;

		if ( !escape_read ( letters, close, at, code ) )
			return false;

		if ( wide || code >= 0x100 ) {

			char encoded [ 4 ];
			int32_t used = stock::utf8_write ( code, encoded );

			made.add ( encoded, used );

		} else {

			made.push ( static_cast < char > ( code ) );

		}

	}

	out = stock::text ( made.data ( ), made.count ( ) );

	return true;

}

bool code::token_is ( const char* letters, const token& one, const char* name ) {

	if ( one.kind != token_kind::NAME )
		return false;

	for ( int32_t i = 0; i < one.size; i++ )
		if ( name [ i ] != letters [ one.at + i ] || name [ i ] == 0 )
			return false;

	return name [ one.size ] == 0;

}

bool code::token_mark ( const token& one, const char* mark ) {

	return one.kind == token_kind::MARK && one.mark == mark_of ( mark );

}

stock::text code::token_text ( const char* letters, const token& one ) {

	return stock::text ( letters + one.at, one.size );

}

const char* code::token_kind_name ( token_kind kind ) {

	switch ( kind ) {

		case token_kind::END: return "end";
		case token_kind::NAME: return "name";
		case token_kind::NUMBER: return "number";
		case token_kind::CHARACTER: return "character";
		case token_kind::STRING: return "string";
		case token_kind::MARK: return "mark";
		default: return "other";

	}

}