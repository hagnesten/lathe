#include "code/compile/link/coff/coff.h"
#include "code/compile/link/arm64/arm_reaches/arm_reaches.h"
#include "code/compile/link/reaches/reaches.h"
#include "stock/memory/bytes/bytes.h"

constinit const uint8_t code::coff_big_class [ 16 ] = { 0xC7, 0xA1, 0xBA, 0xD1, 0xEE, 0xBA, 0xA9, 0x4B, 0xAF, 0x20, 0xFA, 0xF6, 0x6A, 0xA4, 0xDC, 0xB8 };

uint16_t code::coff_get16 ( const uint8_t* at ) {

	return static_cast < uint16_t > ( at [ 0 ] | at [ 1 ] << 8 );

}

uint32_t code::coff_get32 ( const uint8_t* at ) {

	return static_cast < uint32_t > ( at [ 0 ] ) | static_cast < uint32_t > ( at [ 1 ] ) << 8 | static_cast < uint32_t > ( at [ 2 ] ) << 16 | static_cast < uint32_t > ( at [ 3 ] ) << 24;

}

uint64_t code::coff_get64 ( const uint8_t* at ) {

	return static_cast < uint64_t > ( coff_get32 ( at ) ) | static_cast < uint64_t > ( coff_get32 ( at + 4 ) ) << 32;

}

void code::coff_put16 ( uint8_t* at, uint16_t value ) {

	at [ 0 ] = static_cast < uint8_t > ( value );
	at [ 1 ] = static_cast < uint8_t > ( value >> 8 );

}

void code::coff_put32 ( uint8_t* at, uint32_t value ) {

	for ( int32_t i = 0; i < 4; i++ )
		at [ i ] = static_cast < uint8_t > ( value >> ( i * 8 ) );

}

void code::coff_put64 ( uint8_t* at, uint64_t value ) {

	for ( int32_t i = 0; i < 8; i++ )
		at [ i ] = static_cast < uint8_t > ( value >> ( i * 8 ) );

}

void code::coff_push16 ( stock::list < uint8_t >& out, uint16_t value ) {

	out.push ( static_cast < uint8_t > ( value ) );
	out.push ( static_cast < uint8_t > ( value >> 8 ) );

}

void code::coff_push32 ( stock::list < uint8_t >& out, uint32_t value ) {

	for ( int32_t i = 0; i < 4; i++ )
		out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

}

void code::coff_push64 ( stock::list < uint8_t >& out, uint64_t value ) {

	for ( int32_t i = 0; i < 8; i++ )
		out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

}

void code::coff_push_natural ( stock::list < uint8_t >& out, uint64_t value ) {

	for ( ; value >= 0x80; value >>= 7 )
		out.push ( static_cast < uint8_t > ( value | 0x80 ) );

	out.push ( static_cast < uint8_t > ( value ) );

}

void code::coff_push_signed ( stock::list < uint8_t >& out, int64_t value ) {

	for ( ; value < -64 || value > 63; value >>= 7 )
		out.push ( static_cast < uint8_t > ( value | 0x80 ) );

	out.push ( static_cast < uint8_t > ( value & 0x7F ) );

}

void code::coff_push_zeros ( stock::list < uint8_t >& out, int64_t count ) {

	for ( int64_t i = 0; i < count; i++ )
		out.push ( 0 );

}

stock::text code::coff_name_text ( const uint8_t* bytes, int32_t most ) {

	int32_t size = 0;

	while ( size < most && bytes [ size ] != 0 )
		size++;

	return stock::text ( reinterpret_cast < const char* > ( bytes ), size );

}

int32_t code::coff_alignment ( uint32_t flags ) {

	uint32_t field = ( flags & COFF_ALIGN_MASK ) >> COFF_ALIGN_SHIFT;

	if ( field == 0 || field > 14 )
		return 16;

	return 1 << ( field - 1 );

}

uint32_t code::coff_alignment_flags ( int32_t align ) {

	uint32_t field = 1;

	while ( field < 14 && ( 1 << ( field - 1 ) ) < align )
		field++;

	return field << COFF_ALIGN_SHIFT;

}

