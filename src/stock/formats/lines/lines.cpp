#include "stock/formats/lines/lines.h"
#include "stock/formats/json/json.h"
#include "stock/strings/utf/utf.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/math/scalar/scalar.h"

bool stock::lines_read ( const char* letters, int32_t size, lines_document& out ) {

	lines_reader reader;

	out.tokens.clear ( );
	out.lines.clear ( );
	out.letters.clear ( );
	out.problem = text ( );
	out.line = 0;
	out.column = 0;
	reader.letters = letters;
	reader.size = letters && size > 0 ? size : 0;
	reader.into = &out;

	if ( reader.size >= 3 && static_cast < uint8_t > ( letters [ 0 ] ) == 0xEF && static_cast < uint8_t > ( letters [ 1 ] ) == 0xBB && static_cast < uint8_t > ( letters [ 2 ] ) == 0xBF ) {

		reader.at = 3;
		reader.line_start = 3;

	}

	while ( reader.at < reader.size ) {

		int32_t first = out.tokens.count ( );

		while ( reader.at < reader.size ) {

			char letter = reader.letters [ reader.at ];

			if ( letter == ' ' || letter == '\t' ) {

				reader.at++;

				continue;

			}

			if ( letter == '\n' || letter == '\r' )
				break;

			if ( letter == '#' ) {

				while ( reader.at < reader.size && reader.letters [ reader.at ] != '\n' && reader.letters [ reader.at ] != '\r' )
					reader.at++;

				break;

			}

			lines_token token;

			if ( !lines_token_read ( reader, token ) )
				return false;

			out.tokens.push ( token );

		}

		if ( out.tokens.count ( ) > first )
			out.lines.push ( lines_line { first, out.tokens.count ( ) - first, reader.line } );

		if ( reader.at < reader.size && reader.letters [ reader.at ] == '\r' )
			reader.at++;

		if ( reader.at < reader.size && reader.letters [ reader.at ] == '\n' )
			reader.at++;

		reader.line++;
		reader.line_start = reader.at;

	}

	return true;

}

bool stock::lines_fail ( lines_reader& reader, const char* why ) {

	lines_document& into = *reader.into;
	int32_t column = 1;

	for ( int32_t i = reader.line_start; i < reader.at && i < reader.size; i++ )
		if ( ( static_cast < uint8_t > ( reader.letters [ i ] ) & 0xC0 ) != 0x80 )
			column++;

	into.problem = text ( why );
	into.line = reader.line;
	into.column = column;
	into.tokens.clear ( );
	into.lines.clear ( );
	into.letters.clear ( );

	return false;

}

bool stock::lines_word_letter ( char letter, bool first ) {

	bool start = ( letter >= 'a' && letter <= 'z' ) || ( letter >= 'A' && letter <= 'Z' ) || letter == '_';

	return first ? start : start || ( letter >= '0' && letter <= '9' ) || letter == '.' || letter == '-' || letter == '/' || letter == ':';

}

bool stock::lines_ends_token ( const lines_reader& reader, int32_t at ) {

	if ( at >= reader.size )
		return true;

	char letter = reader.letters [ at ];

	return letter == ' ' || letter == '\t' || letter == '\r' || letter == '\n';

}

