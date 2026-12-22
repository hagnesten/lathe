#include "os/window/compose_file/compose_file.h"
#include "os/window/keysyms/keysyms.h"
#include "os/process/environment/environment.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/utf/utf.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/essentials/basics/basics.h"

constinit os::compose_files_state os::compose_files_now;

void os::compose_table_clear ( compose_table& into ) {

	into.nodes.clear ( );
	into.texts.clear ( );
	into.nodes.push ( compose_node ( ) );
	into.sequences = 0;
	into.refused = 0;
	into.files = 0;

}

bool os::compose_file_read ( compose_table& into, const stock::text& path, const compose_where& where, int32_t depth ) {

	int64_t size = 0;
	stock::list < uint8_t > bytes;

	if ( into.nodes.empty ( ) )
		compose_table_clear ( into );

	if ( depth > COMPOSE_FILE_DEPTH || path.empty ( ) || file_size ( path, size ) != file_error::NONE || size > COMPOSE_FILE_MOST || file_load ( path, bytes ) != file_error::NONE )
		return false;

	into.files++;
	compose_text_read ( into, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), where, depth );

	return true;

}

void os::compose_text_read ( compose_table& into, const char* letters, int32_t size, const compose_where& where, int32_t depth ) {

	int32_t at = 0;

	if ( into.nodes.empty ( ) )
		compose_table_clear ( into );

	while ( letters && at < size ) {

		int32_t end = at;

		while ( end < size && letters [ end ] != '\n' )
			end++;

		int32_t from = at;

		while ( from < end && ( letters [ from ] == ' ' || letters [ from ] == '\t' || letters [ from ] == '\r' ) )
			from++;

		const char* line = letters + from;
		int32_t size_left = end - from;
		bool included = size_left >= 7 && line [ 0 ] == 'i' && line [ 1 ] == 'n' && line [ 2 ] == 'c' && line [ 3 ] == 'l' && line [ 4 ] == 'u' && line [ 5 ] == 'd' && line [ 6 ] == 'e' && ( size_left == 7 || !compose_word ( line [ 7 ] ) );

		if ( included ) {

			if ( !compose_include ( into, line + 7, size_left - 7, where, depth ) )
				into.refused++;

		} else if ( from < end && letters [ from ] != '#' ) {

			if ( compose_line ( into, line, size_left, where, depth ) )
				into.sequences++;
			else
				into.refused++;

		}

		at = end + 1;

	}

}

bool os::compose_line ( compose_table& into, const char* line, int32_t size, const compose_where& where, int32_t depth ) {

	uint32_t keys [ COMPOSE_FILE_KEYS ] = { };
	int32_t count = 0;
	int32_t at = 0;

	while ( at < size && line [ at ] != ':' ) {

		char letter = line [ at ];

		if ( letter == ' ' || letter == '\t' || letter == '\r' ) {

			at++;

			continue;

		}

		if ( letter == '<' ) {

			int32_t end = at + 1;

			while ( end < size && line [ end ] != '>' )
				end++;

			if ( end >= size || count >= COMPOSE_FILE_KEYS )
				return false;

			uint32_t keysym = keysym_named ( line + at + 1, end - at - 1 );

			if ( keysym == 0 || keysym == KEYSYMS_NONE_LEFT )
				return false;

			keys [ count++ ] = keysym;
			at = end + 1;

			continue;

		}

		if ( letter != '!' && letter != '~' && !compose_word ( letter ) )
			return false;

		while ( at < size && ( line [ at ] == '!' || line [ at ] == '~' || compose_word ( line [ at ] ) ) )
			at++;

	}

	if ( count == 0 || at >= size )
		return false;

	stock::list < char > words;
	uint32_t result = 0;

	at++;

	while ( at < size && ( line [ at ] == ' ' || line [ at ] == '\t' ) )
		at++;

	if ( at < size && line [ at ] == '"' ) {

		at = compose_quoted ( line, size, at, words );

		if ( at < 0 )
			return false;

		while ( at < size && ( line [ at ] == ' ' || line [ at ] == '\t' ) )
			at++;

	}

	if ( at < size && compose_word ( line [ at ] ) ) {

		int32_t end = at;

		while ( end < size && compose_word ( line [ end ] ) )
			end++;

		result = keysym_named ( line + at, end - at );
		at = end;

		if ( result == 0 && words.empty ( ) )
			return false;

	}

	while ( at < size && ( line [ at ] == ' ' || line [ at ] == '\t' || line [ at ] == '\r' ) )
		at++;

	if ( at < size && line [ at ] != '#' )
		return false;

	if ( words.empty ( ) && result != 0 ) {

		char letters [ 4 ] = { };
		uint32_t code = keysym_letter ( result );

		if ( code != 0 )
			words.add ( letters, stock::utf8_write ( code, letters ) );

	}

	if ( words.empty ( ) || !stock::utf8_valid ( words.data ( ), words.count ( ) ) )
		return false;

	return compose_add ( into, keys, count, words.data ( ), words.count ( ), result );

}

