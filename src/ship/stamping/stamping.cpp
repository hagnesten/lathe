#include "ship/stamping/stamping.h"
#include "image/picture/picture.h"
#include "image/png/png.h"
#include "os/files/files/files.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool ship::stamping_file_icon ( const stock::text& path, const stock::list < stamp_image >& images, stock::text& why ) {

	stock::list < uint8_t > program;

	if ( os::file_load ( path, program ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "cannot read " ).add ( path ).get ( ) );

		return false;

	}

	if ( !stamping_icon ( program, images, why ) )
		return false;

	if ( os::file_replace ( path, program.data ( ), program.count ( ) ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( path ).get ( ) );

		return false;

	}

	return true;

}

bool ship::stamping_icon ( stock::list < uint8_t >& program, const stock::list < stamp_image >& images, stock::text& why ) {

	pe_layout layout;
	stock::list < resource_leaf > leaves;
	stock::list < resource_leaf > kept;

	if ( !stamping_layout ( program, layout ) ) {

		why = stock::text ( "the file is not a 64-bit Windows program" );

		return false;

	}

	if ( images.empty ( ) || images.count ( ) > STAMPING_SIZES_MOST ) {

		why = stock::text ( "an icon needs between one and eight pictures" );

		return false;

	}

	if ( !stamping_read ( program, layout, leaves ) ) {

		why = stock::text ( "the program's resources cannot be read" );

		return false;

	}

	for ( resource_leaf& one : leaves )
		if ( !( one.type_name.empty ( ) && ( one.type == STAMPING_RT_ICON || one.type == STAMPING_RT_GROUP_ICON ) ) )
			kept.push ( stock::move ( one ) );

	resource_leaf group;

	group.type = STAMPING_RT_GROUP_ICON;
	group.name = STAMPING_GROUP_ID;
	group.language = STAMPING_LANGUAGE;
	group.data.fill ( 6 + 14 * images.count ( ), 0 );
	stamping_put16 ( group.data, 2, 1 );
	stamping_put16 ( group.data, 4, static_cast < uint16_t > ( images.count ( ) ) );

	for ( int32_t i = 0; i < images.count ( ); i++ ) {

		const stamp_image& image = images [ i ];
		resource_leaf one;
		uint32_t entry = 6 + 14 * static_cast < uint32_t > ( i );

		if ( image.size <= 0 || image.size > 256 || image.pixels.count ( ) != image.size * image.size ) {

			why = stock::text ( "an icon picture is square, from 1 to 256 pixels" );

			return false;

		}

		one.type = STAMPING_RT_ICON;
		one.name = static_cast < uint32_t > ( i + 1 );
		one.language = STAMPING_LANGUAGE;

		if ( image.size >= 256 ) {

			if ( !stamping_png ( image, one.data ) ) {

				why = stock::text ( "the large icon picture cannot be written" );

				return false;

			}

		} else {

			stamping_dib ( image, one.data );

		}

		group.data [ entry ] = static_cast < uint8_t > ( image.size >= 256 ? 0 : image.size );
		group.data [ entry + 1 ] = static_cast < uint8_t > ( image.size >= 256 ? 0 : image.size );
		stamping_put16 ( group.data, entry + 4, 1 );
		stamping_put16 ( group.data, entry + 6, 32 );
		stamping_put32 ( group.data, entry + 8, static_cast < uint32_t > ( one.data.count ( ) ) );
		stamping_put16 ( group.data, entry + 12, static_cast < uint16_t > ( i + 1 ) );
		kept.push ( stock::move ( one ) );

	}

	kept.push ( stock::move ( group ) );

	for ( int32_t i = 1; i < kept.count ( ); i++ ) {

		for ( int32_t j = i; j > 0 && stamping_order ( kept [ j - 1 ], kept [ j ] ) > 0; j-- ) {

			resource_leaf moved = stock::move ( kept [ j ] );

			kept [ j ] = stock::move ( kept [ j - 1 ] );
			kept [ j - 1 ] = stock::move ( moved );

		}

	}

	return stamping_section ( program, layout, kept, why );

}

