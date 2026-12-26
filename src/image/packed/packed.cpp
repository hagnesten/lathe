#include "image/packed/packed.h"
#include "image/plists/plists.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

bool image::packed_reader::next ( stock::text& out ) {

	if ( at >= size )
		return false;

	int32_t from = at;

	while ( at < size && letters [ at ] != '\n' )
		at++;

	int32_t until = at;

	at++;
	line++;

	while ( until > from && ( letters [ until - 1 ] == '\r' || letters [ until - 1 ] == ' ' || letters [ until - 1 ] == '\t' ) )
		until--;

	while ( from < until && ( letters [ from ] == ' ' || letters [ from ] == '\t' ) )
		from++;

	out = stock::text ( letters + from, until - from );

	return true;

}

image::packed_kind image::packed_kind_of ( const char* letters, int32_t size ) {

	int32_t at = size >= 3 && stock::bytes_equal ( letters, "\xEF\xBB\xBF", 3 ) ? 3 : 0;

	while ( at < size && ( letters [ at ] == ' ' || letters [ at ] == '\t' || letters [ at ] == '\r' || letters [ at ] == '\n' ) )
		at++;

	if ( at >= size || letters [ at ] == '{' || letters [ at ] == '[' )
		return packed_kind::NONE;

	if ( letters [ at ] == '<' )
		return packed_kind::XML;

	if ( size - at >= 6 && stock::bytes_equal ( letters + at, "bplist", 6 ) )
		return packed_kind::BINARY;

	return letters [ at ] == '#' || letters [ at ] == ':' ? packed_kind::ROWS : packed_kind::LINES;

}

bool image::packed_read ( const char* letters, int32_t size, packed_kind kind, atlas& out, stock::text& why ) {

	int32_t skipped = size >= 3 && stock::bytes_equal ( letters, "\xEF\xBB\xBF", 3 ) ? 3 : 0;

	if ( kind == packed_kind::BINARY ) {

		stock::text plain;

		if ( plists_write ( reinterpret_cast < const uint8_t* > ( letters ), size, plain ) )
			return packed_xml ( plain.get ( ), plain.size ( ), out, why );

		why = stock::text ( "this property list in Apple's binary form is damaged or cut off" );

		return false;

	}

	if ( kind == packed_kind::XML )
		return packed_xml ( letters, size, out, why );

	if ( kind == packed_kind::ROWS )
		return packed_rows ( letters + skipped, size - skipped, out, why );

	return packed_lines ( letters + skipped, size - skipped, out, why );

}

int32_t image::packed_numbers ( const char* letters, double* out, int32_t most ) {

	int32_t size = letters ? stock::length ( letters ) : 0;
	int32_t at = 0;
	int32_t count = 0;

	while ( count < most ) {

		while ( at < size && ( letters [ at ] == '{' || letters [ at ] == '}' || letters [ at ] == ',' || letters [ at ] == ' ' || letters [ at ] == '\t' || letters [ at ] == '\r' || letters [ at ] == '\n' ) )
			at++;

		if ( at >= size )
			break;

		stock::scanned got = stock::scan_real ( letters + at, size - at, out [ count ] );

		if ( !got.fine || got.used <= 0 || !( out [ count ] >= -1e9 && out [ count ] <= 1e9 ) )
			return 0;

		at += got.used;
		count++;

	}

	return count;

}

bool image::packed_true ( const char* letters ) {

	return letters && ( stock::equal_folded ( letters, "true" ) || stock::equal_folded ( letters, "yes" ) || stock::equal_folded ( letters, "y" ) || stock::equal ( letters, "1" ) );

}

bool image::packed_whole ( double value, int32_t& out ) {

	if ( !( value >= -ASEPRITE_SIDE_MOST && value <= ASEPRITE_SIDE_MOST ) )
		return false;

	out = static_cast < int32_t > ( value );

	return static_cast < double > ( out ) == value;

}

