#include "stock/formats/xml/xml.h"
#include "stock/strings/utf/utf.h"
#include "stock/numbers/parsing/parsing.h"

bool stock::xml_read ( const char* letters, int32_t size, xml_document& out, const xml_options& options ) {

	xml_reader reader;

	out.nodes.clear ( );
	out.attributes.clear ( );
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

	if ( xml_starts ( reader, "<?xml" ) && reader.at + 5 < reader.size && xml_blank ( reader.letters [ reader.at + 5 ] ) ) {

		int32_t start = reader.at;

		while ( reader.at + 1 < reader.size && !( reader.letters [ reader.at ] == '?' && reader.letters [ reader.at + 1 ] == '>' ) )
			reader.at++;

		if ( reader.at + 1 >= reader.size ) {

			reader.at = start;

			return xml_fail ( reader, "the XML declaration is never closed" );

		}

		reader.at += 2;

	}

	bool doctype = false;

	while ( true ) {

		bool found = false;

		xml_skip_blank ( reader );

		if ( !xml_misc ( reader, found ) )
			return false;

		if ( found )
			continue;

		if ( xml_starts ( reader, "<!DOCTYPE" ) ) {

			if ( doctype )
				return xml_fail ( reader, "a second DOCTYPE" );

			doctype = true;

			if ( !xml_doctype ( reader ) )
				return false;

			continue;

		}

		break;

	}

	if ( reader.at >= reader.size || reader.letters [ reader.at ] != '<' )
		return xml_fail ( reader, "the document has no root element" );

	int32_t root = XML_NO_NODE;

	if ( !xml_element ( reader, XML_NO_NODE, root ) )
		return false;

	while ( true ) {

		bool found = false;

		xml_skip_blank ( reader );

		if ( !xml_misc ( reader, found ) )
			return false;

		if ( !found )
			break;

	}

	if ( reader.at < reader.size )
		return xml_fail ( reader, "more follows the root element" );

	return true;

}

bool stock::xml_fail ( xml_reader& reader, const char* why ) {

	xml_document& into = *reader.into;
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
	into.attributes.clear ( );
	into.letters.clear ( );

	return false;

}

bool stock::xml_starts ( const xml_reader& reader, const char* head ) {

	int32_t size = length ( head );

	if ( reader.at + size > reader.size )
		return false;

	for ( int32_t i = 0; i < size; i++ )
		if ( reader.letters [ reader.at + i ] != head [ i ] )
			return false;

	return true;

}

bool stock::xml_blank ( char letter ) {

	return letter == ' ' || letter == '\t' || letter == '\n' || letter == '\r';

}

void stock::xml_skip_blank ( xml_reader& reader ) {

	while ( reader.at < reader.size && xml_blank ( reader.letters [ reader.at ] ) )
		reader.at++;

}

bool stock::xml_char ( uint32_t code ) {

	return code == 0x9 || code == 0xA || code == 0xD || ( code >= 0x20 && code <= 0xD7FF ) || ( code >= 0xE000 && code <= 0xFFFD ) || ( code >= 0x10000 && code <= 0x10FFFF );

}

bool stock::xml_name_start ( uint32_t code ) {

	return ( code >= 'a' && code <= 'z' ) || ( code >= 'A' && code <= 'Z' ) || code == '_' || code == ':' || ( code >= 0xC0 && code <= 0xD6 ) || ( code >= 0xD8 && code <= 0xF6 ) || ( code >= 0xF8 && code <= 0x2FF ) || ( code >= 0x370 && code <= 0x37D ) || ( code >= 0x37F && code <= 0x1FFF ) || ( code >= 0x200C && code <= 0x200D ) || ( code >= 0x2070 && code <= 0x218F ) || ( code >= 0x2C00 && code <= 0x2FEF ) || ( code >= 0x3001 && code <= 0xD7FF ) || ( code >= 0xF900 && code <= 0xFDCF ) || ( code >= 0xFDF0 && code <= 0xFFFD ) || ( code >= 0x10000 && code <= 0xEFFFF );

}

