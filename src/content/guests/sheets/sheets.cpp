#include "content/guests/sheets/sheets.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"

bool content::sheets_read ( const char* letters, int32_t size, sheet& out, stock::text& why ) {

	sheets_reader reader = { letters, size, 0, 0, 0, nullptr, out };

	out.letters.clear ( );
	out.nodes.clear ( );
	out.pages.clear ( );

	if ( size > SHEETS_SIZE_MOST ) {

		why = stock::text ( "it is larger than Lathe takes" );
		return false;

	}

	if ( size >= 3 && stock::bytes_equal ( letters, "\xEF\xBB\xBF", 3 ) )
		reader.at = 3;

	while ( reader.at < size && !reader.wrong ) {

		if ( sheets_letter ( reader, reader.at ) == '-' && sheets_letter ( reader, reader.at + 1 ) == '-' && sheets_letter ( reader, reader.at + 2 ) == '-' ) {

			sheets_page ( reader );
			continue;

		}

		while ( !sheets_ends ( reader, reader.at ) )
			reader.at++;

		reader.at++;

	}

	if ( !reader.wrong )
		return true;

	int32_t line = 1;

	for ( int32_t i = 0; i < stock::min ( reader.at, size ); i++ )
		line += letters [ i ] == '\n' ? 1 : 0;

	why = stock::writer ( ).add ( "line " ).number ( line ).add ( ": " ).add ( reader.wrong ).take ( );

	return false;

}

bool content::sheets_page ( sheets_reader& reader ) {

	sheet_page made;

	reader.at += 3;

	while ( !sheets_ends ( reader, reader.at ) ) {

		char letter = sheets_letter ( reader, reader.at );
		int32_t left = reader.size - reader.at;

		if ( letter == '!' && left > 3 && stock::bytes_equal ( reader.from + reader.at, "!u!", 3 ) )
			reader.at += 3 + stock::scan_number ( reader.from + reader.at + 3, left - 3, made.type ).used;
		else if ( letter == '&' )
			reader.at += 1 + stock::scan_number ( reader.from + reader.at + 1, left - 1, made.id ).used;
		else if ( letter == 's' && left >= 8 && stock::bytes_equal ( reader.from + reader.at, "stripped", 8 ) )
			made.stripped = true;

		while ( !sheets_ends ( reader, reader.at ) && sheets_letter ( reader, reader.at ) != ' ' )
			reader.at++;

		while ( sheets_letter ( reader, reader.at ) == ' ' )
			reader.at++;

	}

	made.root = sheets_add ( reader.out, SHEETS_NONE );
	reader.out.pages.push ( made );
	sheets_next ( reader );

	if ( reader.column >= 0 && !sheets_block ( reader, made.root ) )
		return false;

	return reader.column < 0 || sheets_fail ( reader, "a line stands further left than the ones above it" );

}

void content::sheets_next ( sheets_reader& reader ) {

	while ( reader.at < reader.size ) {

		while ( !sheets_ends ( reader, reader.at ) )
			reader.at++;

		reader.at = stock::min ( reader.at + 1, reader.size );

		int32_t start = reader.at;

		while ( sheets_letter ( reader, reader.at ) == ' ' )
			reader.at++;

		reader.column = reader.at - start;

		char letter = sheets_letter ( reader, reader.at );

		if ( sheets_ends ( reader, reader.at ) || letter == '#' || letter == '\r' )
			continue;

		if ( reader.column > 0 || !( letter == '-' || letter == '.' ) || sheets_letter ( reader, reader.at + 1 ) != letter || sheets_letter ( reader, reader.at + 2 ) != letter )
			return;

		break;

	}

	reader.column = -1;

}

bool content::sheets_fail ( sheets_reader& reader, const char* wrong ) {

	if ( !reader.wrong )
		reader.wrong = wrong;

	return false;

}

char content::sheets_letter ( const sheets_reader& reader, int32_t at ) {

	return at < reader.size ? reader.from [ at ] : '\0';

}

bool content::sheets_ends ( const sheets_reader& reader, int32_t at ) {

	return at >= reader.size || reader.from [ at ] == '\n';

}