bool os::compose_include ( compose_table& into, const char* line, int32_t size, const compose_where& where, int32_t depth ) {

	stock::list < char > written;
	stock::text path;
	int32_t at = 0;

	while ( at < size && ( line [ at ] == ' ' || line [ at ] == '\t' ) )
		at++;

	if ( at >= size || line [ at ] != '"' )
		return false;

	at = compose_quoted ( line, size, at, written );

	if ( at < 0 || !compose_expand ( written, where, path ) )
		return false;

	return compose_file_read ( into, path, where, depth + 1 );

}

bool os::compose_expand ( const stock::list < char >& written, const compose_where& where, stock::text& out ) {

	stock::list < char > made;

	out = stock::text ( );

	for ( int32_t i = 0; i < written.count ( ); i++ ) {

		if ( written [ i ] != '%' ) {

			made.push ( written [ i ] );

			continue;

		}

		if ( i + 1 >= written.count ( ) )
			return false;

		char kind = written [ ++i ];
		const stock::text* put = kind == 'H' ? &where.home : kind == 'L' ? &where.locale : kind == 'S' ? &where.system : nullptr;

		if ( kind == '%' ) {

			made.push ( '%' );

			continue;

		}

		if ( !put || put->empty ( ) )
			return false;

		made.add ( put->get ( ), put->size ( ) );

	}

	out = stock::text ( made.data ( ), made.count ( ) );

	return !out.empty ( );

}

int32_t os::compose_quoted ( const char* line, int32_t size, int32_t at, stock::list < char >& out ) {

	out.clear ( );
	at++;

	while ( at < size && line [ at ] != '"' ) {

		char letter = line [ at++ ];

		if ( letter != '\\' ) {

			out.push ( letter );

			continue;

		}

		if ( at >= size )
			return -1;

		char kind = line [ at++ ];
		uint32_t value = 0;
		int32_t digits = 0;

		if ( kind >= '0' && kind <= '7' ) {

			value = static_cast < uint32_t > ( kind - '0' );

			while ( digits < 2 && at < size && line [ at ] >= '0' && line [ at ] <= '7' ) {

				value = value * 8 + static_cast < uint32_t > ( line [ at++ ] - '0' );
				digits++;

			}

		} else if ( kind == 'x' || kind == 'X' ) {

			uint32_t one = 0;

			while ( digits < 2 && at < size && keysym_hex ( line + at, 1, one ) ) {

				value = value * 16 + one;
				at++;
				digits++;

			}

			if ( digits == 0 )
				return -1;

		} else {

			value = kind == 'n' ? '\n' : kind == 't' ? '\t' : kind == 'r' ? '\r' : static_cast < uint8_t > ( kind );

		}

		if ( value == 0 || value > 0xFFu )
			return -1;

		out.push ( static_cast < char > ( value ) );

	}

	return at < size ? at + 1 : -1;

}

bool os::compose_add ( compose_table& into, const uint32_t* keys, int32_t count, const char* letters, int32_t size, uint32_t result ) {

	int32_t node = 0;

	if ( into.nodes.empty ( ) )
		compose_table_clear ( into );

	for ( int32_t i = 0; i < count; i++ ) {

		if ( node != 0 && into.nodes [ node ].leaf ) {

			into.nodes [ node ].leaf = false;
			into.nodes [ node ].text_size = 0;
			into.nodes [ node ].result = 0;

		}

		int32_t child = compose_child ( into, node, keys [ i ] );

		if ( child < 0 ) {

			compose_node made;

			made.keysym = keys [ i ];
			made.next = into.nodes [ node ].first;
			child = into.nodes.count ( );
			into.nodes.push ( made );
			into.nodes [ node ].first = child;

		}

		node = child;

	}

	if ( into.nodes [ node ].first >= 0 )
		return false;

	compose_node& last = into.nodes [ node ];

	last.leaf = true;
	last.text_from = into.texts.count ( );
	last.text_size = size;
	last.result = result;
	into.texts.add ( letters, size );

	return true;

}