bool stock::xml_name_letter ( uint32_t code ) {

	return xml_name_start ( code ) || code == '-' || code == '.' || ( code >= '0' && code <= '9' ) || code == 0xB7 || ( code >= 0x300 && code <= 0x36F ) || ( code >= 0x203F && code <= 0x2040 );

}

bool stock::xml_code ( xml_reader& reader, uint32_t& code, int32_t& used ) {

	used = utf8_read ( reader.letters + reader.at, reader.size - reader.at, code );

	if ( used == 1 && code == UTF_REPLACEMENT && static_cast < uint8_t > ( reader.letters [ reader.at ] ) >= 0x80 )
		return xml_fail ( reader, "the text is not valid UTF-8" );

	if ( !xml_char ( code ) )
		return xml_fail ( reader, "a character XML does not allow" );

	return true;

}

bool stock::xml_name ( xml_reader& reader, int32_t& from, int32_t& size ) {

	list < char >& letters = reader.into->letters;
	uint32_t code = 0;
	int32_t used = 0;

	from = letters.count ( );

	if ( reader.at >= reader.size )
		return xml_fail ( reader, "a name is missing" );

	if ( !xml_code ( reader, code, used ) )
		return false;

	if ( !xml_name_start ( code ) )
		return xml_fail ( reader, "a name cannot start with this character" );

	while ( reader.at < reader.size ) {

		if ( !xml_code ( reader, code, used ) )
			return false;

		if ( !xml_name_letter ( code ) )
			break;

		letters.add ( reader.letters + reader.at, used );
		reader.at += used;

	}

	size = letters.count ( ) - from;
	letters.push ( '\0' );

	return true;

}

bool stock::xml_misc ( xml_reader& reader, bool& found ) {

	found = false;

	if ( xml_starts ( reader, "<!--" ) ) {

		int32_t start = reader.at;

		found = true;
		reader.at += 4;

		while ( true ) {

			if ( reader.at + 1 >= reader.size ) {

				reader.at = start;

				return xml_fail ( reader, "a comment is never closed" );

			}

			if ( reader.letters [ reader.at ] == '-' && reader.letters [ reader.at + 1 ] == '-' ) {

				if ( reader.at + 2 < reader.size && reader.letters [ reader.at + 2 ] == '>' ) {

					reader.at += 3;

					return true;

				}

				return xml_fail ( reader, "a comment holds two dashes" );

			}

			uint32_t code = 0;
			int32_t used = 0;

			if ( !xml_code ( reader, code, used ) )
				return false;

			reader.at += used;

		}

	}

	if ( xml_starts ( reader, "<?" ) ) {

		int32_t start = reader.at;
		int32_t from = 0;
		int32_t size = 0;

		found = true;
		reader.at += 2;

		if ( !xml_name ( reader, from, size ) )
			return false;

		reader.into->letters.cut ( from );

		if ( size == 3 && ( reader.letters [ reader.at - 3 ] | 0x20 ) == 'x' && ( reader.letters [ reader.at - 2 ] | 0x20 ) == 'm' && ( reader.letters [ reader.at - 1 ] | 0x20 ) == 'l' ) {

			reader.at = start;

			return xml_fail ( reader, "the XML declaration can only come first" );

		}

		while ( reader.at + 1 < reader.size && !( reader.letters [ reader.at ] == '?' && reader.letters [ reader.at + 1 ] == '>' ) )
			reader.at++;

		if ( reader.at + 1 >= reader.size ) {

			reader.at = start;

			return xml_fail ( reader, "a processing instruction is never closed" );

		}

		reader.at += 2;

	}

	return true;

}

bool stock::xml_doctype ( xml_reader& reader ) {

	int32_t start = reader.at;
	char quote = 0;

	reader.at += 9;

	while ( reader.at < reader.size ) {

		char letter = reader.letters [ reader.at ];

		if ( quote ) {

			if ( letter == quote )
				quote = 0;

		} else if ( letter == '"' || letter == '\'' ) {

			quote = letter;

		} else if ( letter == '[' ) {

			return xml_fail ( reader, "a DOCTYPE with its own declarations is not read" );

		} else if ( letter == '>' ) {

			reader.at++;

			return true;

		}

		reader.at++;

	}

	reader.at = start;

	return xml_fail ( reader, "the DOCTYPE is never closed" );

}