bool ship::stamping_layout ( const stock::list < uint8_t >& program, pe_layout& out ) {

	if ( program.count ( ) < 0x40 || program [ 0 ] != 'M' || program [ 1 ] != 'Z' )
		return false;

	uint32_t header = stamping_read32 ( program, STAMPING_HEADER_AT );

	if ( static_cast < int64_t > ( header ) + 24 + 112 + 16 * 8 > program.count ( ) || program [ header ] != 'P' || program [ header + 1 ] != 'E' || program [ header + 2 ] != 0 || program [ header + 3 ] != 0 )
		return false;

	out.header = header;
	out.optional = header + 24;
	out.sections = stamping_read16 ( program, header + 6 );

	if ( stamping_read16 ( program, out.optional ) != STAMPING_PE32_PLUS || stamping_read32 ( program, out.optional + 108 ) < 3 )
		return false;

	out.table = out.optional + stamping_read16 ( program, header + 20 );
	out.section_align = stamping_read32 ( program, out.optional + 32 );
	out.file_align = stamping_read32 ( program, out.optional + 36 );
	out.headers_size = stamping_read32 ( program, out.optional + 60 );

	return out.section_align > 0 && out.file_align > 0 && static_cast < int64_t > ( out.table ) + static_cast < int64_t > ( out.sections ) * STAMPING_SECTION_BYTES <= program.count ( );

}

bool ship::stamping_offset ( const stock::list < uint8_t >& program, const pe_layout& layout, uint32_t rva, uint32_t& offset ) {

	for ( uint32_t s = 0; s < layout.sections; s++ ) {

		uint32_t at = layout.table + s * STAMPING_SECTION_BYTES;
		uint32_t virtual_size = stamping_read32 ( program, at + 8 );
		uint32_t address = stamping_read32 ( program, at + 12 );
		uint32_t raw_size = stamping_read32 ( program, at + 16 );
		uint32_t raw = stamping_read32 ( program, at + 20 );
		uint32_t span = virtual_size > raw_size ? virtual_size : raw_size;

		if ( rva >= address && rva - address < span && rva - address < raw_size ) {

			offset = raw + ( rva - address );

			return offset < static_cast < uint32_t > ( program.count ( ) );

		}

	}

	return false;

}

bool ship::stamping_read ( const stock::list < uint8_t >& program, const pe_layout& layout, stock::list < resource_leaf >& out ) {

	uint32_t rva = stamping_read32 ( program, layout.optional + 112 + 16 );
	uint32_t base = 0;
	resource_leaf path;

	if ( rva == 0 )
		return true;

	if ( !stamping_offset ( program, layout, rva, base ) )
		return false;

	return stamping_walk ( program, layout, base, base, 0, path, out );

}

bool ship::stamping_walk ( const stock::list < uint8_t >& program, const pe_layout& layout, uint32_t base, uint32_t at, int32_t depth, resource_leaf& path, stock::list < resource_leaf >& out ) {

	if ( depth >= STAMPING_DEPTH_MOST || static_cast < int64_t > ( at ) + 16 > program.count ( ) )
		return false;

	uint32_t entries = static_cast < uint32_t > ( stamping_read16 ( program, at + 12 ) ) + stamping_read16 ( program, at + 14 );

	if ( static_cast < int64_t > ( at ) + 16 + static_cast < int64_t > ( entries ) * 8 > program.count ( ) )
		return false;

	for ( uint32_t e = 0; e < entries; e++ ) {

		uint32_t name = stamping_read32 ( program, at + 16 + e * 8 );
		uint32_t target = stamping_read32 ( program, at + 20 + e * 8 );
		stock::list < uint16_t > text;
		uint32_t id = name;

		if ( name & STAMPING_NAMED ) {

			id = 0;

			if ( !stamping_string ( program, base + ( name & ~STAMPING_NAMED ), text ) )
				return false;

		}

		if ( depth == 0 ) {

			path.type = id;
			path.type_name = text;

		} else if ( depth == 1 ) {

			path.name = id;
			path.name_text = text;

		} else {

			path.language = id;

		}

		if ( target & STAMPING_NAMED ) {

			if ( depth >= 2 || !stamping_walk ( program, layout, base, base + ( target & ~STAMPING_NAMED ), depth + 1, path, out ) )
				return false;

			continue;

		}

		uint32_t entry = base + target;
		uint32_t data_offset = 0;

		if ( depth != 2 || static_cast < int64_t > ( entry ) + 16 > program.count ( ) || out.count ( ) >= STAMPING_LEAVES_MOST )
			return false;

		uint32_t data_rva = stamping_read32 ( program, entry );
		uint32_t size = stamping_read32 ( program, entry + 4 );

		if ( !stamping_offset ( program, layout, data_rva, data_offset ) || static_cast < int64_t > ( data_offset ) + size > program.count ( ) )
			return false;

		resource_leaf leaf;

		leaf.type = path.type;
		leaf.type_name = path.type_name;
		leaf.name = path.name;
		leaf.name_text = path.name_text;
		leaf.language = path.language;
		leaf.code_page = stamping_read32 ( program, entry + 8 );
		leaf.data.resize ( static_cast < int32_t > ( size ) );
		stock::bytes_copy ( leaf.data.data ( ), program.data ( ) + data_offset, size );
		out.push ( stock::move ( leaf ) );

	}

	return true;

}

