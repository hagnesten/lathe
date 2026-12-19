#include "os/window/keymaps/keymaps.h"
#include "os/window/keysyms/keysyms.h"
#include "stock/essentials/basics/basics.h"

bool os::keymap_read ( const char* letters, int64_t size, keymap& out ) {

	keymap_reader reader;

	out = keymap ( );

	if ( !letters || size <= 0 || size > 0x7FFFFFF0ll )
		return false;

	reader.letters = letters;
	reader.size = static_cast < int32_t > ( size );
	keymap_tokens ( reader );

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		for ( int32_t at = 0; at < reader.tokens.count ( ); at++ ) {

			if ( !keymap_is ( reader, at, KEYMAPS_WORD, pass == 0 ? "xkb_keycodes" : "xkb_symbols" ) )
				continue;

			int32_t open = at + 1;

			while ( open < reader.tokens.count ( ) && !keymap_mark ( reader, open, '{' ) && !keymap_mark ( reader, open, ';' ) )
				open++;

			if ( !keymap_mark ( reader, open, '{' ) )
				continue;

			int32_t end = keymap_close ( reader, open );

			if ( pass == 0 )
				keymap_codes ( reader, open + 1, end );
			else
				keymap_symbols ( reader, open + 1, end, out );

			at = end;

		}

	}

	return out.most >= out.least && !out.keysyms.empty ( );

}

void os::keymap_tokens ( keymap_reader& reader ) {

	const char* letters = reader.letters;
	int32_t size = reader.size;
	int32_t at = 0;

	reader.tokens.clear ( );

	while ( at < size ) {

		char letter = letters [ at ];
		char next = at + 1 < size ? letters [ at + 1 ] : 0;
		keymap_token made;

		if ( letter == ' ' || letter == '\t' || letter == '\r' || letter == '\n' || letter == 0 ) {

			at++;

			continue;

		}

		if ( ( letter == '/' && next == '/' ) || letter == '#' ) {

			while ( at < size && letters [ at ] != '\n' )
				at++;

			continue;

		}

		if ( letter == '/' && next == '*' ) {

			at += 2;

			while ( at < size && !( letters [ at ] == '*' && at + 1 < size && letters [ at + 1 ] == '/' ) )
				at++;

			at += 2;

			continue;

		}

		if ( letter == '"' || letter == '<' ) {

			char shut = letter == '"' ? '"' : '>';
			int32_t end = at + 1;

			while ( end < size && letters [ end ] != shut && letters [ end ] != '\n' )
				end += letters [ end ] == '\\' && end + 1 < size ? 2 : 1;

			made.kind = letter == '"' ? KEYMAPS_TEXT : KEYMAPS_NAME;
			made.from = at + 1;
			made.size = stock::min ( end, size ) - at - 1;
			reader.tokens.push ( made );
			at = end + 1;

			continue;

		}

		bool word = ( letter >= 'a' && letter <= 'z' ) || ( letter >= 'A' && letter <= 'Z' ) || letter == '_';
		bool number = letter >= '0' && letter <= '9';

		if ( word || number ) {

			int32_t end = at + 1;

			while ( end < size && ( ( letters [ end ] >= 'a' && letters [ end ] <= 'z' ) || ( letters [ end ] >= 'A' && letters [ end ] <= 'Z' ) || ( letters [ end ] >= '0' && letters [ end ] <= '9' ) || letters [ end ] == '_' ) )
				end++;

			made.kind = word ? KEYMAPS_WORD : KEYMAPS_NUMBER;
			made.from = at;
			made.size = end - at;
			reader.tokens.push ( made );
			at = end;

			continue;

		}

		made.kind = KEYMAPS_MARK;
		made.from = at;
		made.size = 1;
		reader.tokens.push ( made );
		at++;

	}

}

bool os::keymap_is ( const keymap_reader& reader, int32_t at, int32_t kind, const char* words ) {

	if ( at < 0 || at >= reader.tokens.count ( ) || reader.tokens [ at ].kind != kind )
		return false;

	const keymap_token& one = reader.tokens [ at ];

	if ( stock::length ( words ) != one.size )
		return false;

	for ( int32_t i = 0; i < one.size; i++ )
		if ( stock::lower ( reader.letters [ one.from + i ] ) != stock::lower ( words [ i ] ) )
			return false;

	return true;

}

bool os::keymap_mark ( const keymap_reader& reader, int32_t at, char mark ) {

	return at >= 0 && at < reader.tokens.count ( ) && reader.tokens [ at ].kind == KEYMAPS_MARK && reader.letters [ reader.tokens [ at ].from ] == mark;

}

int32_t os::keymap_close ( const keymap_reader& reader, int32_t at ) {

	int32_t depth = 0;

	for ( int32_t i = at; i < reader.tokens.count ( ); i++ ) {

		if ( keymap_mark ( reader, i, '{' ) || keymap_mark ( reader, i, '[' ) || keymap_mark ( reader, i, '(' ) )
			depth++;
		else if ( keymap_mark ( reader, i, '}' ) || keymap_mark ( reader, i, ']' ) || keymap_mark ( reader, i, ')' ) )
			depth--;

		if ( depth <= 0 )
			return i;

	}

	return reader.tokens.count ( );

}

