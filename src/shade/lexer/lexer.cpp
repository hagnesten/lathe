#include "shade/lexer/lexer.h"
#include "shade/decimal/decimal.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/text/text.h"

void shade::lex ( const char* letters, int32_t size, int32_t file, problems& report, stock::list < token >& into ) {

	lexer from;

	from.letters = letters;
	from.size = size;
	from.file = file;
	from.report = &report;
	into.reserve ( size / 4 + 8 );

	while ( true ) {

		token made = lex_next ( from );

		if ( made.kind == token_kind::BROKEN )
			continue;

		into.push ( made );

		if ( made.kind == token_kind::END )
			break;

	}

}

bool shade::lex_space ( lexer& from ) {

	while ( from.at < from.size ) {

		char letter = from.letters [ from.at ];

		if ( letter == ' ' || letter == '\t' || letter == '\n' || letter == '\r' || letter == '\f' || letter == '\v' ) {

			from.at++;

			continue;

		}

		if ( letter == '/' && from.at + 1 < from.size && from.letters [ from.at + 1 ] == '/' ) {

			while ( from.at < from.size && from.letters [ from.at ] != '\n' )
				from.at++;

			continue;

		}

		if ( letter == '/' && from.at + 1 < from.size && from.letters [ from.at + 1 ] == '*' ) {

			int32_t began = from.at;

			from.at += 2;

			while ( from.at + 1 < from.size && !( from.letters [ from.at ] == '*' && from.letters [ from.at + 1 ] == '/' ) )
				from.at++;

			if ( from.at + 1 >= from.size ) {

				fail ( *from.report, spot { from.file, began }, "this comment is never closed with */" );
				from.at = from.size;

				return false;

			}

			from.at += 2;

			continue;

		}

		break;

	}

	return true;

}

shade::token shade::lex_next ( lexer& from ) {

	token made;

	lex_space ( from );
	made.at = from.at;

	if ( from.at >= from.size ) {

		made.kind = token_kind::END;

		return made;

	}

	char letter = from.letters [ from.at ];

	if ( ( letter >= '0' && letter <= '9' ) || ( letter == '.' && from.at + 1 < from.size && from.letters [ from.at + 1 ] >= '0' && from.letters [ from.at + 1 ] <= '9' ) ) {

		lex_number ( from, made );

	} else if ( ( letter >= 'a' && letter <= 'z' ) || ( letter >= 'A' && letter <= 'Z' ) || letter == '_' ) {

		lex_word ( from, made );

	} else if ( letter == '"' ) {

		from.at++;

		while ( from.at < from.size && from.letters [ from.at ] != '"' && from.letters [ from.at ] != '\n' )
			from.at++;

		if ( from.at >= from.size || from.letters [ from.at ] != '"' ) {

			fail ( *from.report, spot { from.file, made.at }, "this text is never closed with \"" );
			made.kind = token_kind::BROKEN;

		} else {

			from.at++;
			made.kind = token_kind::TEXT;

		}

	} else {

		lex_mark ( from, made );

	}

	made.size = from.at - made.at;

	return made;

}