bool image::packed_add ( packed_part& part, atlas& out, stock::text& why ) {

	atlas_frame& frame = part.frame;

	if ( part.number >= 0 )
		frame.name = stock::writer ( ).add ( frame.name ).letter ( '_' ).number ( part.number ).take ( );

	if ( out.frames.count ( ) >= ASEPRITE_FRAMES_MOST )
		return atlas_fail ( frame.name, "is one more than Lathe reads", why );

	bool whole = part.placed && packed_whole ( part.place [ 0 ], frame.from.x ) && packed_whole ( part.place [ 1 ], frame.from.y ) && packed_whole ( part.place [ 2 ], frame.from.width ) && packed_whole ( part.place [ 3 ], frame.from.height );

	if ( !whole || frame.from.x < 0 || frame.from.y < 0 || frame.from.width <= 0 || frame.from.height <= 0 )
		return atlas_fail ( frame.name, "has no whole place and size in the picture", why );

	frame.width = frame.to.width = frame.from.width;
	frame.height = frame.to.height = frame.from.height;

	if ( part.trimmed ) {

		int32_t left = 0;
		int32_t top = 0;

		if ( !packed_whole ( part.whole [ 0 ], frame.width ) || !packed_whole ( part.whole [ 1 ], frame.height ) || frame.width <= 0 || frame.height <= 0 )
			return atlas_fail ( frame.name, "has a source size Lathe does not read", why );

		if ( !packed_whole ( stock::floor ( part.offset [ 0 ] + 0.5 ), frame.to.x ) || !packed_whole ( stock::floor ( part.offset [ 1 ] + 0.5 ), frame.to.y ) )
			return atlas_fail ( frame.name, "has a place in its source Lathe does not read", why );

		double across = frame.pivot [ 0 ] * frame.width;
		double down = frame.pivot [ 1 ] * frame.height;

		left = stock::max ( 0, -frame.to.x );
		top = stock::max ( 0, -frame.to.y );
		frame.to.x += left;
		frame.to.y += top;
		frame.width = stock::max ( frame.width + left, frame.to.x + frame.to.width );
		frame.height = stock::max ( frame.height + top, frame.to.y + frame.to.height );

		if ( frame.width > ASEPRITE_SIDE_MOST || frame.height > ASEPRITE_SIDE_MOST )
			return atlas_fail ( frame.name, "is larger than Lathe reads", why );

		frame.pivot [ 0 ] = ( across + left ) / frame.width;
		frame.pivot [ 1 ] = ( down + top ) / frame.height;

	}

	frame.page = stock::max ( 0, out.pages.count ( ) - 1 );
	out.frames.push ( stock::move ( frame ) );

	return true;

}

bool image::packed_line_fail ( int32_t line, const char* what, stock::text& why ) {

	why = stock::writer ( ).add ( "line " ).number ( line ).add ( ": " ).add ( what ).take ( );

	return false;

}

bool image::packed_xml ( const char* letters, int32_t size, atlas& out, stock::text& why ) {

	stock::xml_document xml;

	if ( !stock::xml_read ( letters, size, xml ) )
		return packed_line_fail ( xml.line, xml.problem.get ( ), why );

	const char* root = stock::xml_name_of ( xml, 0 );

	if ( root && stock::equal ( root, "plist" ) )
		return packed_plist ( xml, out, why );

	if ( root && stock::equal ( root, "TextureAtlas" ) )
		return stock::xml_child ( xml, 0, "sprite" ) != XML_NO_NODE ? packed_short_elements ( xml, out, why ) : packed_elements ( xml, out, why );

	why = stock::text ( "this XML file is not a sprite sheet: it is neither a TextureAtlas nor a property list" );

	return false;

}

int32_t image::packed_value ( const stock::xml_document& xml, int32_t node, const char* key ) {

	if ( node == XML_NO_NODE )
		return XML_NO_NODE;

	for ( int32_t one = stock::xml_child ( xml, node, "key" ); one != XML_NO_NODE; one = stock::xml_next_named ( xml, one ) ) {

		stock::writer name;

		stock::xml_inner_text ( xml, one, name );

		if ( stock::text ( name.get ( ), name.size ( ) ) == key )
			return xml.nodes [ one ].next;

	}

	return XML_NO_NODE;

}