bool ship::stamping_string ( const stock::list < uint8_t >& program, uint32_t at, stock::list < uint16_t >& out ) {

	if ( static_cast < int64_t > ( at ) + 2 > program.count ( ) )
		return false;

	uint32_t length = stamping_read16 ( program, at );

	if ( static_cast < int64_t > ( at ) + 2 + static_cast < int64_t > ( length ) * 2 > program.count ( ) )
		return false;

	out.clear ( );

	for ( uint32_t i = 0; i < length; i++ )
		out.push ( stamping_read16 ( program, at + 2 + i * 2 ) );

	return true;

}

void ship::stamping_dib ( const stamp_image& image, stock::list < uint8_t >& out ) {

	uint32_t size = static_cast < uint32_t > ( image.size );
	uint32_t mask_row = ( ( size + 31 ) / 32 ) * 4;
	uint32_t pixels = size * size * 4;

	out.clear ( );
	out.fill ( static_cast < int32_t > ( 40 + pixels + mask_row * size ), 0 );
	stamping_put32 ( out, 0, 40 );
	stamping_put32 ( out, 4, size );
	stamping_put32 ( out, 8, size * 2 );
	stamping_put16 ( out, 12, 1 );
	stamping_put16 ( out, 14, 32 );
	stamping_put32 ( out, 20, pixels + mask_row * size );

	for ( uint32_t y = 0; y < size; y++ )
		for ( uint32_t x = 0; x < size; x++ )
			stamping_put32 ( out, 40 + ( ( size - 1 - y ) * size + x ) * 4, image.pixels [ static_cast < int32_t > ( y * size + x ) ] );

}

bool ship::stamping_png ( const stamp_image& image, stock::list < uint8_t >& out ) {

	image::picture made;

	if ( !made.create ( image.size, image.size, image::layout::RGBA8 ) )
		return false;

	for ( int32_t i = 0; i < image.size * image.size; i++ ) {

		uint32_t color = image.pixels [ i ];

		made.pixels [ i * 4 ] = static_cast < uint8_t > ( ( color >> 16 ) & 0xFFu );
		made.pixels [ i * 4 + 1 ] = static_cast < uint8_t > ( ( color >> 8 ) & 0xFFu );
		made.pixels [ i * 4 + 2 ] = static_cast < uint8_t > ( color & 0xFFu );
		made.pixels [ i * 4 + 3 ] = static_cast < uint8_t > ( ( color >> 24 ) & 0xFFu );

	}

	out.clear ( );

	return image::png_write ( made, out );

}

int32_t ship::stamping_compare ( uint32_t a_id, const stock::list < uint16_t >& a_name, uint32_t b_id, const stock::list < uint16_t >& b_name ) {

	bool a_named = !a_name.empty ( );
	bool b_named = !b_name.empty ( );

	if ( a_named != b_named )
		return a_named ? -1 : 1;

	if ( !a_named )
		return a_id < b_id ? -1 : a_id > b_id ? 1 : 0;

	for ( int32_t i = 0; i < a_name.count ( ) && i < b_name.count ( ); i++ ) {

		uint16_t a = a_name [ i ] >= 'a' && a_name [ i ] <= 'z' ? static_cast < uint16_t > ( a_name [ i ] - 32 ) : a_name [ i ];
		uint16_t b = b_name [ i ] >= 'a' && b_name [ i ] <= 'z' ? static_cast < uint16_t > ( b_name [ i ] - 32 ) : b_name [ i ];

		if ( a != b )
			return a < b ? -1 : 1;

	}

	return a_name.count ( ) < b_name.count ( ) ? -1 : a_name.count ( ) > b_name.count ( ) ? 1 : 0;

}