bool stock::lines_token_read ( lines_reader& reader, lines_token& token ) {

	char letter = reader.letters [ reader.at ];

	if ( letter == '"' )
		return lines_text_read ( reader, token );

	if ( letter == '-' || ( letter >= '0' && letter <= '9' ) )
		return lines_number_read ( reader, token );

	if ( letter == '@' ) {

		int32_t start = reader.at + 1;
		int32_t end = start;

		while ( end < reader.size && reader.letters [ end ] >= '0' && reader.letters [ end ] <= '9' )
			end++;

		if ( end == start || end - start > LINES_REFERENCE_DIGITS || ( reader.letters [ start ] == '0' && end - start > 1 ) )
			return lines_fail ( reader, "a reference is @ and a whole number without leading zeros" );

		uint64_t value = 0;
		scanned read = scan_digits ( reader.letters + start, end - start, 0xFFFFFFFFFFFFFFFFull, value );

		if ( !read.fine || read.range || read.used != end - start )
			return lines_fail ( reader, "a reference is too large" );

		if ( !lines_ends_token ( reader, end ) ) {

			reader.at = end;

			return lines_fail ( reader, "tokens need space between them" );

		}

		token.kind = lines_kind::REFERENCE;
		token.reference = value;
		reader.at = end;

		return true;

	}

	if ( !lines_word_letter ( letter, true ) )
		return lines_fail ( reader, "a token cannot start with this character" );

	int32_t end = reader.at;

	while ( end < reader.size && lines_word_letter ( reader.letters [ end ], end == reader.at ) )
		end++;

	if ( !lines_ends_token ( reader, end ) ) {

		reader.at = end;

		return lines_fail ( reader, "tokens need space between them" );

	}

	int32_t size = end - reader.at;

	if ( ( size == 3 && reader.letters [ reader.at ] == 'i' && reader.letters [ reader.at + 1 ] == 'n' && reader.letters [ reader.at + 2 ] == 'f' ) || ( size == 3 && reader.letters [ reader.at ] == 'n' && reader.letters [ reader.at + 1 ] == 'a' && reader.letters [ reader.at + 2 ] == 'n' ) ) {

		token.kind = lines_kind::NUMBER;
		token.number = reader.letters [ reader.at ] == 'i' ? double_infinity : double_nan;
		reader.at = end;

		return true;

	}

	token.kind = lines_kind::WORD;
	token.text_from = reader.into->letters.count ( );
	token.text_size = size;
	reader.into->letters.add ( reader.letters + reader.at, size );
	reader.into->letters.push ( '\0' );
	reader.at = end;

	return true;

}

bool stock::lines_number_read ( lines_reader& reader, lines_token& token ) {

	int32_t start = reader.at;
	int32_t at = reader.at;
	bool fraction = false;

	auto digit = [ & ] ( int32_t where ) {

		return where < reader.size && reader.letters [ where ] >= '0' && reader.letters [ where ] <= '9';

	};

	if ( reader.letters [ at ] == '-' ) {

		at++;

		if ( at + 3 <= reader.size && reader.letters [ at ] == 'i' && reader.letters [ at + 1 ] == 'n' && reader.letters [ at + 2 ] == 'f' && lines_ends_token ( reader, at + 3 ) ) {

			token.kind = lines_kind::NUMBER;
			token.number = -double_infinity;
			reader.at = at + 3;

			return true;

		}

	}

	if ( !digit ( at ) ) {

		reader.at = at;

		return lines_fail ( reader, "a number needs a digit" );

	}

	if ( reader.letters [ at ] == '0' ) {

		at++;

		if ( digit ( at ) ) {

			reader.at = at;

			return lines_fail ( reader, "a number cannot start with 0 and go on" );

		}

	} else {

		while ( digit ( at ) )
			at++;

	}

	if ( at < reader.size && reader.letters [ at ] == '.' ) {

		at++;
		fraction = true;

		if ( !digit ( at ) ) {

			reader.at = at;

			return lines_fail ( reader, "a decimal point needs digits after it" );

		}

		while ( digit ( at ) )
			at++;

	}

	if ( at < reader.size && ( reader.letters [ at ] == 'e' || reader.letters [ at ] == 'E' ) ) {

		at++;
		fraction = true;

		if ( at < reader.size && ( reader.letters [ at ] == '+' || reader.letters [ at ] == '-' ) )
			at++;

		if ( !digit ( at ) ) {

			reader.at = at;

			return lines_fail ( reader, "an exponent needs digits" );

		}

		while ( digit ( at ) )
			at++;

	}

	if ( !lines_ends_token ( reader, at ) ) {

		reader.at = at;

		return lines_fail ( reader, "tokens need space between them" );

	}

	double value = 0.0;
	scanned read = scan_real ( reader.letters + start, at - start, value );

	if ( !read.fine || read.used != at - start || !is_finite ( value ) )
		return lines_fail ( reader, "the number is too large" );

	token.kind = lines_kind::NUMBER;
	token.number = value;

	if ( !fraction ) {

		int64_t whole = 0;
		scanned exact = scan_number ( reader.letters + start, at - start, whole );

		if ( exact.fine && !exact.range && exact.used == at - start ) {

			token.whole = true;
			token.integer = whole;

		}

	}

	reader.at = at;

	return true;

}