bool content::sheets_dash ( const sheets_reader& reader ) {

	char after = sheets_letter ( reader, reader.at + 1 );

	return sheets_letter ( reader, reader.at ) == '-' && ( after == ' ' || after == '\r' || sheets_ends ( reader, reader.at + 1 ) );

}

bool content::sheets_block ( sheets_reader& reader, int32_t into ) {

	int32_t column = reader.column;
	bool list = sheets_dash ( reader );

	if ( ++reader.depth > SHEETS_DEEPEST )
		return sheets_fail ( reader, "it is nested deeper than Lathe follows" );

	reader.out.nodes [ into ].kind = list ? sheet_kind::LIST : sheet_kind::MAP;

	while ( reader.column == column && sheets_dash ( reader ) == list ) {

		if ( !list ) {

			if ( !sheets_entry ( reader, into, column ) )
				return false;

			continue;

		}

		int32_t made = sheets_add ( reader.out, into );

		reader.at++;
		reader.column++;

		while ( sheets_letter ( reader, reader.at ) == ' ' ) {

			reader.at++;
			reader.column++;

		}

		char first = sheets_letter ( reader, reader.at );
		bool nested = first != '{' && first != '[' && ( sheets_dash ( reader ) || sheets_colon ( reader ) >= 0 );

		if ( !( nested ? sheets_block ( reader, made ) : sheets_value ( reader, made, column, false ) ) )
			return false;

	}

	reader.depth--;

	return reader.column < column || ( reader.column == column && list ) || sheets_fail ( reader, "a line stands further right than its place" );

}

bool content::sheets_entry ( sheets_reader& reader, int32_t into, int32_t column ) {

	int32_t colon = sheets_colon ( reader );

	if ( colon < 0 )
		return sheets_fail ( reader, "a name with a colon belongs here" );

	int32_t made = sheets_add ( reader.out, into );
	int32_t from = reader.out.letters.count ( );
	int32_t size = colon - reader.at;

	if ( sheets_letter ( reader, reader.at ) == '"' || sheets_letter ( reader, reader.at ) == '\'' ) {

		if ( !sheets_quoted ( reader, from, size ) )
			return false;

	} else {

		reader.out.letters.add ( reader.from + reader.at, size );

	}

	reader.out.nodes [ made ].key = from;
	reader.out.nodes [ made ].key_size = size;
	reader.at = colon + 1;

	while ( sheets_letter ( reader, reader.at ) == ' ' )
		reader.at++;

	return sheets_value ( reader, made, column, true );

}

bool content::sheets_value ( sheets_reader& reader, int32_t into, int32_t column, bool keyed ) {

	char first = sheets_letter ( reader, reader.at );
	int32_t from = reader.out.letters.count ( );
	int32_t size = 0;

	if ( first == '{' || first == '[' ) {

		if ( !sheets_flow ( reader, into ) )
			return false;

		sheets_next ( reader );
		return true;

	}

	if ( first == '"' || first == '\'' ) {

		if ( !sheets_quoted ( reader, from, size ) )
			return false;

		sheets_next ( reader );

	} else if ( first == '|' || first == '>' ) {

		sheets_standing ( reader, column, from, size );

	} else if ( sheets_ends ( reader, reader.at ) || first == '\r' || first == '#' ) {

		sheets_next ( reader );

		if ( reader.column > column || ( keyed && reader.column == column && sheets_dash ( reader ) ) )
			return sheets_block ( reader, into );

	} else {

		sheets_plain ( reader, column, from, size );

	}

	reader.out.nodes [ into ].text = from;
	reader.out.nodes [ into ].text_size = size;

	return true;

}