bool stock::xml_reference ( xml_reader& reader ) {

	list < char >& letters = reader.into->letters;
	const char* names [ 5 ] = { "&lt;", "&gt;", "&amp;", "&apos;", "&quot;" };
	const char values [ 5 ] = { '<', '>', '&', '\'', '"' };

	for ( int32_t i = 0; i < 5; i++ ) {

		if ( xml_starts ( reader, names [ i ] ) ) {

			letters.push ( values [ i ] );
			reader.at += length ( names [ i ] );

			return true;

		}

	}

	if ( !xml_starts ( reader, "&#" ) )
		return xml_fail ( reader, "only the five predefined entities and character references are read" );

	int32_t at = reader.at + 2;
	bool hex = at < reader.size && reader.letters [ at ] == 'x';
	uint64_t code = 0;
	int32_t digits = 0;

	if ( hex )
		at++;

	while ( at < reader.size && reader.letters [ at ] != ';' && digits < 9 ) {

		char letter = reader.letters [ at ];
		int32_t digit = hex ? scan_hex_digit ( letter ) : ( letter >= '0' && letter <= '9' ? letter - '0' : -1 );

		if ( digit < 0 )
			return xml_fail ( reader, "a character reference holds a letter that is not a digit" );

		code = code * ( hex ? 16u : 10u ) + static_cast < uint64_t > ( digit );
		digits++;
		at++;

	}

	if ( digits == 0 || at >= reader.size || reader.letters [ at ] != ';' || code > 0x10FFFF || !xml_char ( static_cast < uint32_t > ( code ) ) )
		return xml_fail ( reader, "a character reference is not a character XML allows" );

	char encoded [ 4 ] = { };

	letters.add ( encoded, utf8_write ( static_cast < uint32_t > ( code ), encoded ) );
	reader.at = at + 1;

	return true;

}

bool stock::xml_attribute_value ( xml_reader& reader, int32_t& from, int32_t& size ) {

	list < char >& letters = reader.into->letters;

	if ( reader.at >= reader.size || ( reader.letters [ reader.at ] != '"' && reader.letters [ reader.at ] != '\'' ) )
		return xml_fail ( reader, "an attribute value needs quotes" );

	char quote = reader.letters [ reader.at ];

	from = letters.count ( );
	reader.at++;

	while ( true ) {

		if ( reader.at >= reader.size )
			return xml_fail ( reader, "an attribute value is never closed" );

		char letter = reader.letters [ reader.at ];

		if ( letter == quote ) {

			reader.at++;

			break;

		}

		if ( letter == '<' )
			return xml_fail ( reader, "an attribute value holds a <" );

		if ( letter == '&' ) {

			if ( !xml_reference ( reader ) )
				return false;

			continue;

		}

		if ( letter == '\r' && reader.at + 1 < reader.size && reader.letters [ reader.at + 1 ] == '\n' )
			reader.at++;

		if ( xml_blank ( letter ) ) {

			letters.push ( ' ' );
			reader.at++;

			continue;

		}

		uint32_t code = 0;
		int32_t used = 0;

		if ( !xml_code ( reader, code, used ) )
			return false;

		letters.add ( reader.letters + reader.at, used );
		reader.at += used;

	}

	size = letters.count ( ) - from;
	letters.push ( '\0' );

	return true;

}