int32_t code::coff_add_section ( coff_object& into, const char* name, uint32_t flags, int32_t align ) {

	coff_section& made = into.sections.emplace ( );

	made.name = stock::text ( name );
	made.flags = ( flags & ~COFF_ALIGN_MASK ) | coff_alignment_flags ( align );

	return into.sections.count ( );

}

int32_t code::coff_add_symbol ( coff_object& into, const stock::text& name, int32_t section, uint32_t value, uint8_t storage ) {

	coff_symbol& made = into.symbols.emplace ( );

	made.name = name;
	made.section = section;
	made.value = value;
	made.storage = storage;

	return into.symbols.count ( ) - 1;

}

bool code::coff_is_note ( const coff_section& one ) {

	return one.name.starts ( COFF_NOTES );

}

bool code::coff_is_global ( const coff_symbol& one ) {

	return one.storage == COFF_STORAGE_EXTERNAL || one.storage == COFF_STORAGE_WEAK_EXTERNAL;

}

bool code::coff_is_big ( const uint8_t* bytes, int64_t size ) {

	if ( size < COFF_BIG_HEADER_SIZE || coff_get16 ( bytes ) != 0 || coff_get16 ( bytes + 2 ) != 0xFFFF || coff_get16 ( bytes + 4 ) < 2 )
		return false;

	return stock::bytes_equal ( bytes + 12, coff_big_class, 16 );

}

bool code::coff_is_import ( const uint8_t* bytes, int64_t size ) {

	return size >= 20 && coff_get16 ( bytes ) == 0 && coff_get16 ( bytes + 2 ) == 0xFFFF && coff_get16 ( bytes + 4 ) == 0;

}

