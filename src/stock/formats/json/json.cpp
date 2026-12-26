#include "stock/formats/json/json.h"
#include "stock/strings/utf/utf.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/essentials/basics/basics.h"

bool stock::json_read ( const char* letters, int32_t size, json_document& out, const json_options& options ) {

	json_reader reader;

	out.nodes.clear ( );
	out.letters.clear ( );
	out.problem = text ( );
	out.line = 0;
	out.column = 0;
	reader.letters = letters;
	reader.size = letters && size > 0 ? size : 0;
	reader.options = options;
	reader.into = &out;

	if ( reader.size >= 3 && static_cast < uint8_t > ( letters [ 0 ] ) == 0xEF && static_cast < uint8_t > ( letters [ 1 ] ) == 0xBB && static_cast < uint8_t > ( letters [ 2 ] ) == 0xBF )
		reader.at = 3;

	int32_t root = JSON_NO_NODE;

	if ( !json_skip ( reader ) || !json_value ( reader, root ) || !json_skip ( reader ) )
		return false;

	if ( reader.at < reader.size )
		return json_fail ( reader, "more follows the value" );

	return true;

}

bool stock::json_fail ( json_reader& reader, const char* why ) {

	json_document& into = *reader.into;
	int32_t line = 1;
	int32_t column = 1;

	for ( int32_t i = 0; i < reader.at && i < reader.size; i++ ) {

		if ( reader.letters [ i ] == '\n' ) {

			line++;
			column = 1;

		} else if ( ( static_cast < uint8_t > ( reader.letters [ i ] ) & 0xC0 ) != 0x80 ) {

			column++;

		}

	}

	into.problem = text ( why );
	into.line = line;
	into.column = column;
	into.nodes.clear ( );
	into.letters.clear ( );

	return false;

}

bool stock::json_skip ( json_reader& reader ) {

	while ( reader.at < reader.size ) {

		char letter = reader.letters [ reader.at ];

		if ( letter == ' ' || letter == '\t' || letter == '\n' || letter == '\r' ) {

			reader.at++;

			continue;

		}

		if ( letter != '/' || !reader.options.comments || reader.at + 1 >= reader.size )
			return true;

		char second = reader.letters [ reader.at + 1 ];

		if ( second == '/' ) {

			while ( reader.at < reader.size && reader.letters [ reader.at ] != '\n' )
				reader.at++;

			continue;

		}

		if ( second != '*' )
			return true;

		int32_t start = reader.at;

		reader.at += 2;

		while ( reader.at + 1 < reader.size && !( reader.letters [ reader.at ] == '*' && reader.letters [ reader.at + 1 ] == '/' ) )
			reader.at++;

		if ( reader.at + 1 >= reader.size ) {

			reader.at = start;

			return json_fail ( reader, "a comment is never closed" );

		}

		reader.at += 2;

	}

	return true;

}

bool stock::json_value ( json_reader& reader, int32_t& made ) {

	if ( reader.at >= reader.size )
		return json_fail ( reader, "a value is missing" );

	char letter = reader.letters [ reader.at ];
	json_document& into = *reader.into;

	switch ( letter ) {

		case '{':
		case '[': {

			if ( reader.depth >= reader.options.depth_most )
				return json_fail ( reader, "the values nest too deeply" );

			made = json_add ( into, letter == '{' ? json_kind::OBJECT : json_kind::LIST );
			reader.depth++;

			bool fine = json_container ( reader, made, letter == '{' );

			reader.depth--;

			return fine;

		}

		case '"': {

			int32_t from = 0;
			int32_t size = 0;

			if ( !json_string ( reader, from, size ) )
				return false;

			made = json_add ( into, json_kind::TEXT );
			into.nodes [ made ].text_from = from;
			into.nodes [ made ].text_size = size;

			return true;

		}

		case 't':
		case 'f':

			if ( !json_word ( reader, letter == 't' ? "true" : "false" ) )
				return false;

			made = json_add ( into, json_kind::TRUTH );
			into.nodes [ made ].truth = letter == 't';

			return true;

		case 'n':

			if ( !json_word ( reader, "null" ) )
				return false;

			made = json_add ( into, json_kind::NOTHING );

			return true;

		default: {

			if ( letter != '-' && !( letter >= '0' && letter <= '9' ) )
				return json_fail ( reader, "this is not the start of a value" );

			json_node number;

			if ( !json_number ( reader, number ) )
				return false;

			made = json_add ( into, json_kind::NUMBER );
			into.nodes [ made ].number = number.number;
			into.nodes [ made ].integer = number.integer;
			into.nodes [ made ].whole = number.whole;

			return true;

		}

	}

}