stock::text image::packed_text ( const stock::xml_document& xml, int32_t node, const char* key ) {

	int32_t value = packed_value ( xml, node, key );
	const char* name = stock::xml_name_of ( xml, value );
	stock::writer words;

	if ( !name || stock::equal ( name, "dict" ) || stock::equal ( name, "array" ) || stock::equal ( name, "key" ) )
		return stock::text ( );

	if ( stock::equal ( name, "true" ) || stock::equal ( name, "false" ) )
		return stock::text ( name );

	stock::xml_inner_text ( xml, value, words );

	return stock::text ( words.get ( ), words.size ( ) );

}

int32_t image::packed_values ( const stock::xml_document& xml, int32_t node, const char* key, double* out, int32_t most ) {

	return packed_numbers ( packed_text ( xml, node, key ).get ( ), out, most );

}

bool image::packed_plist ( const stock::xml_document& xml, atlas& out, stock::text& why ) {

	int32_t top = stock::xml_child ( xml, 0, "dict" );
	int32_t frames = packed_value ( xml, top, "frames" );
	const char* kind = stock::xml_name_of ( xml, frames );

	if ( !kind || !stock::equal ( kind, "dict" ) ) {

		why = stock::text ( "this property list is not a sprite sheet: it has no frames" );

		return false;

	}

	out.pages.push ( packed_plist_picture ( xml, packed_value ( xml, top, "metadata" ) ) );

	for ( int32_t key = stock::xml_child ( xml, frames, "key" ); key != XML_NO_NODE; key = stock::xml_next_named ( xml, key ) ) {

		stock::writer name;

		stock::xml_inner_text ( xml, key, name );

		if ( !packed_plist_frame ( xml, xml.nodes [ key ].next, stock::text ( name.get ( ), name.size ( ) ), out, why ) )
			return false;

	}

	return true;

}

stock::text image::packed_plist_picture ( const stock::xml_document& xml, int32_t meta ) {

	const char* names [ ] = { "realTextureFileName", "textureFileName" };

	for ( const char* one : names ) {

		stock::text found = packed_text ( xml, meta, one );

		if ( !found.empty ( ) )
			return found;

	}

	int32_t target = packed_value ( xml, meta, "target" );

	return stock::writer ( ).add ( packed_text ( xml, target, "textureFileName" ) ).add ( packed_text ( xml, target, "textureFileExtension" ) ).take ( );

}

bool image::packed_plist_frame ( const stock::xml_document& xml, int32_t node, const stock::text& name, atlas& out, stock::text& why ) {

	packed_part part;
	double from [ 4 ] = { 0.0, 0.0, 0.0, 0.0 };
	double moved [ 2 ] = { 0.0, 0.0 };
	double pivot [ 2 ] = { 0.5, 0.5 };
	bool newer = packed_value ( xml, node, "textureRect" ) != XML_NO_NODE;
	bool plain = !newer && packed_value ( xml, node, "frame" ) == XML_NO_NODE;

	part.frame.name = name;

	if ( plain ) {

		part.placed = packed_values ( xml, node, "x", part.place, 1 ) == 1 && packed_values ( xml, node, "y", part.place + 1, 1 ) == 1 && packed_values ( xml, node, "width", part.place + 2, 1 ) == 1 && packed_values ( xml, node, "height", part.place + 3, 1 ) == 1;
		part.trimmed = packed_values ( xml, node, "originalWidth", part.whole, 1 ) == 1 && packed_values ( xml, node, "originalHeight", part.whole + 1, 1 ) == 1;
		packed_values ( xml, node, "offsetX", moved, 1 );
		packed_values ( xml, node, "offsetY", moved + 1, 1 );

	} else {

		part.placed = packed_values ( xml, node, newer ? "textureRect" : "frame", part.place, 4 ) == 4;
		part.trimmed = packed_values ( xml, node, newer ? "spriteSourceSize" : "sourceSize", part.whole, 2 ) == 2;
		part.frame.turn = packed_true ( packed_text ( xml, node, newer ? "textureRotated" : "rotated" ).get ( ) ) ? 270 : 0;

		if ( packed_values ( xml, node, newer ? "spriteOffset" : "offset", moved, 2 ) != 2 )
			moved [ 0 ] = moved [ 1 ] = 0.0;

	}

	part.whole [ 0 ] = stock::abs ( part.whole [ 0 ] );
	part.whole [ 1 ] = stock::abs ( part.whole [ 1 ] );
	part.offset [ 0 ] = stock::floor ( ( part.whole [ 0 ] - part.place [ 2 ] ) * 0.5 + moved [ 0 ] );
	part.offset [ 1 ] = stock::floor ( ( part.whole [ 1 ] - part.place [ 3 ] ) * 0.5 - moved [ 1 ] );

	if ( packed_values ( xml, node, "sourceColorRect", from, 4 ) == 4 ) {

		part.offset [ 0 ] = from [ 0 ];
		part.offset [ 1 ] = from [ 1 ];

	}

	if ( packed_values ( xml, node, "anchor", pivot, 2 ) == 2 ) {

		part.frame.pivot [ 0 ] = pivot [ 0 ];
		part.frame.pivot [ 1 ] = 1.0 - pivot [ 1 ];

	}

	return packed_add ( part, out, why );

}