bool code::coff_read ( const uint8_t* bytes, int64_t size, const char* path, coff_object& out, stock::writer& why ) {

	out = coff_object ( );
	out.path = stock::text ( path ? path : "" );

	if ( size < COFF_HEADER_SIZE || size > COFF_MOST_BYTES ) {

		why.add ( "the object file is too short or too large" );

		return false;

	}

	if ( coff_is_import ( bytes, size ) ) {

		why.add ( "this is an import entry, not an object" );

		return false;

	}

	bool big = coff_is_big ( bytes, size );

	if ( !big && coff_get16 ( bytes ) == 0 && coff_get16 ( bytes + 2 ) == 0xFFFF ) {

		why.add ( "this object is in a form the linker does not read; objects built for link-time code generation (/GL) are refused" );

		return false;

	}

	int64_t section_count = big ? coff_get32 ( bytes + 44 ) : coff_get16 ( bytes + 2 );
	int64_t table = big ? coff_get32 ( bytes + 48 ) : coff_get32 ( bytes + 8 );
	int64_t symbol_count = big ? coff_get32 ( bytes + 52 ) : coff_get32 ( bytes + 12 );
	int64_t headers = big ? COFF_BIG_HEADER_SIZE : COFF_HEADER_SIZE + coff_get16 ( bytes + 16 );
	int64_t symbol_size = big ? COFF_BIG_SYMBOL_SIZE : COFF_SYMBOL_SIZE;

	out.machine = big ? coff_get16 ( bytes + 6 ) : coff_get16 ( bytes );

	if ( out.machine != COFF_MACHINE_AMD64 && out.machine != COFF_MACHINE_ARM64 && out.machine != COFF_MACHINE_UNKNOWN ) {

		why.add ( "the object is for a machine this linker does not know (" ).hex ( out.machine, 4 ).add ( ")" );

		return false;

	}

	if ( section_count > COFF_MOST_SECTIONS || symbol_count > COFF_MOST_SYMBOLS || headers + section_count * COFF_SECTION_HEADER_SIZE > size ) {

		why.add ( "the object's section table is damaged" );

		return false;

	}

	if ( symbol_count > 0 && ( table < headers || table + symbol_count * symbol_size > size ) ) {

		why.add ( "the object's symbol table is damaged" );

		return false;

	}

	int64_t strings = symbol_count > 0 ? table + symbol_count * symbol_size : size;
	int64_t strings_size = strings + 4 <= size ? coff_get32 ( bytes + strings ) : 0;

	if ( strings_size < 4 || strings + strings_size > size )
		strings_size = 0;

	auto long_name = [ & ] ( int64_t offset, stock::text& name ) {

		if ( offset < 4 || offset >= strings_size )
			return false;

		name = coff_name_text ( bytes + strings + offset, static_cast < int32_t > ( strings_size - offset ) );

		return true;

	};

	stock::list < stock::list < uint32_t > > raw_targets;

	out.sections.resize ( static_cast < int32_t > ( section_count ) );
	raw_targets.resize ( static_cast < int32_t > ( section_count ) );

	for ( int32_t s = 0; s < section_count; s++ ) {

		const uint8_t* header = bytes + headers + s * COFF_SECTION_HEADER_SIZE;
		coff_section& one = out.sections [ s ];

		one.name = coff_name_text ( header, 8 );

		if ( one.name.size ( ) > 1 && one.name [ 0 ] == '/' ) {

			int64_t offset = 0;
			bool fine = true;

			if ( one.name [ 1 ] == '/' ) {

				for ( int32_t i = 2; i < one.name.size ( ); i++ ) {

					char c = one.name [ i ];
					int32_t digit = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1;

					fine = fine && digit >= 0;
					offset = offset * 64 + ( digit < 0 ? 0 : digit );

				}

			} else {

				for ( int32_t i = 1; i < one.name.size ( ); i++ ) {

					fine = fine && one.name [ i ] >= '0' && one.name [ i ] <= '9';
					offset = offset * 10 + ( one.name [ i ] - '0' );

				}

			}

			if ( !fine || !long_name ( offset, one.name ) ) {

				why.add ( "a section name points outside the string table" );

				return false;

			}

		}

		int64_t raw_size = coff_get32 ( header + 16 );
		int64_t raw_at = coff_get32 ( header + 20 );
		int64_t relocations_at = coff_get32 ( header + 24 );
		int64_t relocation_count = coff_get16 ( header + 32 );

		one.flags = coff_get32 ( header + 36 );
		one.size = raw_size;

		if ( ( one.flags & COFF_UNINITIALIZED ) && raw_size > COFF_MOST_ZEROED ) {

			why.add ( "section " ).add ( one.name ).add ( " asks for more zeroed memory than an image may hold" );

			return false;

		}

		if ( ( one.flags & COFF_UNINITIALIZED ) == 0 && raw_size > 0 ) {

			if ( raw_at <= 0 || raw_at + raw_size > size ) {

				why.add ( "the bytes of section " ).add ( one.name ).add ( " lie outside the file" );

				return false;

			}

			one.bytes.add ( bytes + raw_at, static_cast < int32_t > ( raw_size ) );

		}

		if ( relocation_count == 0 )
			continue;

		int64_t first = 0;

		if ( ( one.flags & COFF_RELOCATIONS_OVERFLOW ) && relocation_count == 0xFFFF ) {

			if ( relocations_at + COFF_RELOCATION_SIZE > size ) {

				why.add ( "the relocations of section " ).add ( one.name ).add ( " lie outside the file" );

				return false;

			}

			relocation_count = coff_get32 ( bytes + relocations_at );
			first = 1;

		}

		if ( relocations_at <= 0 || relocation_count > size / COFF_RELOCATION_SIZE || relocations_at + relocation_count * COFF_RELOCATION_SIZE > size ) {

			why.add ( "the relocations of section " ).add ( one.name ).add ( " lie outside the file" );

			return false;

		}

		for ( int64_t r = first; r < relocation_count; r++ ) {

			const uint8_t* at = bytes + relocations_at + r * COFF_RELOCATION_SIZE;
			coff_relocation& moved = one.relocations.emplace ( );

			moved.offset = coff_get32 ( at );
			moved.kind = coff_get16 ( at + 8 );
			raw_targets [ s ].push ( coff_get32 ( at + 4 ) );

		}

	}

	stock::list < int32_t > raw_to_mine;

	if ( !coff_read_symbols ( bytes, size, big, table, symbol_count, out, raw_to_mine, why ) )
		return false;

	for ( int32_t s = 0; s < out.sections.count ( ); s++ ) {

		coff_section& one = out.sections [ s ];

		for ( int32_t r = 0; r < one.relocations.count ( ); r++ ) {

			uint32_t raw = raw_targets [ s ] [ r ];
			coff_relocation& moved = one.relocations [ r ];
			int64_t width = reaches_width ( out.machine, moved.kind );

			if ( raw >= static_cast < uint32_t > ( raw_to_mine.count ( ) ) || raw_to_mine [ static_cast < int32_t > ( raw ) ] < 0 ) {

				why.add ( "a relocation in section " ).add ( one.name ).add ( " names a symbol that does not exist" );

				return false;

			}

			if ( static_cast < int64_t > ( moved.offset ) + width > one.size || ( ( one.flags & COFF_UNINITIALIZED ) && width > 0 ) ) {

				why.add ( "a relocation in section " ).add ( one.name ).add ( " lies outside its bytes" );

				return false;

			}

			moved.symbol = raw_to_mine [ static_cast < int32_t > ( raw ) ];

			if ( out.machine == COFF_MACHINE_ARM64 && arm_reaches_in_code ( moved.kind ) )
				moved.addend = arm_reaches_written ( one.bytes.data ( ) + moved.offset, moved.kind );

		}

	}

	return true;

}