bool stock::json_word ( json_reader& reader, const char* word ) {

	int32_t size = length ( word );

	for ( int32_t i = 0; i < size; i++ )
		if ( reader.at + i >= reader.size || reader.letters [ reader.at + i ] != word [ i ] )
			return json_fail ( reader, "this word is not true, false or null" );

	reader.at += size;

	if ( reader.at < reader.size ) {

		char after = reader.letters [ reader.at ];

		if ( ( after >= 'a' && after <= 'z' ) || ( after >= 'A' && after <= 'Z' ) || ( after >= '0' && after <= '9' ) || after == '_' )
			return json_fail ( reader, "this word is not true, false or null" );

	}

	return true;

}

bool stock::json_string ( json_reader& reader, int32_t& from, int32_t& size ) {

	list < char >& letters = reader.into->letters;

	from = letters.count ( );
	reader.at++;

	while ( true ) {

		if ( reader.at >= reader.size )
			return json_fail ( reader, "a string is never closed" );

		uint8_t letter = static_cast < uint8_t > ( reader.letters [ reader.at ] );

		if ( letter == '"' ) {

			reader.at++;

			break;

		}

		if ( letter < 0x20 )
			return json_fail ( reader, "a string holds a control character" );

		if ( letter == '\\' ) {

			uint32_t code = 0;
			char encoded [ 4 ] = { };

			if ( !json_escape_read ( reader, code ) )
				return false;

			letters.add ( encoded, utf8_write ( code, encoded ) );

			continue;

		}

		uint32_t code = 0;
		int32_t used = utf8_read ( reader.letters + reader.at, reader.size - reader.at, code );

		if ( used == 1 && code == UTF_REPLACEMENT && letter >= 0x80 )
			return json_fail ( reader, "a string is not valid UTF-8" );

		letters.add ( reader.letters + reader.at, used );
		reader.at += used;

	}

	size = letters.count ( ) - from;
	letters.push ( '\0' );

	return true;

}

bool stock::json_escape_read ( json_reader& reader, uint32_t& code ) {

	if ( reader.at + 1 >= reader.size )
		return json_fail ( reader, "a string is never closed" );

	char kind = reader.letters [ reader.at + 1 ];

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

			uint32_t first = 0;

			if ( !four ( reader.at + 2, first ) )
				return json_fail ( reader, "a \\u escape needs four hex digits" );

			if ( first >= 0xDC00 && first <= 0xDFFF )
				return json_fail ( reader, "a low surrogate comes without a high one" );

			if ( first >= 0xD800 && first <= 0xDBFF ) {

				uint32_t second = 0;

				if ( reader.at + 7 >= reader.size || reader.letters [ reader.at + 6 ] != '\\' || reader.letters [ reader.at + 7 ] != 'u' || !four ( reader.at + 8, second ) || second < 0xDC00 || second > 0xDFFF )
					return json_fail ( reader, "a high surrogate comes without a low one" );

				code = 0x10000 + ( ( first - 0xD800 ) << 10 ) + ( second - 0xDC00 );
				reader.at += 12;

				return true;

			}

			code = first;
			reader.at += 6;

			return true;

		}

		default:
			return json_fail ( reader, "this escape is not one JSON knows" );

	}

	reader.at += 2;

	return true;

}

bool stock::json_number ( json_reader& reader, json_node& node ) {

	int32_t start = reader.at;
	int32_t at = reader.at;
	bool fraction = false;

	auto digit = [ & ] ( int32_t where ) {

		return where < reader.size && reader.letters [ where ] >= '0' && reader.letters [ where ] <= '9';

	};

	if ( reader.letters [ at ] == '-' )
		at++;

	if ( !digit ( at ) ) {

		reader.at = at;

		return json_fail ( reader, "a number needs a digit" );

	}

	if ( reader.letters [ at ] == '0' ) {

		at++;

		if ( digit ( at ) ) {

			reader.at = at;

			return json_fail ( reader, "a number cannot start with 0 and go on" );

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

			return json_fail ( reader, "a decimal point needs digits after it" );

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

			return json_fail ( reader, "an exponent needs digits" );

		}

		while ( digit ( at ) )
			at++;

	}

	double value = 0.0;
	scanned read = scan_real ( reader.letters + start, at - start, value );

	if ( !read.fine || read.used != at - start || !is_finite ( value ) )
		return json_fail ( reader, "the number is too large" );

	node.number = value;
	node.whole = false;

	if ( !fraction ) {

		int64_t whole = 0;
		scanned exact = scan_number ( reader.letters + start, at - start, whole );

		if ( exact.fine && !exact.range && exact.used == at - start ) {

			node.whole = true;
			node.integer = whole;

		}

	}

	reader.at = at;

	return true;

}