bool stock::xml_element ( xml_reader& reader, int32_t parent, int32_t& made ) {

	if ( reader.depth >= reader.options.depth_most )
		return xml_fail ( reader, "the elements nest too deeply" );

	xml_document& into = *reader.into;

	for ( ; reader.counted < reader.at; reader.counted++ )
		reader.lines += reader.letters [ reader.counted ] == '\n' ? 1 : 0;

	int32_t line = reader.lines;

	reader.at++;

	int32_t name_from = 0;
	int32_t name_size = 0;

	if ( !xml_name ( reader, name_from, name_size ) )
		return false;

	made = xml_add ( into, xml_kind::ELEMENT, parent );
	into.nodes [ made ].name_from = name_from;
	into.nodes [ made ].name_size = name_size;
	into.nodes [ made ].attributes_first = into.attributes.count ( );
	into.nodes [ made ].line = line;

	while ( true ) {

		int32_t before = reader.at;

		xml_skip_blank ( reader );

		if ( reader.at >= reader.size )
			return xml_fail ( reader, "a start tag is never closed" );

		char letter = reader.letters [ reader.at ];

		if ( letter == '>' ) {

			reader.at++;

			break;

		}

		if ( letter == '/' ) {

			if ( reader.at + 1 >= reader.size || reader.letters [ reader.at + 1 ] != '>' )
				return xml_fail ( reader, "a / in a start tag must end it" );

			reader.at += 2;

			return true;

		}

		if ( reader.at == before )
			return xml_fail ( reader, "attributes need space between them" );

		xml_attribute attribute;

		if ( !xml_name ( reader, attribute.name_from, attribute.name_size ) )
			return false;

		for ( int32_t i = into.nodes [ made ].attributes_first; i < into.attributes.count ( ); i++ )
			if ( into.attributes [ i ].name_size == attribute.name_size && xml_same ( into, into.attributes [ i ].name_from, attribute.name_size, into.letters.data ( ) + attribute.name_from ) )
				return xml_fail ( reader, "an attribute is given twice" );

		xml_skip_blank ( reader );

		if ( reader.at >= reader.size || reader.letters [ reader.at ] != '=' )
			return xml_fail ( reader, "an attribute needs = and a value" );

		reader.at++;
		xml_skip_blank ( reader );

		if ( !xml_attribute_value ( reader, attribute.value_from, attribute.value_size ) )
			return false;

		into.attributes.push ( attribute );
		into.nodes [ made ].attributes_count++;

	}

	reader.depth++;

	bool fine = xml_content ( reader, made );

	reader.depth--;

	return fine;

}

bool stock::xml_content ( xml_reader& reader, int32_t element ) {

	xml_document& into = *reader.into;
	int32_t text_from = into.letters.count ( );

	while ( true ) {

		if ( reader.at >= reader.size )
			return xml_fail ( reader, "an element is never closed" );

		char letter = reader.letters [ reader.at ];

		if ( letter == '<' ) {

			if ( xml_starts ( reader, "<![CDATA[" ) ) {

				int32_t start = reader.at;

				reader.at += 9;

				while ( reader.at + 2 < reader.size && !( reader.letters [ reader.at ] == ']' && reader.letters [ reader.at + 1 ] == ']' && reader.letters [ reader.at + 2 ] == '>' ) ) {

					uint32_t code = 0;
					int32_t used = 0;

					if ( !xml_code ( reader, code, used ) )
						return false;

					into.letters.add ( reader.letters + reader.at, used );
					reader.at += used;

				}

				if ( reader.at + 2 >= reader.size ) {

					reader.at = start;

					return xml_fail ( reader, "a CDATA section is never closed" );

				}

				reader.at += 3;

				continue;

			}

			bool found = false;

			if ( xml_starts ( reader, "<!--" ) || xml_starts ( reader, "<?" ) ) {

				int32_t kept = into.letters.count ( );

				if ( !xml_misc ( reader, found ) )
					return false;

				into.letters.cut ( kept );

				continue;

			}

			xml_keep_text ( reader, element, text_from );

			if ( reader.at + 1 < reader.size && reader.letters [ reader.at + 1 ] == '/' ) {

				int32_t start = reader.at;
				int32_t name_from = 0;
				int32_t name_size = 0;

				reader.at += 2;

				if ( !xml_name ( reader, name_from, name_size ) )
					return false;

				bool same = name_size == into.nodes [ element ].name_size && xml_same ( into, into.nodes [ element ].name_from, name_size, into.letters.data ( ) + name_from );

				into.letters.cut ( name_from );
				xml_skip_blank ( reader );

				if ( !same ) {

					reader.at = start;

					return xml_fail ( reader, "an end tag does not match its start tag" );

				}

				if ( reader.at >= reader.size || reader.letters [ reader.at ] != '>' )
					return xml_fail ( reader, "an end tag is never closed" );

				reader.at++;

				return true;

			}

			int32_t child = XML_NO_NODE;

			if ( !xml_element ( reader, element, child ) )
				return false;

			text_from = into.letters.count ( );

			continue;

		}

		if ( letter == '&' ) {

			if ( !xml_reference ( reader ) )
				return false;

			continue;

		}

		if ( letter == ']' && xml_starts ( reader, "]]>" ) )
			return xml_fail ( reader, "]]> cannot stand in text" );

		if ( letter == '\r' ) {

			into.letters.push ( '\n' );
			reader.at += reader.at + 1 < reader.size && reader.letters [ reader.at + 1 ] == '\n' ? 2 : 1;

			continue;

		}

		uint32_t code = 0;
		int32_t used = 0;

		if ( !xml_code ( reader, code, used ) )
			return false;

		into.letters.add ( reader.letters + reader.at, used );
		reader.at += used;

	}

}