bool code::coff_read_symbols ( const uint8_t* bytes, int64_t size, bool big, int64_t table, int64_t count, coff_object& out, stock::list < int32_t >& raw_to_mine, stock::writer& why ) {

	int64_t symbol_size = big ? COFF_BIG_SYMBOL_SIZE : COFF_SYMBOL_SIZE;
	int64_t strings = table + count * symbol_size;
	int64_t strings_size = count > 0 && strings + 4 <= size ? coff_get32 ( bytes + strings ) : 0;
	stock::list < int64_t > fallbacks;

	if ( strings_size < 4 || strings + strings_size > size )
		strings_size = 0;

	raw_to_mine.fill ( static_cast < int32_t > ( count ), -1 );

	for ( int64_t i = 0; i < count; i++ ) {

		const uint8_t* record = bytes + table + i * symbol_size;
		coff_symbol& one = out.symbols.emplace ( );
		int32_t aux = big ? record [ 19 ] : record [ 17 ];

		if ( i + aux >= count ) {

			why.add ( "the last symbol's extra records run past the table" );

			return false;

		}

		if ( coff_get32 ( record ) == 0 ) {

			int64_t offset = coff_get32 ( record + 4 );

			if ( offset < 4 || offset >= strings_size ) {

				why.add ( "a symbol name points outside the string table" );

				return false;

			}

			one.name = coff_name_text ( bytes + strings + offset, static_cast < int32_t > ( strings_size - offset ) );

		} else {

			one.name = coff_name_text ( record, 8 );

		}

		one.value = coff_get32 ( record + 8 );
		one.section = big ? static_cast < int32_t > ( coff_get32 ( record + 12 ) ) : static_cast < int16_t > ( coff_get16 ( record + 12 ) );
		one.type = coff_get16 ( record + ( big ? 16 : 14 ) );
		one.storage = big ? record [ 18 ] : record [ 16 ];
		raw_to_mine [ static_cast < int32_t > ( i ) ] = out.symbols.count ( ) - 1;
		fallbacks.push ( -1 );

		if ( one.section > out.sections.count ( ) || one.section < COFF_DEBUG ) {

			if ( one.storage != COFF_STORAGE_FILE ) {

				why.add ( "symbol " ).add ( one.name ).add ( " names a section that does not exist" );

				return false;

			}

			one.section = COFF_DEBUG;

		}

		const uint8_t* extra = record + symbol_size;

		if ( aux > 0 && one.storage == COFF_STORAGE_STATIC && one.section > 0 && one.value == 0 ) {

			coff_section& owner = out.sections [ one.section - 1 ];

			one.definition = true;

			if ( owner.flags & COFF_LINK_COMDAT ) {

				owner.pick = extra [ 14 ];

				if ( owner.pick == COFF_PICK_ASSOCIATIVE )
					owner.associate = static_cast < int32_t > ( coff_get16 ( extra + 12 ) | ( big ? static_cast < uint32_t > ( coff_get16 ( extra + 16 ) ) << 16 : 0u ) );

				if ( owner.pick == COFF_PICK_ASSOCIATIVE && ( owner.associate <= 0 || owner.associate > out.sections.count ( ) || owner.associate == one.section ) ) {

					why.add ( "section " ).add ( owner.name ).add ( " follows a section that does not exist" );

					return false;

				}

			}

		}

		if ( aux > 0 && one.storage == COFF_STORAGE_WEAK_EXTERNAL ) {

			fallbacks.back ( ) = coff_get32 ( extra );
			one.search = coff_get32 ( extra + 4 );

		}

		i += aux;

	}

	for ( int32_t s = 0; s < out.symbols.count ( ); s++ ) {

		if ( fallbacks [ s ] < 0 )
			continue;

		if ( fallbacks [ s ] >= raw_to_mine.count ( ) || raw_to_mine [ static_cast < int32_t > ( fallbacks [ s ] ) ] < 0 ) {

			why.add ( "weak symbol " ).add ( out.symbols [ s ].name ).add ( " falls back to a symbol that does not exist" );

			return false;

		}

		out.symbols [ s ].fallback = raw_to_mine [ static_cast < int32_t > ( fallbacks [ s ] ) ];

	}

	for ( coff_section& one : out.sections )
		if ( ( one.flags & COFF_LINK_COMDAT ) && one.pick == 0 )
			one.pick = COFF_PICK_ANY;

	return true;

}