void shade::lex_number ( lexer& from, token& made ) {

	const char* letters = from.letters;
	int32_t began = from.at;
	bool real = false;
	bool hex = false;
	bool broken = false;

	if ( letters [ from.at ] == '0' && from.at + 1 < from.size && ( letters [ from.at + 1 ] == 'x' || letters [ from.at + 1 ] == 'X' ) ) {

		hex = true;
		from.at += 2;

		while ( from.at < from.size && ( ( letters [ from.at ] >= '0' && letters [ from.at ] <= '9' ) || ( letters [ from.at ] >= 'a' && letters [ from.at ] <= 'f' ) || ( letters [ from.at ] >= 'A' && letters [ from.at ] <= 'F' ) ) )
			from.at++;

		broken = from.at == began + 2;

	} else {

		while ( from.at < from.size && letters [ from.at ] >= '0' && letters [ from.at ] <= '9' )
			from.at++;

		if ( from.at < from.size && letters [ from.at ] == '.' ) {

			real = true;
			from.at++;

			while ( from.at < from.size && letters [ from.at ] >= '0' && letters [ from.at ] <= '9' )
				from.at++;

		}

		if ( from.at < from.size && ( letters [ from.at ] == 'e' || letters [ from.at ] == 'E' ) ) {

			int32_t mark = from.at + 1;

			if ( mark < from.size && ( letters [ mark ] == '+' || letters [ mark ] == '-' ) )
				mark++;

			if ( mark < from.size && letters [ mark ] >= '0' && letters [ mark ] <= '9' ) {

				real = true;
				from.at = mark;

				while ( from.at < from.size && letters [ from.at ] >= '0' && letters [ from.at ] <= '9' )
					from.at++;

			} else {

				broken = true;
				from.at = mark;

			}

		}

	}

	int32_t digits_end = from.at;
	bool suffix_unsigned = false;
	bool suffix_real = false;

	if ( from.at < from.size && ( letters [ from.at ] == 'u' || letters [ from.at ] == 'U' ) && !real ) {

		suffix_unsigned = true;
		from.at++;

	} else if ( from.at < from.size && ( letters [ from.at ] == 'f' || letters [ from.at ] == 'F' ) && !hex ) {

		suffix_real = true;
		from.at++;

	}

	while ( from.at < from.size && ( ( letters [ from.at ] >= 'a' && letters [ from.at ] <= 'z' ) || ( letters [ from.at ] >= 'A' && letters [ from.at ] <= 'Z' ) || ( letters [ from.at ] >= '0' && letters [ from.at ] <= '9' ) || letters [ from.at ] == '_' || letters [ from.at ] == '.' ) ) {

		from.at++;
		broken = true;

	}

	if ( broken ) {

		fail ( *from.report, spot { from.file, began }, "this is not a number: %", slice { letters + began, from.at - began } );
		made.kind = token_kind::WHOLE;

		return;

	}

	if ( real || suffix_real ) {

		float value = 0.0f;

		if ( !decimal_read ( letters + began, digits_end - began, value ) )
			fail ( *from.report, spot { from.file, began }, "this number is too large for a float: %", slice { letters + began, from.at - began } );

		made.kind = token_kind::REAL;
		made.bits = stock::float_bits ( value );

		return;

	}

	uint64_t value = 0;
	bool too_large = false;

	for ( int32_t i = began + ( hex ? 2 : 0 ); i < digits_end; i++ ) {

		char letter = letters [ i ];
		uint32_t digit = letter >= 'a' ? static_cast < uint32_t > ( letter - 'a' + 10 ) : letter >= 'A' ? static_cast < uint32_t > ( letter - 'A' + 10 ) : static_cast < uint32_t > ( letter - '0' );

		value = value * ( hex ? 16 : 10 ) + digit;

		if ( value > 0xFFFFFFFFull ) {

			too_large = true;
			value = 0;

		}

	}

	if ( !too_large && !suffix_unsigned && !hex && value > 0x7FFFFFFFull )
		too_large = true;

	if ( too_large )
		fail ( *from.report, spot { from.file, began }, suffix_unsigned || hex ? "this number does not fit in 32 bits: %" : "this number is too large for an int; add u for a uint: %", slice { letters + began, from.at - began } );

	made.kind = token_kind::WHOLE;
	made.bits = static_cast < uint32_t > ( value );
	made.whole_unsigned = suffix_unsigned;

}

void shade::lex_word ( lexer& from, token& made ) {

	const char* names [ ] = { "struct", "uniform", "const", "option", "import", "if", "else", "for", "while", "do", "break", "continue", "return", "discard", "true", "false", "vertex", "pixel", "compute" };
	int32_t first = static_cast < int32_t > ( token_kind::STRUCTURE );
	int32_t last = static_cast < int32_t > ( token_kind::COMPUTE );
	int32_t began = from.at;

	while ( from.at < from.size ) {

		char letter = from.letters [ from.at ];

		if ( !( ( letter >= 'a' && letter <= 'z' ) || ( letter >= 'A' && letter <= 'Z' ) || ( letter >= '0' && letter <= '9' ) || letter == '_' ) )
			break;

		from.at++;

	}

	slice word { from.letters + began, from.at - began };

	made.kind = token_kind::NAME;

	for ( int32_t i = 0; i <= last - first; i++ ) {

		if ( slice_is ( word, names [ i ] ) ) {

			made.kind = static_cast < token_kind > ( first + i );

			break;

		}

	}

}