int32_t os::keymap_number ( const keymap_reader& reader, int32_t at ) {

	if ( at < 0 || at >= reader.tokens.count ( ) || reader.tokens [ at ].kind != KEYMAPS_NUMBER )
		return -1;

	const keymap_token& one = reader.tokens [ at ];
	int64_t value = 0;

	for ( int32_t i = 0; i < one.size; i++ ) {

		char letter = reader.letters [ one.from + i ];

		if ( letter < '0' || letter > '9' || value > KEYMAPS_CODE_MOST )
			return -1;

		value = value * 10 + ( letter - '0' );

	}

	return value <= KEYMAPS_CODE_MOST ? static_cast < int32_t > ( value ) : -1;

}

int32_t os::keymap_find ( const keymap_reader& reader, int32_t at ) {

	if ( at < 0 || at >= reader.tokens.count ( ) || reader.tokens [ at ].kind != KEYMAPS_NAME )
		return -1;

	const keymap_token& one = reader.tokens [ at ];

	for ( const keymap_code& code : reader.codes ) {

		bool same = code.name.size ( ) == one.size;

		for ( int32_t i = 0; same && i < one.size; i++ )
			same = code.name [ i ] == reader.letters [ one.from + i ];

		if ( same )
			return code.code;

	}

	return -1;

}

void os::keymap_codes ( keymap_reader& reader, int32_t from, int32_t end ) {

	for ( int32_t at = from; at < end; at++ ) {

		bool named = reader.tokens [ at ].kind == KEYMAPS_NAME && keymap_mark ( reader, at + 1, '=' );
		bool alias = keymap_is ( reader, at, KEYMAPS_WORD, "alias" ) && reader.tokens [ at + 1 < end ? at + 1 : at ].kind == KEYMAPS_NAME && keymap_mark ( reader, at + 2, '=' );
		int32_t code = named ? keymap_number ( reader, at + 2 ) : alias ? keymap_find ( reader, at + 3 ) : -1;

		if ( code >= 0 ) {

			const keymap_token& name = reader.tokens [ named ? at : at + 1 ];
			keymap_code made;

			made.name = stock::text ( reader.letters + name.from, name.size );
			made.code = code;
			reader.codes.push ( stock::move ( made ) );

		}

		while ( at < end && !keymap_mark ( reader, at, ';' ) ) {

			if ( keymap_mark ( reader, at, '{' ) )
				at = keymap_close ( reader, at );

			at++;

		}

	}

}

void os::keymap_symbols ( keymap_reader& reader, int32_t from, int32_t end, keymap& out ) {

	stock::list < int32_t > codes;
	stock::list < uint32_t > rows;

	for ( int32_t at = from; at < end; at++ ) {

		if ( keymap_mark ( reader, at, '{' ) ) {

			at = keymap_close ( reader, at );

			continue;

		}

		if ( !keymap_is ( reader, at, KEYMAPS_WORD, "key" ) || !keymap_mark ( reader, at + 2, '{' ) )
			continue;

		int32_t code = keymap_find ( reader, at + 1 );
		int32_t shut = keymap_close ( reader, at + 2 );
		uint32_t levels [ KEYMAPS_LEVELS ] = { };

		keymap_key ( reader, at + 3, stock::min ( shut, end ), levels );
		at = shut;

		if ( code < 0 || ( levels [ 0 ] == 0 && levels [ 1 ] == 0 && levels [ 2 ] == 0 && levels [ 3 ] == 0 ) )
			continue;

		codes.push ( code );
		rows.add ( levels, KEYMAPS_LEVELS );

	}

	if ( codes.empty ( ) )
		return;

	int32_t least = out.most >= out.least ? out.least : codes [ 0 ];
	int32_t most = out.most >= out.least ? out.most : codes [ 0 ];

	for ( int32_t code : codes ) {

		least = stock::min ( least, code );
		most = stock::max ( most, code );

	}

	stock::list < uint32_t > made;

	made.fill ( ( most - least + 1 ) * KEYMAPS_PER, 0 );

	for ( int32_t code = out.least; code <= out.most; code++ )
		for ( int32_t i = 0; i < KEYMAPS_PER; i++ )
			made [ ( code - least ) * KEYMAPS_PER + i ] = out.keysyms [ ( code - out.least ) * KEYMAPS_PER + i ];

	for ( int32_t k = 0; k < codes.count ( ); k++ ) {

		uint32_t* row = made.data ( ) + ( codes [ k ] - least ) * KEYMAPS_PER;
		const uint32_t* levels = rows.data ( ) + k * KEYMAPS_LEVELS;

		row [ 0 ] = levels [ 0 ];
		row [ 1 ] = levels [ 1 ];
		row [ 4 ] = levels [ 2 ];
		row [ 5 ] = levels [ 3 ];

	}

	out.least = least;
	out.most = most;
	out.keysyms = stock::move ( made );

}