void code::coff_write ( const coff_object& from, stock::list < uint8_t >& out ) {

	bool big = from.sections.count ( ) > COFF_MOST_SMALL_SECTIONS;
	int64_t header_size = big ? COFF_BIG_HEADER_SIZE : COFF_HEADER_SIZE;
	int64_t symbol_size = big ? COFF_BIG_SYMBOL_SIZE : COFF_SYMBOL_SIZE;
	stock::list < uint8_t > strings;
	stock::list < int32_t > raw;
	int32_t raw_count = 0;

	coff_push32 ( strings, 0 );

	auto add_string = [ & ] ( const stock::text& name ) {

		uint32_t offset = static_cast < uint32_t > ( strings.count ( ) );

		strings.add ( reinterpret_cast < const uint8_t* > ( name.get ( ) ), name.size ( ) );
		strings.push ( 0 );

		return offset;

	};

	for ( const coff_symbol& one : from.symbols ) {

		raw.push ( raw_count );
		raw_count += 1 + ( one.definition || one.fallback >= 0 ? 1 : 0 );

	}

	out.clear ( );
	coff_push_zeros ( out, header_size + from.sections.count ( ) * COFF_SECTION_HEADER_SIZE );

	for ( int32_t s = 0; s < from.sections.count ( ); s++ ) {

		const coff_section& one = from.sections [ s ];
		uint8_t* header = nullptr;
		int64_t raw_at = 0;
		int64_t relocations_at = 0;
		bool overflow = one.relocations.count ( ) >= 0xFFFF;

		if ( ( one.flags & COFF_UNINITIALIZED ) == 0 && one.size > 0 ) {

			raw_at = out.count ( );
			out.add ( one.bytes.data ( ), one.bytes.count ( ) );
			coff_push_zeros ( out, one.size - one.bytes.count ( ) );

		}

		if ( !one.relocations.empty ( ) ) {

			relocations_at = out.count ( );

			if ( overflow ) {

				coff_push32 ( out, static_cast < uint32_t > ( one.relocations.count ( ) + 1 ) );
				coff_push32 ( out, 0 );
				coff_push16 ( out, 0 );

			}

			for ( const coff_relocation& moved : one.relocations ) {

				coff_push32 ( out, moved.offset );
				coff_push32 ( out, static_cast < uint32_t > ( raw [ moved.symbol ] ) );
				coff_push16 ( out, moved.kind );

			}

		}

		header = out.data ( ) + header_size + s * COFF_SECTION_HEADER_SIZE;

		if ( one.name.size ( ) <= 8 ) {

			stock::bytes_copy ( header, one.name.get ( ), one.name.size ( ) );

		} else {

			uint32_t offset = add_string ( one.name );
			stock::writer spelled;

			if ( offset <= 9999999 ) {

				spelled.letter ( '/' ).natural ( offset );

			} else {

				const char* digits = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

				spelled.add ( "//" );

				for ( int32_t shift = 30; shift >= 0; shift -= 6 )
					spelled.letter ( digits [ ( offset >> shift ) & 63 ] );

			}

			stock::bytes_copy ( header, spelled.get ( ), spelled.size ( ) );

		}

		coff_put32 ( header + 16, static_cast < uint32_t > ( one.size ) );
		coff_put32 ( header + 20, static_cast < uint32_t > ( raw_at ) );
		coff_put32 ( header + 24, static_cast < uint32_t > ( relocations_at ) );
		coff_put16 ( header + 32, static_cast < uint16_t > ( overflow ? 0xFFFF : one.relocations.count ( ) ) );
		coff_put32 ( header + 36, one.flags | ( overflow ? COFF_RELOCATIONS_OVERFLOW : 0u ) );

	}

	int64_t table = out.count ( );

	for ( const coff_symbol& one : from.symbols ) {

		int64_t at = out.count ( );

		coff_push_zeros ( out, symbol_size );

		uint8_t* record = out.data ( ) + at;

		if ( one.name.size ( ) <= 8 )
			stock::bytes_copy ( record, one.name.get ( ), one.name.size ( ) );
		else
			coff_put32 ( record + 4, add_string ( one.name ) );

		coff_put32 ( record + 8, one.value );

		if ( big ) {

			coff_put32 ( record + 12, static_cast < uint32_t > ( one.section ) );
			coff_put16 ( record + 16, one.type );
			record [ 18 ] = one.storage;
			record [ 19 ] = one.definition || one.fallback >= 0 ? 1 : 0;

		} else {

			coff_put16 ( record + 12, static_cast < uint16_t > ( one.section ) );
			coff_put16 ( record + 14, one.type );
			record [ 16 ] = one.storage;
			record [ 17 ] = one.definition || one.fallback >= 0 ? 1 : 0;

		}

		if ( one.definition && one.section > 0 ) {

			const coff_section& owner = from.sections [ one.section - 1 ];
			int64_t extra = out.count ( );

			coff_push_zeros ( out, symbol_size );

			uint8_t* aux = out.data ( ) + extra;

			coff_put32 ( aux, static_cast < uint32_t > ( owner.size ) );
			coff_put16 ( aux + 4, static_cast < uint16_t > ( owner.relocations.count ( ) >= 0xFFFF ? 0xFFFF : owner.relocations.count ( ) ) );

			if ( owner.flags & COFF_LINK_COMDAT ) {

				coff_put16 ( aux + 12, static_cast < uint16_t > ( owner.associate ) );
				aux [ 14 ] = owner.pick;

				if ( big )
					coff_put16 ( aux + 16, static_cast < uint16_t > ( owner.associate >> 16 ) );

			}

		} else if ( one.fallback >= 0 ) {

			int64_t extra = out.count ( );

			coff_push_zeros ( out, symbol_size );
			coff_put32 ( out.data ( ) + extra, static_cast < uint32_t > ( raw [ one.fallback ] ) );
			coff_put32 ( out.data ( ) + extra + 4, one.search );

		}

	}

	coff_put32 ( strings.data ( ), static_cast < uint32_t > ( strings.count ( ) ) );
	out.add ( strings.data ( ), strings.count ( ) );

	if ( big ) {

		coff_put16 ( out.data ( ), 0 );
		coff_put16 ( out.data ( ) + 2, 0xFFFF );
		coff_put16 ( out.data ( ) + 4, 2 );
		coff_put16 ( out.data ( ) + 6, from.machine );
		stock::bytes_copy ( out.data ( ) + 12, coff_big_class, 16 );
		coff_put32 ( out.data ( ) + 44, static_cast < uint32_t > ( from.sections.count ( ) ) );
		coff_put32 ( out.data ( ) + 48, static_cast < uint32_t > ( table ) );
		coff_put32 ( out.data ( ) + 52, static_cast < uint32_t > ( raw_count ) );

		return;

	}

	coff_put16 ( out.data ( ), from.machine );
	coff_put16 ( out.data ( ) + 2, static_cast < uint16_t > ( from.sections.count ( ) ) );
	coff_put32 ( out.data ( ) + 8, static_cast < uint32_t > ( table ) );
	coff_put32 ( out.data ( ) + 12, static_cast < uint32_t > ( raw_count ) );

}