bool stock::json_container ( json_reader& reader, int32_t node, bool object ) {

	char closing = object ? '}' : ']';

	reader.at++;

	if ( !json_skip ( reader ) )
		return false;

	if ( reader.at < reader.size && reader.letters [ reader.at ] == closing ) {

		reader.at++;

		return true;

	}

	while ( true ) {

		int32_t key_from = 0;
		int32_t key_size = -1;

		if ( object ) {

			if ( reader.at >= reader.size || reader.letters [ reader.at ] != '"' )
				return json_fail ( reader, "an object member needs a name in quotes" );

			if ( !json_string ( reader, key_from, key_size ) || !json_skip ( reader ) )
				return false;

			if ( reader.at >= reader.size || reader.letters [ reader.at ] != ':' )
				return json_fail ( reader, "a member name needs a colon after it" );

			reader.at++;

			if ( !json_skip ( reader ) )
				return false;

		}

		int32_t child = JSON_NO_NODE;

		if ( !json_value ( reader, child ) || !json_skip ( reader ) )
			return false;

		reader.into->nodes [ child ].key_from = key_from;
		reader.into->nodes [ child ].key_size = key_size;
		json_append ( *reader.into, node, child );

		if ( reader.at >= reader.size )
			return json_fail ( reader, object ? "an object is never closed" : "a list is never closed" );

		char letter = reader.letters [ reader.at ];

		if ( letter == closing ) {

			reader.at++;

			return true;

		}

		if ( letter != ',' )
			return json_fail ( reader, object ? "object members need a comma between them" : "list items need a comma between them" );

		reader.at++;

		if ( !json_skip ( reader ) )
			return false;

		if ( reader.at < reader.size && reader.letters [ reader.at ] == closing ) {

			if ( !reader.options.trailing_commas )
				return json_fail ( reader, "a comma comes before the end" );

			reader.at++;

			return true;

		}

	}

}

int32_t stock::json_add ( json_document& document, json_kind kind ) {

	json_node made;

	made.kind = kind;
	document.nodes.push ( made );

	return document.nodes.count ( ) - 1;

}

void stock::json_append ( json_document& document, int32_t parent, int32_t child ) {

	json_node& holder = document.nodes [ parent ];

	if ( holder.last == JSON_NO_NODE )
		holder.first = child;
	else
		document.nodes [ holder.last ].next = child;

	holder.last = child;
	holder.count++;

}

const stock::json_node* stock::json_at ( const json_document& document, int32_t node ) {

	return node >= 0 && node < document.nodes.count ( ) ? &document.nodes [ node ] : nullptr;

}

stock::json_kind stock::json_kind_of ( const json_document& document, int32_t node ) {

	const json_node* at = json_at ( document, node );

	return at ? at->kind : json_kind::NOTHING;

}

int32_t stock::json_member ( const json_document& document, int32_t object, const char* name ) {

	const json_node* holder = json_at ( document, object );

	if ( !holder || holder->kind != json_kind::OBJECT || !name )
		return JSON_NO_NODE;

	int32_t size = length ( name );
	int32_t found = JSON_NO_NODE;

	for ( int32_t child = holder->first; child != JSON_NO_NODE; child = document.nodes [ child ].next ) {

		const json_node& member = document.nodes [ child ];

		if ( member.key_size != size )
			continue;

		bool same = true;

		for ( int32_t i = 0; i < size && same; i++ )
			same = document.letters [ member.key_from + i ] == name [ i ];

		if ( same )
			found = child;

	}

	return found;

}

int32_t stock::json_item ( const json_document& document, int32_t list_node, int32_t index ) {

	const json_node* holder = json_at ( document, list_node );

	if ( !holder || ( holder->kind != json_kind::LIST && holder->kind != json_kind::OBJECT ) || index < 0 || index >= holder->count )
		return JSON_NO_NODE;

	int32_t child = holder->first;

	for ( int32_t i = 0; i < index; i++ )
		child = document.nodes [ child ].next;

	return child;

}

const char* stock::json_text_of ( const json_document& document, int32_t node ) {

	const json_node* at = json_at ( document, node );

	return at && at->kind == json_kind::TEXT ? document.letters.data ( ) + at->text_from : nullptr;

}

const char* stock::json_key_of ( const json_document& document, int32_t node ) {

	const json_node* at = json_at ( document, node );

	return at && at->key_size >= 0 ? document.letters.data ( ) + at->key_from : nullptr;

}

double stock::json_number_of ( const json_document& document, int32_t node, double fallback ) {

	const json_node* at = json_at ( document, node );

	return at && at->kind == json_kind::NUMBER ? at->number : fallback;

}

int64_t stock::json_integer_of ( const json_document& document, int32_t node, int64_t fallback ) {

	const json_node* at = json_at ( document, node );

	return at && at->kind == json_kind::NUMBER && at->whole ? at->integer : fallback;

}

bool stock::json_truth_of ( const json_document& document, int32_t node, bool fallback ) {

	const json_node* at = json_at ( document, node );

	return at && at->kind == json_kind::TRUTH ? at->truth : fallback;

}