int32_t ship::stamping_order ( const resource_leaf& a, const resource_leaf& b ) {

	int32_t type = stamping_compare ( a.type, a.type_name, b.type, b.type_name );

	if ( type != 0 )
		return type;

	int32_t name = stamping_compare ( a.name, a.name_text, b.name, b.name_text );

	if ( name != 0 )
		return name;

	return a.language < b.language ? -1 : a.language > b.language ? 1 : 0;

}

void ship::stamping_build ( const stock::list < resource_leaf >& leaves, uint32_t base_rva, stock::list < uint8_t >& out ) {

	stock::list < int32_t > types;
	stock::list < int32_t > names;
	int32_t count = leaves.count ( );

	for ( int32_t i = 0; i < count; i++ ) {

		bool new_type = i == 0 || stamping_compare ( leaves [ i ].type, leaves [ i ].type_name, leaves [ i - 1 ].type, leaves [ i - 1 ].type_name ) != 0;

		if ( new_type )
			types.push ( i );

		if ( new_type || stamping_compare ( leaves [ i ].name, leaves [ i ].name_text, leaves [ i - 1 ].name, leaves [ i - 1 ].name_text ) != 0 )
			names.push ( i );

	}

	auto type_end = [ & ] ( int32_t t ) {

		return t + 1 < types.count ( ) ? types [ t + 1 ] : count;

	};

	auto name_end = [ & ] ( int32_t n ) {

		return n + 1 < names.count ( ) ? names [ n + 1 ] : count;

	};

	stock::list < uint32_t > type_at;
	stock::list < uint32_t > name_at;
	stock::list < uint32_t > type_text_at;
	stock::list < uint32_t > name_text_at;
	stock::list < uint32_t > data_at;
	uint32_t at = 16 + 8 * static_cast < uint32_t > ( types.count ( ) );
	int32_t name_index = 0;

	for ( int32_t t = 0; t < types.count ( ); t++ ) {

		uint32_t inside = 0;

		for ( int32_t n = name_index; n < names.count ( ) && names [ n ] < type_end ( t ); n++ )
			inside++;

		type_at.push ( at );
		at += 16 + 8 * inside;
		name_index += static_cast < int32_t > ( inside );

	}

	for ( int32_t n = 0; n < names.count ( ); n++ ) {

		name_at.push ( at );
		at += 16 + 8 * static_cast < uint32_t > ( name_end ( n ) - names [ n ] );

	}

	uint32_t entries_at = at;

	at += 16 * static_cast < uint32_t > ( count );

	for ( int32_t t = 0; t < types.count ( ); t++ ) {

		type_text_at.push ( at );
		at += leaves [ types [ t ] ].type_name.empty ( ) ? 0 : stamping_align ( 2 + 2 * static_cast < uint32_t > ( leaves [ types [ t ] ].type_name.count ( ) ), 2 );

	}

	for ( int32_t n = 0; n < names.count ( ); n++ ) {

		name_text_at.push ( at );
		at += leaves [ names [ n ] ].name_text.empty ( ) ? 0 : stamping_align ( 2 + 2 * static_cast < uint32_t > ( leaves [ names [ n ] ].name_text.count ( ) ), 2 );

	}

	for ( int32_t i = 0; i < count; i++ ) {

		at = stamping_align ( at, 8 );
		data_at.push ( at );
		at += static_cast < uint32_t > ( leaves [ i ].data.count ( ) );

	}

	out.clear ( );
	out.fill ( static_cast < int32_t > ( stamping_align ( at, 8 ) ), 0 );

	auto directory = [ & ] ( uint32_t where, int32_t named, int32_t numbered ) {

		stamping_put16 ( out, where + 12, static_cast < uint16_t > ( named ) );
		stamping_put16 ( out, where + 14, static_cast < uint16_t > ( numbered ) );

	};

	auto text = [ & ] ( uint32_t where, const stock::list < uint16_t >& letters ) {

		stamping_put16 ( out, where, static_cast < uint16_t > ( letters.count ( ) ) );

		for ( int32_t i = 0; i < letters.count ( ); i++ )
			stamping_put16 ( out, where + 2 + static_cast < uint32_t > ( i ) * 2, letters [ i ] );

	};

	int32_t named_types = 0;

	for ( int32_t t = 0; t < types.count ( ); t++ )
		named_types += leaves [ types [ t ] ].type_name.empty ( ) ? 0 : 1;

	directory ( 0, named_types, types.count ( ) - named_types );
	name_index = 0;

	for ( int32_t t = 0; t < types.count ( ); t++ ) {

		const resource_leaf& first = leaves [ types [ t ] ];
		int32_t named_names = 0;
		int32_t inside = 0;

		stamping_put32 ( out, 16 + 8 * static_cast < uint32_t > ( t ), first.type_name.empty ( ) ? first.type : STAMPING_NAMED | type_text_at [ t ] );
		stamping_put32 ( out, 20 + 8 * static_cast < uint32_t > ( t ), STAMPING_NAMED | type_at [ t ] );

		if ( !first.type_name.empty ( ) )
			text ( type_text_at [ t ], first.type_name );

		for ( int32_t n = name_index; n < names.count ( ) && names [ n ] < type_end ( t ); n++ ) {

			const resource_leaf& named = leaves [ names [ n ] ];
			uint32_t slot = type_at [ t ] + 16 + 8 * static_cast < uint32_t > ( inside );

			named_names += named.name_text.empty ( ) ? 0 : 1;
			stamping_put32 ( out, slot, named.name_text.empty ( ) ? named.name : STAMPING_NAMED | name_text_at [ n ] );
			stamping_put32 ( out, slot + 4, STAMPING_NAMED | name_at [ n ] );

			if ( !named.name_text.empty ( ) )
				text ( name_text_at [ n ], named.name_text );

			directory ( name_at [ n ], 0, name_end ( n ) - names [ n ] );

			for ( int32_t i = names [ n ]; i < name_end ( n ); i++ ) {

				uint32_t leaf_slot = name_at [ n ] + 16 + 8 * static_cast < uint32_t > ( i - names [ n ] );
				uint32_t entry = entries_at + 16 * static_cast < uint32_t > ( i );

				stamping_put32 ( out, leaf_slot, leaves [ i ].language );
				stamping_put32 ( out, leaf_slot + 4, entry );
				stamping_put32 ( out, entry, base_rva + data_at [ i ] );
				stamping_put32 ( out, entry + 4, static_cast < uint32_t > ( leaves [ i ].data.count ( ) ) );
				stamping_put32 ( out, entry + 8, leaves [ i ].code_page );
				stock::bytes_copy ( out.data ( ) + data_at [ i ], leaves [ i ].data.data ( ), leaves [ i ].data.count ( ) );

			}

			inside++;

		}

		directory ( type_at [ t ], named_names, inside - named_names );
		name_index += inside;

	}

}