bool stock::lines_plain ( uint8_t letter ) {

	return letter >= 0x20 && letter < 0x80 && letter != '"' && letter != '\\';

}

bool stock::lines_text_read ( lines_reader& reader, lines_token& token ) {

	list < char >& letters = reader.into->letters;

	token.kind = lines_kind::TEXT;
	token.text_from = letters.count ( );
	reader.at++;

	auto four = [ & ] ( int32_t at, uint32_t& value ) {

		value = 0;

		if ( at + 4 > reader.size )
			return false;

		for ( int32_t i = 0; i < 4; i++ ) {

			int32_t digit = scan_hex_digit ( reader.letters [ at + i ] );

			if ( digit < 0 )
				return false;

			value = ( value << 4 ) | static_cast < uint32_t > ( digit );

		}

		return true;

	};

	while ( true ) {

		if ( reader.at >= reader.size || reader.letters [ reader.at ] == '\n' || reader.letters [ reader.at ] == '\r' )
			return lines_fail ( reader, "a text is never closed on its line" );

		int32_t plain = reader.at;

		while ( plain < reader.size && lines_plain ( static_cast < uint8_t > ( reader.letters [ plain ] ) ) )
			plain++;

		if ( plain > reader.at ) {

			letters.add ( reader.letters + reader.at, plain - reader.at );
			reader.at = plain;

			continue;

		}

		uint8_t letter = static_cast < uint8_t > ( reader.letters [ reader.at ] );

		if ( letter == '"' ) {

			reader.at++;

			break;

		}

		if ( letter < 0x20 )
			return lines_fail ( reader, "a text holds a control character" );

		if ( letter == '\\' ) {

			char kind = reader.at + 1 < reader.size ? reader.letters [ reader.at + 1 ] : 0;
			uint32_t code = 0;
			int32_t skip = 2;

			switch ( kind ) {

				case '"': code = '"'; break;
				case '\\': code = '\\'; break;
				case '/': code = '/'; break;
				case 'b': code = 0x08; break;
				case 'f': code = 0x0C; break;
				case 'n': code = 0x0A; break;
				case 'r': code = 0x0D; break;
				case 't': code = 0x09; break;

				case 'u': {

					uint32_t high = 0;
					uint32_t low = 0;

					if ( !four ( reader.at + 2, high ) || ( high >= 0xDC00 && high <= 0xDFFF ) )
						return lines_fail ( reader, "a \\u escape needs four hex digits and no lone surrogate" );

					code = high;
					skip = 6;

					if ( high >= 0xD800 && high <= 0xDBFF ) {

						if ( reader.at + 7 >= reader.size || reader.letters [ reader.at + 6 ] != '\\' || reader.letters [ reader.at + 7 ] != 'u' || !four ( reader.at + 8, low ) || low < 0xDC00 || low > 0xDFFF )
							return lines_fail ( reader, "a high surrogate comes without a low one" );

						code = 0x10000 + ( ( high - 0xD800 ) << 10 ) + ( low - 0xDC00 );
						skip = 12;

					}

					break;

				}

				default:
					return lines_fail ( reader, "this escape is not one the line format knows" );

			}

			char encoded [ 4 ] = { };

			letters.add ( encoded, utf8_write ( code, encoded ) );
			reader.at += skip;

			continue;

		}

		uint32_t code = 0;
		int32_t used = utf8_read ( reader.letters + reader.at, reader.size - reader.at, code );

		if ( used == 1 && code == UTF_REPLACEMENT && letter >= 0x80 )
			return lines_fail ( reader, "a text is not valid UTF-8" );

		letters.add ( reader.letters + reader.at, used );
		reader.at += used;

	}

	if ( !lines_ends_token ( reader, reader.at ) )
		return lines_fail ( reader, "tokens need space between them" );

	token.text_size = letters.count ( ) - token.text_from;
	letters.push ( '\0' );

	return true;

}