void os::keymap_key ( keymap_reader& reader, int32_t from, int32_t end, uint32_t* levels ) {

	int32_t bare = 0;
	bool taken = false;
	int32_t at = from;

	while ( at < end ) {

		if ( keymap_mark ( reader, at, '[' ) ) {

			int32_t shut = keymap_close ( reader, at );

			if ( bare == 0 && !taken ) {

				keymap_levels ( reader, at + 1, stock::min ( shut, end ), levels );
				taken = true;

			}

			bare++;
			at = shut + 1;

			continue;

		}

		if ( reader.tokens [ at ].kind == KEYMAPS_WORD && ( keymap_mark ( reader, at + 1, '[' ) || keymap_mark ( reader, at + 1, '=' ) ) ) {

			bool symbols = keymap_is ( reader, at, KEYMAPS_WORD, "symbols" );
			int32_t group = 1;
			int32_t value = at + 1;

			if ( keymap_mark ( reader, at + 1, '[' ) ) {

				int32_t shut = keymap_close ( reader, at + 1 );

				group = 0;

				for ( int32_t i = at + 2; i < shut; i++ ) {

					const keymap_token& one = reader.tokens [ i ];

					if ( one.kind == KEYMAPS_NUMBER )
						group = keymap_number ( reader, i );
					else if ( one.kind == KEYMAPS_WORD && one.size == 6 && reader.letters [ one.from + 5 ] >= '1' && reader.letters [ one.from + 5 ] <= '8' )
						group = reader.letters [ one.from + 5 ] - '0';

				}

				value = shut + 1;

			}

			if ( !keymap_mark ( reader, value, '=' ) ) {

				at = value;

				continue;

			}

			value++;

			if ( keymap_mark ( reader, value, '[' ) ) {

				int32_t shut = keymap_close ( reader, value );

				if ( symbols && group == 1 && !taken ) {

					keymap_levels ( reader, value + 1, stock::min ( shut, end ), levels );
					taken = true;

				}

				at = shut + 1;

				continue;

			}

			at = value + 1;

			continue;

		}

		if ( keymap_mark ( reader, at, '{' ) || keymap_mark ( reader, at, '(' ) ) {

			at = keymap_close ( reader, at ) + 1;

			continue;

		}

		at++;

	}

}

void os::keymap_levels ( const keymap_reader& reader, int32_t from, int32_t end, uint32_t* levels ) {

	int32_t level = 0;
	bool seen = false;

	for ( int32_t at = from; at < end && level < KEYMAPS_LEVELS; at++ ) {

		if ( keymap_mark ( reader, at, ',' ) ) {

			level++;
			seen = false;

			continue;

		}

		if ( keymap_mark ( reader, at, '{' ) ) {

			int32_t shut = keymap_close ( reader, at );

			if ( !seen && at + 1 < shut )
				levels [ level ] = keymap_symbol ( reader, at + 1 );

			seen = true;
			at = shut;

			continue;

		}

		if ( !seen ) {

			levels [ level ] = keymap_symbol ( reader, at );
			seen = true;

		}

	}

}

uint32_t os::keymap_symbol ( const keymap_reader& reader, int32_t at ) {

	if ( at < 0 || at >= reader.tokens.count ( ) )
		return 0;

	const keymap_token& one = reader.tokens [ at ];
	const char* letters = reader.letters + one.from;

	if ( one.kind == KEYMAPS_WORD ) {

		uint32_t found = keysym_named ( letters, one.size );

		return found == KEYSYMS_NONE_LEFT ? 0 : found;

	}

	if ( one.kind != KEYMAPS_NUMBER )
		return 0;

	if ( one.size == 1 )
		return static_cast < uint32_t > ( letters [ 0 ] );

	if ( one.size > 2 && letters [ 0 ] == '0' && ( letters [ 1 ] == 'x' || letters [ 1 ] == 'X' ) )
		return keysym_named ( letters, one.size );

	uint32_t value = 0;

	for ( int32_t i = 0; i < one.size; i++ ) {

		if ( letters [ i ] < '0' || letters [ i ] > '9' || value > 0x1FFFFFFu )
			return 0;

		value = value * 10 + static_cast < uint32_t > ( letters [ i ] - '0' );

	}

	return value;

}

const uint32_t* os::keymap_row ( const keymap& map, uint32_t code ) {

	if ( map.most < map.least || code < static_cast < uint32_t > ( map.least ) || code > static_cast < uint32_t > ( map.most ) )
		return nullptr;

	int64_t at = static_cast < int64_t > ( code - static_cast < uint32_t > ( map.least ) ) * KEYMAPS_PER;

	return at + KEYMAPS_PER <= map.keysyms.count ( ) ? map.keysyms.data ( ) + at : nullptr;

}

uint32_t os::keymap_typed ( const keymap& map, uint32_t code, uint32_t state ) {

	const uint32_t* row = keymap_row ( map, code );

	return row ? keysym_typed ( row, KEYMAPS_PER, state ) : 0;

}

uint32_t os::keymap_keysym ( const keymap& map, uint32_t code, uint32_t state ) {

	const uint32_t* row = keymap_row ( map, code );

	return row ? keysym_pick ( row, KEYMAPS_PER, state ) : 0;

}