void stock::xml_keep_text ( xml_reader& reader, int32_t element, int32_t from ) {

	xml_document& into = *reader.into;
	int32_t size = into.letters.count ( ) - from;
	bool blank = true;

	for ( int32_t i = from; i < into.letters.count ( ) && blank; i++ )
		blank = xml_blank ( into.letters [ i ] );

	if ( size == 0 || ( blank && !reader.options.keep_blank_text ) ) {

		into.letters.cut ( from );

		return;

	}

	into.letters.push ( '\0' );

	int32_t made = xml_add ( into, xml_kind::TEXT, element );

	into.nodes [ made ].text_from = from;
	into.nodes [ made ].text_size = size;

}

int32_t stock::xml_add ( xml_document& document, xml_kind kind, int32_t parent ) {

	xml_node made;

	made.kind = kind;
	made.parent = parent;
	document.nodes.push ( made );

	int32_t index = document.nodes.count ( ) - 1;

	if ( parent != XML_NO_NODE ) {

		xml_node& holder = document.nodes [ parent ];

		if ( holder.last == XML_NO_NODE )
			holder.first = index;
		else
			document.nodes [ holder.last ].next = index;

		holder.last = index;
		holder.count++;

	}

	return index;

}

bool stock::xml_same ( const xml_document& document, int32_t from, int32_t size, const char* name ) {

	for ( int32_t i = 0; i < size; i++ )
		if ( document.letters [ from + i ] != name [ i ] )
			return false;

	return name [ size ] == '\0';

}

const char* stock::xml_name_of ( const xml_document& document, int32_t node ) {

	if ( node < 0 || node >= document.nodes.count ( ) || document.nodes [ node ].kind != xml_kind::ELEMENT )
		return nullptr;

	return document.letters.data ( ) + document.nodes [ node ].name_from;

}

const char* stock::xml_text_of ( const xml_document& document, int32_t node ) {

	if ( node < 0 || node >= document.nodes.count ( ) || document.nodes [ node ].kind != xml_kind::TEXT )
		return nullptr;

	return document.letters.data ( ) + document.nodes [ node ].text_from;

}

const char* stock::xml_attribute_of ( const xml_document& document, int32_t node, const char* name ) {

	if ( node < 0 || node >= document.nodes.count ( ) || !name )
		return nullptr;

	const xml_node& at = document.nodes [ node ];
	int32_t size = length ( name );

	for ( int32_t i = at.attributes_first; i < at.attributes_first + at.attributes_count; i++ ) {

		const xml_attribute& one = document.attributes [ i ];

		if ( one.name_size == size && xml_same ( document, one.name_from, size, name ) )
			return document.letters.data ( ) + one.value_from;

	}

	return nullptr;

}

int32_t stock::xml_child ( const xml_document& document, int32_t node, const char* name ) {

	if ( node < 0 || node >= document.nodes.count ( ) )
		return XML_NO_NODE;

	int32_t size = name ? length ( name ) : 0;

	for ( int32_t child = document.nodes [ node ].first; child != XML_NO_NODE; child = document.nodes [ child ].next ) {

		const xml_node& one = document.nodes [ child ];

		if ( one.kind == xml_kind::ELEMENT && ( !name || ( one.name_size == size && xml_same ( document, one.name_from, size, name ) ) ) )
			return child;

	}

	return XML_NO_NODE;

}