bool content::sheets_flow ( sheets_reader& reader, int32_t into ) {

	bool list = sheets_letter ( reader, reader.at ) == '[';
	char close = list ? ']' : '}';

	if ( ++reader.depth > SHEETS_DEEPEST )
		return sheets_fail ( reader, "it is nested deeper than Lathe follows" );

	reader.out.nodes [ into ].kind = list ? sheet_kind::LIST : sheet_kind::MAP;
	reader.at++;

	for ( ;; ) {

		if ( !sheets_flow_gap ( reader ) )
			return false;

		if ( sheets_letter ( reader, reader.at ) == close )
			break;

		int32_t made = sheets_add ( reader.out, into );

		for ( bool named = list; ; named = true ) {

			char first = sheets_letter ( reader, reader.at );
			int32_t from = reader.out.letters.count ( );
			int32_t size = 0;

			if ( named && ( first == '{' || first == '[' ) ) {

				if ( !sheets_flow ( reader, made ) )
					return false;

				break;

			}

			if ( first == '"' || first == '\'' ) {

				if ( !sheets_quoted ( reader, from, size ) )
					return false;

			} else {

				while ( reader.at < reader.size && !sheets_ends ( reader, reader.at ) ) {

					char letter = sheets_letter ( reader, reader.at );
					char after = sheets_letter ( reader, reader.at + 1 );

					if ( letter == ',' || letter == '}' || letter == ']' || ( !named && letter == ':' && ( after == ' ' || after == ',' || after == '}' || after == '\r' || after == '\n' ) ) )
						break;

					reader.out.letters.push ( letter );
					reader.at++;

				}

				sheets_fold ( reader, from );
				size = reader.out.letters.count ( ) - from;

			}

			sheet_node& node = reader.out.nodes [ made ];

			( named ? node.text : node.key ) = from;
			( named ? node.text_size : node.key_size ) = size;

			if ( !sheets_flow_gap ( reader ) )
				return false;

			if ( named )
				break;

			if ( sheets_letter ( reader, reader.at ) != ':' )
				return sheets_fail ( reader, "a name in braces needs a colon" );

			reader.at++;

			if ( !sheets_flow_gap ( reader ) )
				return false;

		}

		if ( !sheets_flow_gap ( reader ) )
			return false;

		if ( sheets_letter ( reader, reader.at ) == ',' )
			reader.at++;
		else if ( sheets_letter ( reader, reader.at ) != close )
			return sheets_fail ( reader, "a comma or a closing bracket belongs here" );

	}

	reader.at++;
	reader.depth--;

	return true;

}

bool content::sheets_flow_gap ( sheets_reader& reader ) {

	while ( reader.at < reader.size && ( reader.from [ reader.at ] == ' ' || reader.from [ reader.at ] == '\n' || reader.from [ reader.at ] == '\r' ) )
		reader.at++;

	return reader.at < reader.size || sheets_fail ( reader, "it ends before a bracket is closed" );

}

bool content::sheets_quoted ( sheets_reader& reader, int32_t& from, int32_t& size ) {

	char quote = reader.from [ reader.at++ ];

	from = reader.out.letters.count ( );

	while ( reader.at < reader.size ) {

		char letter = reader.from [ reader.at++ ];

		if ( letter == quote && quote == '\'' && sheets_letter ( reader, reader.at ) == '\'' ) {

			reader.out.letters.push ( letter );
			reader.at++;

		} else if ( letter == quote ) {

			size = reader.out.letters.count ( ) - from;
			return true;

		} else if ( letter == '\\' && quote == '"' ) {

			if ( !sheets_escape ( reader ) )
				return false;

		} else if ( letter == '\n' ) {

			int32_t empty = 0;

			sheets_fold ( reader, from );

			while ( reader.at < reader.size && ( reader.from [ reader.at ] == ' ' || reader.from [ reader.at ] == '\n' || reader.from [ reader.at ] == '\r' ) )
				empty += reader.from [ reader.at++ ] == '\n' ? 1 : 0;

			reader.out.letters.push ( empty > 0 ? '\n' : ' ' );

			for ( int32_t i = 1; i < empty; i++ )
				reader.out.letters.push ( '\n' );

		} else {

			reader.out.letters.push ( letter );

		}

	}

	return sheets_fail ( reader, "it ends inside quotes" );

}