bool ship::stamping_section ( stock::list < uint8_t >& program, pe_layout& layout, const stock::list < resource_leaf >& leaves, stock::text& why ) {

	if ( layout.sections > 0 ) {

		uint32_t last = layout.table + ( layout.sections - 1 ) * STAMPING_SECTION_BYTES;
		bool ours = stock::bytes_compare ( program.data ( ) + last, STAMPING_SECTION, 6 ) == 0 && program [ last + 6 ] == 0;

		if ( ours && stamping_read32 ( program, layout.optional + 112 + 16 ) == stamping_read32 ( program, last + 12 ) ) {

			uint32_t raw = stamping_read32 ( program, last + 20 );

			if ( raw > 0 && raw <= static_cast < uint32_t > ( program.count ( ) ) )
				program.resize ( static_cast < int32_t > ( raw ) );

			stock::bytes_fill ( program.data ( ) + last, 0, STAMPING_SECTION_BYTES );
			layout.sections--;
			stamping_put16 ( program, layout.header + 6, static_cast < uint16_t > ( layout.sections ) );

		}

	}

	uint32_t table_end = layout.table + layout.sections * STAMPING_SECTION_BYTES;
	uint32_t virtual_end = 0;
	uint32_t raw_end = 0;

	for ( uint32_t s = 0; s < layout.sections; s++ ) {

		uint32_t at = layout.table + s * STAMPING_SECTION_BYTES;
		uint32_t virtual_size = stamping_read32 ( program, at + 8 );
		uint32_t address = stamping_read32 ( program, at + 12 );
		uint32_t raw_size = stamping_read32 ( program, at + 16 );
		uint32_t raw = stamping_read32 ( program, at + 20 );
		uint32_t span = virtual_size > raw_size ? virtual_size : raw_size;

		virtual_end = address + span > virtual_end ? address + span : virtual_end;
		raw_end = raw + raw_size > raw_end ? raw + raw_size : raw_end;

	}

	if ( table_end + STAMPING_SECTION_BYTES > layout.headers_size ) {

		why = stock::text ( "the program has no room for another section" );

		return false;

	}

	uint32_t address = stamping_align ( virtual_end, layout.section_align );
	uint32_t raw = stamping_align ( raw_end > static_cast < uint32_t > ( program.count ( ) ) ? raw_end : static_cast < uint32_t > ( program.count ( ) ), layout.file_align );
	stock::list < uint8_t > section;

	stamping_build ( leaves, address, section );

	uint32_t size = static_cast < uint32_t > ( section.count ( ) );
	uint32_t raw_size = stamping_align ( size, layout.file_align );
	uint32_t initialized = stamping_read32 ( program, layout.optional + 8 );

	program.resize ( static_cast < int32_t > ( raw + raw_size ) );
	stock::bytes_fill ( program.data ( ) + raw, 0, raw_size );
	stock::bytes_copy ( program.data ( ) + raw, section.data ( ), size );
	stock::bytes_fill ( program.data ( ) + table_end, 0, STAMPING_SECTION_BYTES );
	stock::bytes_copy ( program.data ( ) + table_end, STAMPING_SECTION, 6 );
	stamping_put32 ( program, table_end + 8, size );
	stamping_put32 ( program, table_end + 12, address );
	stamping_put32 ( program, table_end + 16, raw_size );
	stamping_put32 ( program, table_end + 20, raw );
	stamping_put32 ( program, table_end + 36, STAMPING_SECTION_FLAGS );
	layout.sections++;
	stamping_put16 ( program, layout.header + 6, static_cast < uint16_t > ( layout.sections ) );
	stamping_put32 ( program, layout.optional + 8, initialized + raw_size );
	stamping_put32 ( program, layout.optional + 56, stamping_align ( address + size, layout.section_align ) );
	stamping_put32 ( program, layout.optional + 64, 0 );
	stamping_put32 ( program, layout.optional + 112 + 16, address );
	stamping_put32 ( program, layout.optional + 112 + 20, size );

	return true;

}