double image::packed_number ( const stock::xml_document& xml, int32_t node, const char* name, double fallback ) {

	double value = 0.0;

	return packed_numbers ( stock::xml_attribute_of ( xml, node, name ), &value, 1 ) == 1 ? value : fallback;

}

bool image::packed_elements ( const stock::xml_document& xml, atlas& out, stock::text& why ) {

	out.pages.push ( stock::text ( stock::xml_attribute_of ( xml, 0, "imagePath" ) ) );

	for ( int32_t node = stock::xml_child ( xml, 0, "SubTexture" ); node != XML_NO_NODE; node = stock::xml_next_named ( xml, node ) ) {

		const char* places [ ] = { "x", "y", "width", "height" };
		packed_part part;

		part.frame.name = stock::text ( stock::xml_attribute_of ( xml, node, "name" ) );
		part.placed = true;

		for ( int32_t i = 0; i < 4; i++ )
			part.place [ i ] = packed_number ( xml, node, places [ i ], -1.0 );

		if ( packed_true ( stock::xml_attribute_of ( xml, node, "rotated" ) ) ) {

			part.frame.turn = 270;
			stock::swap ( part.place [ 2 ], part.place [ 3 ] );

		}

		part.whole [ 0 ] = packed_number ( xml, node, "frameWidth", 0.0 );
		part.whole [ 1 ] = packed_number ( xml, node, "frameHeight", 0.0 );
		part.offset [ 0 ] = -packed_number ( xml, node, "frameX", 0.0 );
		part.offset [ 1 ] = -packed_number ( xml, node, "frameY", 0.0 );
		part.trimmed = part.whole [ 0 ] > 0.0 && part.whole [ 1 ] > 0.0;

		double wide = part.trimmed ? part.whole [ 0 ] : part.place [ 2 ];
		double high = part.trimmed ? part.whole [ 1 ] : part.place [ 3 ];

		if ( stock::xml_attribute_of ( xml, node, "pivotX" ) && wide > 0.0 )
			part.frame.pivot [ 0 ] = packed_number ( xml, node, "pivotX", wide * 0.5 ) / wide;

		if ( stock::xml_attribute_of ( xml, node, "pivotY" ) && high > 0.0 )
			part.frame.pivot [ 1 ] = packed_number ( xml, node, "pivotY", high * 0.5 ) / high;

		if ( !packed_add ( part, out, why ) )
			return false;

	}

	return true;

}