int32_t os::compose_child ( const compose_table& table, int32_t node, uint32_t keysym ) {

	if ( node < 0 || node >= table.nodes.count ( ) )
		return -1;

	for ( int32_t at = table.nodes [ node ].first; at >= 0; at = table.nodes [ at ].next )
		if ( table.nodes [ at ].keysym == keysym )
			return at;

	return -1;

}

bool os::compose_word ( char letter ) {

	return ( letter >= 'a' && letter <= 'z' ) || ( letter >= 'A' && letter <= 'Z' ) || ( letter >= '0' && letter <= '9' ) || letter == '_';

}

os::compose_where os::compose_where_now ( ) {

	compose_where made;

	environment_get ( "HOME", made.home );

	if ( !environment_get ( "XLOCALEDIR", made.system ) || made.system.empty ( ) )
		made.system = stock::text ( COMPOSE_FILE_SYSTEM );

	made.locale = compose_locale_file ( made.system, compose_locale_name ( ) );

	return made;

}

stock::text os::compose_locale_name ( ) {

	const char* names [ 3 ] = { "LC_ALL", "LC_CTYPE", "LANG" };
	stock::text found;

	for ( const char* name : names )
		if ( environment_get ( name, found ) && !found.empty ( ) )
			break;

	if ( found.empty ( ) || found == "C" || found == "POSIX" )
		return stock::text ( COMPOSE_FILE_LOCALE );

	return found;

}

stock::text os::compose_locale_file ( const stock::text& system, const stock::text& locale ) {

	stock::text named = locale;
	stock::text file;

	compose_listing ( stock::path_join ( system, stock::text ( "locale.alias" ) ), locale, false, named );

	if ( !compose_listing ( stock::path_join ( system, stock::text ( "compose.dir" ) ), named, true, file ) && !compose_listing ( stock::path_join ( system, stock::text ( "compose.dir" ) ), locale, true, file ) )
		return stock::text ( );

	return stock::path_join ( system, file );

}

bool os::compose_listing ( const stock::text& path, const stock::text& name, bool by_right, stock::text& out ) {

	stock::list < uint8_t > bytes;

	if ( name.empty ( ) || file_load ( path, bytes ) != file_error::NONE )
		return false;

	const char* letters = reinterpret_cast < const char* > ( bytes.data ( ) );
	int32_t size = bytes.count ( );
	int32_t at = 0;

	while ( at < size ) {

		int32_t end = at;
		int32_t parts [ 4 ] = { };
		int32_t found = 0;

		while ( end < size && letters [ end ] != '\n' )
			end++;

		for ( int32_t i = at; i < end && found < 4 && letters [ at ] != '#'; ) {

			while ( i < end && ( letters [ i ] == ' ' || letters [ i ] == '\t' || letters [ i ] == '\r' ) )
				i++;

			int32_t start = i;

			while ( i < end && letters [ i ] != ' ' && letters [ i ] != '\t' && letters [ i ] != '\r' )
				i++;

			if ( i > start ) {

				parts [ found++ ] = start;
				parts [ found++ ] = i - start;

			}

		}

		if ( found == 4 ) {

			int32_t left = parts [ 1 ] > 0 && letters [ parts [ 0 ] + parts [ 1 ] - 1 ] == ':' ? parts [ 1 ] - 1 : parts [ 1 ];
			const char* key = letters + ( by_right ? parts [ 2 ] : parts [ 0 ] );
			int32_t key_size = by_right ? parts [ 3 ] : left;

			if ( key_size == name.size ( ) && stock::text ( key, key_size ) == name ) {

				out = by_right ? stock::text ( letters + parts [ 0 ], left ) : stock::text ( letters + parts [ 2 ], parts [ 3 ] );

				return !out.empty ( );

			}

		}

		at = end + 1;

	}

	return false;

}