void stock::json_escape ( writer& out, const char* value, int32_t size ) {

	const char* digits = "0123456789abcdef";

	out.letter ( '"' );

	for ( int32_t i = 0; i < size; i++ ) {

		int32_t end = i;

		while ( end < size && static_cast < uint8_t > ( value [ end ] ) >= 0x20 && value [ end ] != '"' && value [ end ] != '\\' )
			end++;

		if ( end > i )
			out.add ( value + i, end - i );

		if ( end >= size )
			break;

		i = end;

		uint8_t letter = static_cast < uint8_t > ( value [ i ] );

		switch ( letter ) {

			case '"': out.add ( "\\\"" ); break;
			case '\\': out.add ( "\\\\" ); break;
			case 0x08: out.add ( "\\b" ); break;
			case 0x0C: out.add ( "\\f" ); break;
			case 0x0A: out.add ( "\\n" ); break;
			case 0x0D: out.add ( "\\r" ); break;
			case 0x09: out.add ( "\\t" ); break;

			default:

				out.add ( "\\u00" ).letter ( digits [ letter >> 4 ] ).letter ( digits [ letter & 15 ] );

		}

	}

	out.letter ( '"' );

}

void stock::json_newline ( json_writer& to, int32_t depth ) {

	if ( !to.pretty )
		return;

	to.out.letter ( '\n' );
	to.out.repeat ( ' ', depth * to.indent );

}

void stock::json_separate ( json_writer& to ) {

	if ( to.after_key ) {

		to.after_key = false;

		return;

	}

	if ( to.levels.empty ( ) )
		return;

	json_level& level = to.levels.back ( );

	if ( level.count > 0 )
		to.out.letter ( ',' );

	level.count++;
	json_newline ( to, to.levels.count ( ) );

}

void stock::json_begin_object ( json_writer& to ) {

	json_separate ( to );
	to.out.letter ( '{' );
	to.levels.push ( json_level { true, 0 } );

}

void stock::json_begin_list ( json_writer& to ) {

	json_separate ( to );
	to.out.letter ( '[' );
	to.levels.push ( json_level { false, 0 } );

}

void stock::json_end ( json_writer& to ) {

	if ( to.levels.empty ( ) )
		return;

	json_level level = to.levels.back ( );

	to.levels.pop ( );

	if ( level.count > 0 )
		json_newline ( to, to.levels.count ( ) );

	to.out.letter ( level.object ? '}' : ']' );

}

void stock::json_key ( json_writer& to, const char* name, int32_t size ) {

	json_separate ( to );
	json_escape ( to.out, name ? name : "", name ? ( size >= 0 ? size : length ( name ) ) : 0 );
	to.out.add ( to.pretty ? ": " : ":" );
	to.after_key = true;

}

void stock::json_write_text ( json_writer& to, const char* value, int32_t size ) {

	json_separate ( to );
	json_escape ( to.out, value ? value : "", value ? ( size >= 0 ? size : length ( value ) ) : 0 );

}

void stock::json_write_number ( json_writer& to, double value ) {

	json_separate ( to );

	if ( !is_finite ( value ) ) {

		to.out.add ( "null" );

		return;

	}

	to.out.real ( value );

}

void stock::json_write_integer ( json_writer& to, int64_t value ) {

	json_separate ( to );
	to.out.number ( value );

}

void stock::json_write_truth ( json_writer& to, bool value ) {

	json_separate ( to );
	to.out.add ( value ? "true" : "false" );

}

void stock::json_write_nothing ( json_writer& to ) {

	json_separate ( to );
	to.out.add ( "null" );

}

void stock::json_write_node ( json_writer& to, const json_document& document, int32_t node ) {

	const json_node* at = json_at ( document, node );

	if ( !at ) {

		json_write_nothing ( to );

		return;

	}

	switch ( at->kind ) {

		case json_kind::NOTHING: json_write_nothing ( to ); break;
		case json_kind::TRUTH: json_write_truth ( to, at->truth ); break;
		case json_kind::TEXT: json_write_text ( to, document.letters.data ( ) + at->text_from, at->text_size ); break;

		case json_kind::NUMBER:

			if ( at->whole )
				json_write_integer ( to, at->integer );
			else
				json_write_number ( to, at->number );

			break;

		case json_kind::LIST:
		case json_kind::OBJECT:

			if ( at->kind == json_kind::OBJECT )
				json_begin_object ( to );
			else
				json_begin_list ( to );

			for ( int32_t child = at->first; child != JSON_NO_NODE; child = document.nodes [ child ].next ) {

				const json_node& member = document.nodes [ child ];

				if ( at->kind == json_kind::OBJECT )
					json_key ( to, document.letters.data ( ) + member.key_from, member.key_size );

				json_write_node ( to, document, child );

			}

			json_end ( to );

			break;

	}

}