bool image::packed_short_elements ( const stock::xml_document& xml, atlas& out, stock::text& why ) {

	out.pages.push ( stock::text ( stock::xml_attribute_of ( xml, 0, "imagePath" ) ) );

	for ( int32_t node = stock::xml_child ( xml, 0, "sprite" ); node != XML_NO_NODE; node = stock::xml_next_named ( xml, node ) ) {

		const char* places [ ] = { "x", "y", "w", "h" };
		packed_part part;

		part.frame.name = stock::text ( stock::xml_attribute_of ( xml, node, "n" ) );
		part.placed = true;

		if ( packed_true ( stock::xml_attribute_of ( xml, node, "r" ) ) )
			return atlas_fail ( part.frame.name, "is packed on its side, which this kind of file does not tell the direction of; pack it again without turning, or as JSON", why );

		for ( int32_t i = 0; i < 4; i++ )
			part.place [ i ] = packed_number ( xml, node, places [ i ], -1.0 );

		part.whole [ 0 ] = packed_number ( xml, node, "oW", 0.0 );
		part.whole [ 1 ] = packed_number ( xml, node, "oH", 0.0 );
		part.offset [ 0 ] = packed_number ( xml, node, "oX", 0.0 );
		part.offset [ 1 ] = packed_number ( xml, node, "oY", 0.0 );
		part.trimmed = part.whole [ 0 ] > 0.0 && part.whole [ 1 ] > 0.0;
		part.frame.pivot [ 0 ] = packed_number ( xml, node, "pX", 0.5 );
		part.frame.pivot [ 1 ] = packed_number ( xml, node, "pY", 0.5 );

		if ( !packed_add ( part, out, why ) )
			return false;

	}

	return true;

}

bool image::packed_rows ( const char* letters, int32_t size, atlas& out, stock::text& why ) {

	packed_reader in { .letters = letters, .size = size };
	double sides [ 2 ] = { 0.0, 0.0 };
	bool pinned = true;
	stock::text line;

	out.pages.push ( stock::text ( ) );

	while ( in.next ( line ) ) {

		if ( line.empty ( ) || line.starts ( "#" ) )
			continue;

		if ( line.starts ( ":" ) ) {

			int32_t equals = line.find ( "=" );
			stock::text key = line.part ( 1, stock::max ( equals, 1 ) - 1 );
			stock::text value = equals < 0 ? stock::text ( ) : line.part ( equals + 1, line.size ( ) - equals - 1 );
			int32_t cross = value.find ( "x" );

			if ( key == "texture" )
				out.pages [ 0 ] = value;

			if ( key == "pivotpoints" )
				pinned = !( value == "disabled" );

			if ( key == "size" && ( cross <= 0 || packed_numbers ( value.part ( 0, cross ).get ( ), sides, 1 ) != 1 || packed_numbers ( value.part ( cross + 1, value.size ( ) - cross - 1 ).get ( ), sides + 1, 1 ) != 1 ) )
				return packed_line_fail ( in.line, "the picture's size is not written as width x height", why );

			continue;

		}

		packed_part part;
		stock::text left = line;
		double values [ 6 ] = { 0.0, 0.0, 0.0, 0.0, 0.5, 0.5 };
		int32_t count = 0;
		int32_t end = left.find ( ";" );

		if ( end <= 0 )
			return packed_line_fail ( in.line, "a sprite is written as its name and numbers with ; between them", why );

		part.frame.name = packed_row_name ( left.part ( 0, end ) );

		while ( end >= 0 && count < 6 ) {

			left = left.part ( end + 1, left.size ( ) - end - 1 );
			end = left.find ( ";" );

			if ( packed_numbers ( ( end < 0 ? left : left.part ( 0, end ) ).get ( ), values + count, 1 ) != 1 )
				break;

			count++;

		}

		if ( sides [ 1 ] <= 0.0 )
			return packed_line_fail ( in.line, "the file does not tell the size of its picture, which sprites are measured from the bottom of", why );

		part.placed = count >= 4;
		part.place [ 0 ] = values [ 0 ];
		part.place [ 1 ] = sides [ 1 ] - values [ 1 ] - values [ 3 ];
		part.place [ 2 ] = values [ 2 ];
		part.place [ 3 ] = values [ 3 ];

		if ( pinned && count == 6 ) {

			part.frame.pivot [ 0 ] = values [ 4 ];
			part.frame.pivot [ 1 ] = 1.0 - values [ 5 ];

		}

		if ( !packed_add ( part, out, why ) )
			return false;

	}

	return true;

}