int32_t stock::xml_next_named ( const xml_document& document, int32_t node ) {

	if ( node < 0 || node >= document.nodes.count ( ) )
		return XML_NO_NODE;

	const xml_node& from = document.nodes [ node ];

	for ( int32_t next = from.next; next != XML_NO_NODE; next = document.nodes [ next ].next ) {

		const xml_node& one = document.nodes [ next ];

		if ( one.kind == xml_kind::ELEMENT && one.name_size == from.name_size && xml_same ( document, one.name_from, from.name_size, document.letters.data ( ) + from.name_from ) )
			return next;

	}

	return XML_NO_NODE;

}

void stock::xml_inner_text ( const xml_document& document, int32_t node, writer& out ) {

	if ( node < 0 || node >= document.nodes.count ( ) )
		return;

	const xml_node& at = document.nodes [ node ];

	if ( at.kind == xml_kind::TEXT ) {

		out.add ( document.letters.data ( ) + at.text_from, at.text_size );

		return;

	}

	for ( int32_t child = at.first; child != XML_NO_NODE; child = document.nodes [ child ].next )
		xml_inner_text ( document, child, out );

}

void stock::xml_escape ( writer& out, const char* value, int32_t size, bool attribute ) {

	for ( int32_t i = 0; i < size; i++ ) {

		char letter = value [ i ];

		switch ( letter ) {

			case '<': out.add ( "&lt;" ); break;
			case '>': out.add ( "&gt;" ); break;
			case '&': out.add ( "&amp;" ); break;

			case '"':

				if ( attribute )
					out.add ( "&quot;" );
				else
					out.letter ( letter );

				break;

			case '\n':
			case '\r':
			case '\t':

				if ( attribute )
					out.add ( letter == '\n' ? "&#10;" : letter == '\r' ? "&#13;" : "&#9;" );
				else if ( letter == '\r' )
					out.add ( "&#13;" );
				else
					out.letter ( letter );

				break;

			default:
				out.letter ( letter );

		}

	}

}

void stock::xml_declaration ( xml_writer& to ) {

	to.out.add ( "<?xml version=\"1.0\" encoding=\"UTF-8\"?>" );

	if ( to.pretty )
		to.out.letter ( '\n' );

}

void stock::xml_begin ( xml_writer& to, const char* name ) {

	if ( to.tag_open ) {

		to.out.letter ( '>' );
		to.tag_open = false;

	}

	if ( !to.levels.empty ( ) ) {

		xml_level& parent = to.levels.back ( );

		parent.children = true;

		if ( to.pretty && !parent.texted ) {

			to.out.letter ( '\n' );
			to.out.repeat ( ' ', to.levels.count ( ) * to.indent );

		}

	}

	xml_level level;

	level.name = text ( name ? name : "" );
	to.out.letter ( '<' ).add ( level.name );
	to.levels.push ( level );
	to.tag_open = true;

}

void stock::xml_write_attribute ( xml_writer& to, const char* name, const char* value ) {

	if ( !to.tag_open )
		return;

	to.out.letter ( ' ' ).add ( name ? name : "" ).add ( "=\"" );
	xml_escape ( to.out, value ? value : "", value ? length ( value ) : 0, true );
	to.out.letter ( '"' );

}

void stock::xml_write_text ( xml_writer& to, const char* value, int32_t size ) {

	if ( to.levels.empty ( ) || !value )
		return;

	if ( to.tag_open ) {

		to.out.letter ( '>' );
		to.tag_open = false;

	}

	to.levels.back ( ).texted = true;
	xml_escape ( to.out, value, size >= 0 ? size : length ( value ), false );

}

void stock::xml_end ( xml_writer& to ) {

	if ( to.levels.empty ( ) )
		return;

	xml_level level = to.levels.back ( );

	to.levels.pop ( );

	if ( to.tag_open ) {

		to.out.add ( "/>" );
		to.tag_open = false;

		return;

	}

	if ( to.pretty && level.children && !level.texted ) {

		to.out.letter ( '\n' );
		to.out.repeat ( ' ', to.levels.count ( ) * to.indent );

	}

	to.out.add ( "</" ).add ( level.name ).letter ( '>' );

}