uint32_t ship::stamping_read32 ( const stock::list < uint8_t >& bytes, uint32_t at ) {

	uint32_t value = 0;

	if ( static_cast < int64_t > ( at ) + 4 <= bytes.count ( ) )
		stock::bytes_copy ( &value, bytes.data ( ) + at, 4 );

	return value;

}

uint16_t ship::stamping_read16 ( const stock::list < uint8_t >& bytes, uint32_t at ) {

	uint16_t value = 0;

	if ( static_cast < int64_t > ( at ) + 2 <= bytes.count ( ) )
		stock::bytes_copy ( &value, bytes.data ( ) + at, 2 );

	return value;

}

void ship::stamping_put32 ( stock::list < uint8_t >& bytes, uint32_t at, uint32_t value ) {

	if ( static_cast < int64_t > ( at ) + 4 <= bytes.count ( ) )
		stock::bytes_copy ( bytes.data ( ) + at, &value, 4 );

}

void ship::stamping_put16 ( stock::list < uint8_t >& bytes, uint32_t at, uint16_t value ) {

	if ( static_cast < int64_t > ( at ) + 2 <= bytes.count ( ) )
		stock::bytes_copy ( bytes.data ( ) + at, &value, 2 );

}

uint32_t ship::stamping_align ( uint32_t value, uint32_t step ) {

	return step == 0 ? value : ( value + step - 1 ) / step * step;

}