void shade::lex_mark ( lexer& from, token& made ) {

	const char* marks [ ] = { "<<=", ">>=", "&&", "||", "<<", ">>", "++", "--", "<=", ">=", "==", "!=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "(", ")", "{", "}", "[", "]", ";", ",", ".", ":", "?", "+", "-", "*", "/", "%", "&", "|", "^", "~", "!", "<", ">", "=" };
	const token_kind kinds [ ] = { token_kind::SHIFT_LEFT_ASSIGN, token_kind::SHIFT_RIGHT_ASSIGN, token_kind::AND_AND, token_kind::BAR_BAR, token_kind::SHIFT_LEFT, token_kind::SHIFT_RIGHT, token_kind::PLUS_PLUS, token_kind::MINUS_MINUS, token_kind::LESS_EQUAL, token_kind::GREATER_EQUAL, token_kind::EQUAL_EQUAL, token_kind::BANG_EQUAL, token_kind::PLUS_ASSIGN, token_kind::MINUS_ASSIGN, token_kind::STAR_ASSIGN, token_kind::SLASH_ASSIGN, token_kind::PERCENT_ASSIGN, token_kind::AND_ASSIGN, token_kind::OR_ASSIGN, token_kind::XOR_ASSIGN, token_kind::LEFT_PAREN, token_kind::RIGHT_PAREN, token_kind::LEFT_BRACE, token_kind::RIGHT_BRACE, token_kind::LEFT_BRACKET, token_kind::RIGHT_BRACKET, token_kind::SEMICOLON, token_kind::COMMA, token_kind::DOT, token_kind::COLON, token_kind::QUESTION, token_kind::PLUS, token_kind::MINUS, token_kind::STAR, token_kind::SLASH, token_kind::PERCENT, token_kind::AMPERSAND, token_kind::BAR, token_kind::CARET, token_kind::TILDE, token_kind::BANG, token_kind::LESS, token_kind::GREATER, token_kind::ASSIGN };

	for ( int32_t i = 0; i < static_cast < int32_t > ( sizeof ( kinds ) / sizeof ( kinds [ 0 ] ) ); i++ ) {

		int32_t size = stock::length ( marks [ i ] );

		if ( from.at + size <= from.size && stock::bytes_equal ( from.letters + from.at, marks [ i ], size ) ) {

			made.kind = kinds [ i ];
			from.at += size;

			return;

		}

	}

	int32_t began = from.at;
	uint8_t lead = static_cast < uint8_t > ( from.letters [ from.at ] );

	from.at++;

	if ( lead >= 0xC0 )
		while ( from.at < from.size && ( static_cast < uint8_t > ( from.letters [ from.at ] ) & 0xC0 ) == 0x80 )
			from.at++;

	if ( lead >= 0x20 && lead < 0x7F )
		fail ( *from.report, spot { from.file, began }, "this character has no meaning here: %", slice { from.letters + began, from.at - began } );
	else
		fail ( *from.report, spot { from.file, began }, "this character has no meaning here" );

	made.kind = token_kind::BROKEN;

}

const char* shade::token_kind_text ( token_kind of ) {

	const char* names [ static_cast < int32_t > ( token_kind::COUNT ) ] = { "the end of the file", "a broken token", "a name", "a number", "a number", "a text", "(", ")", "{", "}", "[", "]", ";", ",", ".", ":", "?", "+", "-", "*", "/", "%", "&", "|", "^", "~", "!", "<", ">", "<=", ">=", "==", "!=", "&&", "||", "<<", ">>", "++", "--", "=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>=", "struct", "uniform", "const", "option", "import", "if", "else", "for", "while", "do", "break", "continue", "return", "discard", "true", "false", "vertex", "pixel", "compute", "out", "inout" };

	return names [ static_cast < int32_t > ( of ) ];

}