stock::text image::packed_row_name ( const stock::text& written ) {

	stock::writer out;

	for ( int32_t i = 0; i < written.size ( ); i++ ) {

		int32_t high = written [ i ] == '%' && i + 2 < written.size ( ) ? stock::scan_hex_digit ( written [ i + 1 ] ) : -1;
		int32_t low = high >= 0 ? stock::scan_hex_digit ( written [ i + 2 ] ) : -1;

		if ( low < 0 || high * 16 + low < 32 ) {

			out.letter ( written [ i ] );

			continue;

		}

		out.letter ( static_cast < char > ( high * 16 + low ) );
		i += 2;

	}

	return out.take ( );

}

bool image::packed_lines ( const char* letters, int32_t size, atlas& out, stock::text& why ) {

	packed_reader in { .letters = letters, .size = size };
	packed_part part;
	stock::text line;
	bool paged = false;
	bool open = false;
	bool told = false;

	while ( in.next ( line ) ) {

		int32_t colon = line.find ( ":" );

		if ( line.empty ( ) ) {

			paged = false;

			continue;

		}

		if ( paged && colon > 0 ) {

			stock::text key = line.part ( 0, colon );

			told = true;

			if ( open && !packed_line ( key, line.part ( colon + 1, line.size ( ) - colon - 1 ).get ( ), part ) )
				return packed_line_fail ( in.line, "a sprite's place or size is not written in numbers", why );

			continue;

		}

		if ( !told && paged )
			return packed_line_fail ( in.line, "this is not a sprite sheet Lathe knows: a picture's name is not followed by its size", why );

		if ( open && !packed_lines_add ( part, out, why ) )
			return false;

		open = paged;
		part = packed_part ( );
		part.frame.name = line;

		if ( !paged )
			out.pages.push ( line );

		told = paged;
		paged = true;

		if ( out.pages.count ( ) > ATLAS_PAGES_MOST )
			return packed_line_fail ( in.line, "the sprite sheet has more pictures than Lathe reads", why );

	}

	return !open || packed_lines_add ( part, out, why );

}

bool image::packed_lines_add ( packed_part& part, atlas& out, stock::text& why ) {

	part.offset [ 1 ] = part.whole [ 1 ] - part.place [ 3 ] - part.offset [ 1 ];

	return packed_add ( part, out, why );

}

bool image::packed_line ( const stock::text& key, const char* value, packed_part& part ) {

	double read [ 4 ] = { 0.0, 0.0, 0.0, 0.0 };

	if ( key == "rotate" ) {

		stock::text turned ( value );
		bool numbered = packed_numbers ( value, read, 1 ) == 1;

		part.frame.turn = numbered ? static_cast < int32_t > ( read [ 0 ] ) : turned.find ( "true" ) >= 0 ? 90 : 0;

		return part.frame.turn == 0 || part.frame.turn == 90 || part.frame.turn == 180 || part.frame.turn == 270;

	}

	bool bounds = key == "bounds";
	bool offsets = key == "offsets";

	if ( bounds || offsets ) {

		if ( packed_numbers ( value, read, 4 ) != 4 )
			return false;

		stock::bytes_copy ( bounds ? part.place : part.offset, read, 16 );
		stock::bytes_copy ( bounds ? part.place + 2 : part.whole, read + 2, 16 );

	} else if ( key == "xy" || key == "size" || key == "orig" || key == "offset" ) {

		if ( packed_numbers ( value, read, 2 ) != 2 )
			return false;

		stock::bytes_copy ( key == "xy" ? part.place : key == "size" ? part.place + 2 : key == "orig" ? part.whole : part.offset, read, 16 );

	} else if ( key == "index" ) {

		if ( packed_numbers ( value, read, 1 ) != 1 )
			return false;

		part.number = read [ 0 ] >= 0.0 && read [ 0 ] <= ASEPRITE_SIDE_MOST ? static_cast < int32_t > ( read [ 0 ] ) : -1;

	}

	part.placed = part.placed || bounds || key == "size";
	part.trimmed = part.trimmed || offsets || key == "orig";

	return true;

}