bool content::sheets_escape ( sheets_reader& reader ) {

	const char marks [ 12 ] = { 'n', 't', 'r', '0', 'a', 'b', 'e', 'f', 'v', '"', '\\', '/' };
	const char means [ 12 ] = { '\n', '\t', '\r', '\0', '\a', '\b', '\x1B', '\f', '\v', '"', '\\', '/' };
	char letter = sheets_letter ( reader, reader.at );
	int32_t digits = letter == 'x' ? 2 : letter == 'u' ? 4 : letter == 'U' ? 8 : 0;
	uint32_t code = 0;

	reader.at++;

	if ( letter == '\n' || letter == '\r' ) {

		while ( reader.at < reader.size && ( reader.from [ reader.at ] == ' ' || reader.from [ reader.at ] == '\n' ) )
			reader.at++;

		return true;

	}

	for ( int32_t i = 0; i < 12; i++ ) {

		if ( marks [ i ] != letter )
			continue;

		reader.out.letters.push ( means [ i ] );
		return true;

	}

	if ( letter == ' ' ) {

		reader.out.letters.push ( ' ' );
		return true;

	}

	if ( digits == 0 || reader.size - reader.at < digits || stock::scan_hex ( reader.from + reader.at, digits, code ).used != digits )
		return sheets_fail ( reader, "a backslash is followed by something it does not know" );

	reader.at += digits;

	if ( code >= 0xD800u && code < 0xDC00u && reader.size - reader.at >= 6 && reader.from [ reader.at ] == '\\' && reader.from [ reader.at + 1 ] == 'u' ) {

		uint32_t low = 0;

		if ( stock::scan_hex ( reader.from + reader.at + 2, 4, low ).used == 4 && low >= 0xDC00u && low < 0xE000u ) {

			code = 0x10000u + ( ( code - 0xD800u ) << 10 ) + ( low - 0xDC00u );
			reader.at += 6;

		}

	}

	if ( code > 0x10FFFFu || ( code >= 0xD800u && code < 0xE000u ) )
		code = 0xFFFDu;

	if ( code < 0x80u ) {

		reader.out.letters.push ( static_cast < char > ( code ) );

	} else {

		int32_t more = code < 0x800u ? 1 : code < 0x10000u ? 2 : 3;
		const uint32_t heads [ 4 ] = { 0u, 0xC0u, 0xE0u, 0xF0u };

		reader.out.letters.push ( static_cast < char > ( heads [ more ] | code >> ( more * 6 ) ) );

		for ( int32_t i = more - 1; i >= 0; i-- )
			reader.out.letters.push ( static_cast < char > ( 0x80u | ( code >> ( i * 6 ) & 0x3Fu ) ) );

	}

	return true;

}

void content::sheets_plain ( sheets_reader& reader, int32_t column, int32_t& from, int32_t& size ) {

	from = reader.out.letters.count ( );

	for ( ;; ) {

		while ( !sheets_ends ( reader, reader.at ) && !( sheets_letter ( reader, reader.at ) == ' ' && sheets_letter ( reader, reader.at + 1 ) == '#' ) )
			reader.out.letters.push ( reader.from [ reader.at++ ] );

		sheets_fold ( reader, from );
		sheets_next ( reader );

		if ( reader.column <= column )
			break;

		reader.out.letters.push ( ' ' );

	}

	size = reader.out.letters.count ( ) - from;

}

void content::sheets_standing ( sheets_reader& reader, int32_t column, int32_t& from, int32_t& size ) {

	bool folded = sheets_letter ( reader, reader.at ) == '>';
	bool bare = sheets_letter ( reader, reader.at + 1 ) == '-';
	int32_t margin = -1;

	from = reader.out.letters.count ( );

	while ( !sheets_ends ( reader, reader.at ) )
		reader.at++;

	while ( reader.at < reader.size ) {

		int32_t start = reader.at + 1;
		int32_t at = start;

		while ( sheets_letter ( reader, at ) == ' ' )
			at++;

		bool empty = sheets_ends ( reader, at ) || sheets_letter ( reader, at ) == '\r';

		if ( at >= reader.size || ( !empty && at - start <= column ) )
			break;

		if ( margin < 0 && !empty )
			margin = at - start;

		at = empty ? at : start + stock::min ( margin, at - start );

		while ( !sheets_ends ( reader, at ) )
			reader.out.letters.push ( reader.from [ at++ ] );

		if ( reader.out.letters.count ( ) > from && reader.out.letters.back ( ) == '\r' )
			reader.out.letters.pop ( );

		reader.out.letters.push ( folded && !empty ? ' ' : '\n' );
		reader.at = at;

	}

	while ( reader.out.letters.count ( ) > from && ( reader.out.letters.back ( ) == '\n' || reader.out.letters.back ( ) == ' ' ) )
		reader.out.letters.pop ( );

	if ( !bare )
		reader.out.letters.push ( '\n' );

	size = reader.out.letters.count ( ) - from;
	sheets_next ( reader );

}