int32_t stock::lines_count ( const lines_document& document ) {

	return document.lines.count ( );

}

int32_t stock::lines_tokens ( const lines_document& document, int32_t line ) {

	return line >= 0 && line < document.lines.count ( ) ? document.lines [ line ].count : 0;

}

const stock::lines_token* stock::lines_token_at ( const lines_document& document, int32_t line, int32_t index ) {

	if ( index < 0 || index >= lines_tokens ( document, line ) )
		return nullptr;

	return &document.tokens [ document.lines [ line ].first + index ];

}

const char* stock::lines_letters ( const lines_document& document, const lines_token* token ) {

	if ( !token || ( token->kind != lines_kind::WORD && token->kind != lines_kind::TEXT ) )
		return nullptr;

	return document.letters.data ( ) + token->text_from;

}

bool stock::lines_word_is ( const lines_document& document, int32_t line, int32_t index, const char* word ) {

	const lines_token* token = lines_token_at ( document, line, index );

	return token && token->kind == lines_kind::WORD && word && equal ( document.letters.data ( ) + token->text_from, word );

}

bool stock::lines_whole ( const lines_document& document, int32_t line, int32_t index, int64_t least, int64_t most, int64_t& out ) {

	const lines_token* token = lines_token_at ( document, line, index );

	if ( !token || token->kind != lines_kind::NUMBER || !token->whole || token->integer < least || token->integer > most )
		return false;

	out = token->integer;

	return true;

}

bool stock::lines_real ( const lines_document& document, int32_t line, int32_t index, double least, double most, float& out ) {

	const lines_token* token = lines_token_at ( document, line, index );

	if ( !token || token->kind != lines_kind::NUMBER || !( token->number >= least && token->number <= most ) )
		return false;

	out = static_cast < float > ( token->number );

	return true;

}

bool stock::lines_words ( const lines_document& document, int32_t line, int32_t index, text& out ) {

	const lines_token* token = lines_token_at ( document, line, index );

	if ( !token || token->kind != lines_kind::TEXT )
		return false;

	out = text ( lines_letters ( document, token ), token->text_size );

	return true;

}

bool stock::lines_heads ( const lines_document& document, const char* kind ) {

	return lines_word_is ( document, 0, 0, "lathe" ) && lines_word_is ( document, 0, 1, kind );

}

int64_t stock::lines_version ( const lines_document& document ) {

	const lines_token* version = lines_token_at ( document, 0, 2 );

	return version && version->kind == lines_kind::NUMBER && version->whole && lines_tokens ( document, 0 ) == 3 ? version->integer : 0;

}

void stock::lines_space ( lines_writer& to ) {

	if ( to.started )
		to.out.letter ( ' ' );

	to.started = true;

}

void stock::lines_word ( lines_writer& to, const char* word ) {

	lines_space ( to );
	to.out.add ( word ? word : "_" );

}

void stock::lines_number ( lines_writer& to, double value ) {

	lines_space ( to );

	if ( is_nan ( value ) )
		to.out.add ( "nan" );
	else if ( is_infinite ( value ) )
		to.out.add ( value < 0.0 ? "-inf" : "inf" );
	else
		to.out.real ( value );

}

void stock::lines_number ( lines_writer& to, float value ) {

	lines_space ( to );

	if ( is_nan ( value ) )
		to.out.add ( "nan" );
	else if ( is_infinite ( value ) )
		to.out.add ( value < 0.0f ? "-inf" : "inf" );
	else
		to.out.real ( value );

}

void stock::lines_integer ( lines_writer& to, int64_t value ) {

	lines_space ( to );
	to.out.number ( value );

}

void stock::lines_text ( lines_writer& to, const char* value, int32_t size ) {

	lines_space ( to );
	json_escape ( to.out, value ? value : "", value ? ( size >= 0 ? size : length ( value ) ) : 0 );

}

void stock::lines_reference ( lines_writer& to, uint64_t id ) {

	lines_space ( to );
	to.out.letter ( '@' ).natural ( id );

}

void stock::lines_end ( lines_writer& to ) {

	to.out.letter ( '\n' );
	to.started = false;

}