bool os::compose_files_load ( compose_table& into ) {

	compose_where where = compose_where_now ( );
	stock::text path;
	stock::text config;

	compose_table_clear ( into );

	if ( environment_get ( "XCOMPOSEFILE", path ) && !path.empty ( ) )
		return compose_file_read ( into, path, where, 0 );

	if ( !where.home.empty ( ) && file_exists ( stock::path_join ( where.home, stock::text ( ".XCompose" ) ) ) )
		return compose_file_read ( into, stock::path_join ( where.home, stock::text ( ".XCompose" ) ), where, 0 );

	if ( ( !environment_get ( "XDG_CONFIG_HOME", config ) || config.empty ( ) ) && !where.home.empty ( ) )
		config = stock::path_join ( where.home, stock::text ( ".config" ) );

	if ( !config.empty ( ) && file_exists ( stock::path_join ( config, stock::text ( "XCompose" ) ) ) )
		return compose_file_read ( into, stock::path_join ( config, stock::text ( "XCompose" ) ), where, 0 );

	return compose_file_read ( into, where.locale, where, 0 );

}

const os::compose_table* os::compose_files ( ) {

#if defined ( __linux__ )

	if ( !compose_files_now.tried ) {

		compose_files_now.tried = true;
		compose_files_now.table = stock::create < compose_table > ( stock::memory_tag::WINDOW );

		if ( compose_files_now.table )
			compose_files_load ( *compose_files_now.table );

	}

	return compose_files_now.table && compose_files_now.table->sequences > 0 ? compose_files_now.table : nullptr;

#else

	return nullptr;

#endif

}

void os::compose_files_forget ( ) {

	if ( compose_files_now.table )
		stock::destroy ( compose_files_now.table );

	compose_files_now.table = nullptr;
	compose_files_now.tried = false;

}

int32_t os::compose_type ( const compose_table* table, compose_state& state, uint32_t keysym, stock::list < uint32_t >& out ) {

	out.clear ( );

	if ( state.count == 0 && state.node == 0 ) {

		int32_t child = table ? compose_child ( *table, 0, keysym ) : -1;
		bool started = keysym == COMPOSE_MULTI || compose_dead_key ( keysym );

		if ( child < 0 && !started )
			return COMPOSE_PASS;

		if ( child >= 0 && table->nodes [ child ].leaf ) {

			const compose_node& done = table->nodes [ child ];

			for ( int32_t at = 0; at < done.text_size; ) {

				uint32_t code = 0;

				at += stock::utf8_read ( table->texts.data ( ) + done.text_from + at, done.text_size - at, code );
				out.push ( code );

			}

			return out.count ( );

		}

		state.node = child >= 0 ? child : -1;
		compose_spill ( state, keysym );

		return 0;

	}

	if ( compose_modifier ( keysym ) )
		return 0;

	compose_spill ( state, keysym );

	if ( state.node > 0 ) {

		int32_t child = compose_child ( *table, state.node, keysym );

		if ( child >= 0 && table->nodes [ child ].leaf ) {

			const compose_node& done = table->nodes [ child ];

			for ( int32_t at = 0; at < done.text_size; ) {

				uint32_t code = 0;

				at += stock::utf8_read ( table->texts.data ( ) + done.text_from + at, done.text_size - at, code );
				out.push ( code );

			}

			compose_reset ( state );

			return out.count ( );

		}

		if ( child >= 0 ) {

			state.node = child;

			return 0;

		}

		state.node = -1;

	}

	out = state.waiting;
	state.waiting.clear ( );

	if ( state.count == 0 )
		compose_reset ( state );

	return out.count ( );

}

void os::compose_spill ( compose_state& state, uint32_t keysym ) {

	uint32_t made [ COMPOSE_OUT ] = { };
	int32_t node = state.node;
	stock::list < uint32_t > waiting = stock::move ( state.waiting );
	int32_t given = compose_feed ( state, keysym, made );

	state.node = node;
	state.waiting = stock::move ( waiting );

	if ( given == COMPOSE_PASS ) {

		uint32_t letter = keysym_letter ( keysym );

		if ( letter != 0 )
			state.waiting.push ( letter );

		return;

	}

	for ( int32_t i = 0; i < given && i < COMPOSE_OUT; i++ )
		state.waiting.push ( made [ i ] );

}