int32_t content::sheets_colon ( const sheets_reader& reader ) {

	int32_t at = reader.at;
	char quote = sheets_letter ( reader, at );

	if ( quote == '"' || quote == '\'' ) {

		for ( at++; !sheets_ends ( reader, at ) && reader.from [ at ] != quote; at++ )
			at += reader.from [ at ] == '\\' && quote == '"' ? 1 : 0;

		at++;

		return sheets_letter ( reader, at ) == ':' ? at : SHEETS_NONE;

	}

	for ( ; !sheets_ends ( reader, at ); at++ ) {

		char after = sheets_letter ( reader, at + 1 );

		if ( reader.from [ at ] == ':' && ( after == ' ' || after == '\r' || sheets_ends ( reader, at + 1 ) ) )
			return at;

	}

	return SHEETS_NONE;

}

void content::sheets_fold ( sheets_reader& reader, int32_t start ) {

	stock::list < char >& letters = reader.out.letters;

	while ( letters.count ( ) > start && ( letters.back ( ) == ' ' || letters.back ( ) == '\r' ) )
		letters.pop ( );

}

int32_t content::sheets_add ( sheet& out, int32_t into ) {

	int32_t made = out.nodes.count ( );

	out.nodes.push ( sheet_node ( ) );

	if ( into < 0 )
		return made;

	int32_t last = out.nodes [ into ].last;

	( last < 0 ? out.nodes [ into ].first : out.nodes [ last ].next ) = made;
	out.nodes [ into ].last = made;

	return made;

}

int32_t content::sheets_child ( const sheet& in, int32_t node, const char* key ) {

	for ( int32_t at = node < 0 ? SHEETS_NONE : in.nodes [ node ].first; at >= 0; at = in.nodes [ at ].next )
		if ( sheets_named ( in, at, key ) )
			return at;

	return SHEETS_NONE;

}

int32_t content::sheets_under ( const sheet& in, int32_t node, const char* first, const char* second ) {

	return sheets_child ( in, sheets_child ( in, node, first ), second );

}

int32_t content::sheets_count ( const sheet& in, int32_t node ) {

	int32_t count = 0;

	for ( int32_t at = node < 0 ? SHEETS_NONE : in.nodes [ node ].first; at >= 0; at = in.nodes [ at ].next )
		count++;

	return count;

}

stock::text content::sheets_text ( const sheet& in, int32_t node ) {

	return node < 0 ? stock::text ( ) : stock::utf8_mended ( in.letters.data ( ) + in.nodes [ node ].text, in.nodes [ node ].text_size );

}

stock::text content::sheets_key ( const sheet& in, int32_t node ) {

	return node < 0 ? stock::text ( ) : stock::text ( in.letters.data ( ) + in.nodes [ node ].key, in.nodes [ node ].key_size );

}

bool content::sheets_named ( const sheet& in, int32_t node, const char* key ) {

	const sheet_node& one = in.nodes [ node ];

	return one.key_size == stock::length ( key ) && stock::bytes_equal ( in.letters.data ( ) + one.key, key, one.key_size );

}

double content::sheets_real ( const sheet& in, int32_t node, double otherwise ) {

	double value = otherwise;

	if ( node < 0 || in.nodes [ node ].text_size == 0 || !stock::scan_real ( in.letters.data ( ) + in.nodes [ node ].text, in.nodes [ node ].text_size, value ).fine || !stock::is_finite ( value ) )
		return otherwise;

	return value;

}

int64_t content::sheets_whole ( const sheet& in, int32_t node, int64_t otherwise ) {

	int64_t value = otherwise;

	if ( node < 0 || in.nodes [ node ].text_size == 0 || !stock::scan_number ( in.letters.data ( ) + in.nodes [ node ].text, in.nodes [ node ].text_size, value ).fine )
		return otherwise;

	return value;

}