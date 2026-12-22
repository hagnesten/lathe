#include "code/compile/link/elf_object/elf_object.h"
#include "stock/memory/bytes/bytes.h"

constinit const code::elf_object_called code::elf_object_names [ ELF_OBJECT_NAMED ] = {
	{ ".text$mn", ".text" },
	{ ".rdata", ELF_OBJECT_PLAIN },
	{ ".rdata", ELF_OBJECT_SEALED },
	{ ".tls$", ".tdata" },
	{ ".CRT$XCU", ".init_array" },
	{ ".drectve", ELF_OBJECT_DIRECTIVES }
};

bool code::elf_object_is ( const uint8_t* bytes, int64_t size ) {

	return size >= ELF_OBJECT_HEADER && coff_get32 ( bytes ) == 0x464C457Fu;

}

bool code::elf_object_read_text ( const elf_reading& r, uint32_t table, uint32_t at, stock::text& out ) {

	if ( table >= static_cast < uint32_t > ( r.headers.count ( ) ) )
		return false;

	const elf_header& names = r.headers [ static_cast < int32_t > ( table ) ];

	if ( names.kind != ELF_OBJECT_NAMES || at >= names.size )
		return false;

	int64_t left = names.size - at;

	out = coff_name_text ( r.bytes + names.file_at + at, static_cast < int32_t > ( left ) );
	return out.size ( ) < left;

}

bool code::elf_object_read_headers ( elf_reading& r ) {

	int64_t table = static_cast < int64_t > ( coff_get64 ( r.bytes + 40 ) );
	int64_t count = coff_get16 ( r.bytes + 60 );
	uint32_t names = coff_get16 ( r.bytes + 62 );

	if ( table < ELF_OBJECT_HEADER || table > r.size - ELF_OBJECT_SECTION || coff_get16 ( r.bytes + 58 ) != ELF_OBJECT_SECTION )
		return false;

	if ( count == 0 )
		count = static_cast < int64_t > ( coff_get64 ( r.bytes + table + 32 ) );

	if ( names == ELF_OBJECT_ELSEWHERE )
		names = coff_get32 ( r.bytes + table + 40 );

	if ( count < 1 || count > ( r.size - table ) / ELF_OBJECT_SECTION )
		return false;

	for ( int64_t i = 0; i < count; i++ ) {

		const uint8_t* at = r.bytes + table + i * ELF_OBJECT_SECTION;
		elf_header& one = r.headers.emplace ( );

		one.name_at = coff_get32 ( at );
		one.kind = coff_get32 ( at + 4 );
		one.flags = coff_get64 ( at + 8 );
		one.file_at = static_cast < int64_t > ( coff_get64 ( at + 24 ) );
		one.size = static_cast < int64_t > ( coff_get64 ( at + 32 ) );
		one.link = coff_get32 ( at + 40 );
		one.info = coff_get32 ( at + 44 );
		one.align = static_cast < int64_t > ( coff_get64 ( at + 48 ) );
		one.step = static_cast < int64_t > ( coff_get64 ( at + 56 ) );

		bool in_file = one.kind != 0 && one.kind != ELF_OBJECT_ZEROED;

		if ( i > 0 && ( one.size < 0 || ( in_file && ( one.file_at < 0 || one.file_at > r.size || one.size > r.size - one.file_at ) ) ) )
			return false;

	}

	for ( int32_t i = 1; i < r.headers.count ( ); i++ )
		if ( !elf_object_read_text ( r, names, r.headers [ i ].name_at, r.headers [ i ].name ) )
			return false;

	return true;

}

bool code::elf_object_read_symbols ( elf_reading& r ) {

	const elf_header* table = nullptr;
	const elf_header* numbers = nullptr;

	for ( const elf_header& one : r.headers ) {

		if ( one.kind == ELF_OBJECT_SYMBOLS )
			table = &one;

		if ( one.kind == ELF_OBJECT_NUMBERS )
			numbers = &one;

	}

	if ( !table )
		return true;

	int64_t count = table->size / ELF_OBJECT_SYMBOL;

	if ( numbers && numbers->size / 4 < count )
		return false;

	for ( int64_t i = 0; i < count; i++ ) {

		const uint8_t* at = r.bytes + table->file_at + i * ELF_OBJECT_SYMBOL;
		elf_symbol_entry& one = r.symbols.emplace ( );
		int32_t section = coff_get16 ( at + 6 );

		one.bind = at [ 4 ] >> 4;
		one.kind = at [ 4 ] & 15;
		one.value = coff_get64 ( at + 8 );
		one.size = coff_get64 ( at + 16 );

		if ( section == ELF_OBJECT_ELSEWHERE && numbers )
			section = static_cast < int32_t > ( coff_get32 ( r.bytes + numbers->file_at + i * 4 ) );
		else if ( section >= ELF_OBJECT_FIRST_SPECIAL && section != ELF_OBJECT_NO_VALUE && section != ELF_OBJECT_COMMON )
			return false;
		else if ( section >= ELF_OBJECT_FIRST_SPECIAL )
			section = -section;

		if ( section >= r.headers.count ( ) || !elf_object_read_text ( r, table->link, coff_get32 ( at ), one.name ) )
			return false;

		one.section = section;

	}

	return true;

}

bool code::elf_object_add_sections ( elf_reading& r ) {

	r.section_of.fill ( r.headers.count ( ), 0 );

	for ( int32_t i = 1; i < r.headers.count ( ); i++ ) {

		const elf_header& one = r.headers [ i ];
		bool directives = one.name == ELF_OBJECT_DIRECTIVES;
		bool note = one.name.starts ( COFF_NOTES ) && ( one.flags & ELF_OBJECT_COMPRESSED ) == 0;
		bool starters = one.name.starts ( ".init_array" );
		bool zeroed = one.kind == ELF_OBJECT_ZEROED;
		bool sealed = one.name.starts ( ELF_OBJECT_SEALED ) || starters;

		if ( ( ( one.flags & ELF_OBJECT_LOADED ) == 0 && !directives && !note ) || one.name == ".eh_frame" || one.name.starts ( ".note" ) )
			continue;

		if ( one.kind != ELF_OBJECT_BYTES && one.kind != ELF_OBJECT_STARTERS && !zeroed ) {

			r.why->add ( "the section " ).add ( one.name ).add ( " is of a kind this linker does not read" );
			return false;

		}

		if ( one.align > ELF_OBJECT_MOST_ALIGN || ( zeroed && one.size > COFF_MOST_ZEROED ) ) {

			r.why->add ( "the section " ).add ( one.name ).add ( " is too large or asks for too large an alignment" );
			return false;

		}

		uint32_t flags = one.flags & ELF_OBJECT_EXECUTE ? COFF_CODE | COFF_EXECUTE | COFF_READ : zeroed ? COFF_UNINITIALIZED | COFF_READ : COFF_INITIALIZED | COFF_READ;

		if ( directives )
			flags = COFF_LINK_INFO | COFF_LINK_REMOVE;
		else if ( note )
			flags |= COFF_DISCARDABLE;
		else if ( ( one.flags & ELF_OBJECT_WRITE ) && !sealed )
			flags |= COFF_WRITE;

		stock::text name = one.name;

		if ( one.flags & ELF_OBJECT_THREADS )
			name = stock::text ( ".tls$" );
		else if ( starters )
			name = stock::writer ( ).add ( ".CRT$XCC" ).add ( one.name.part ( 11, one.name.size ( ) - 11 ) ).take ( );

		for ( const elf_object_called& known : elf_object_names )
			if ( one.name == known.written )
				name = stock::text ( known.linked );

		int32_t made = coff_add_section ( *r.out, name.get ( ), flags, static_cast < int32_t > ( one.align > 0 ? one.align : 1 ) );

		r.out->sections [ made - 1 ].size = one.size;
		r.section_of [ i ] = made;

		if ( !zeroed )
			r.out->sections [ made - 1 ].bytes.add ( r.bytes + one.file_at, static_cast < int32_t > ( one.size ) );

	}

	return true;

}

bool code::elf_object_add_groups ( elf_reading& r ) {

	r.symbol_of.fill ( r.symbols.count ( ), -1 );

	for ( const elf_header& group : r.headers ) {

		if ( group.kind != ELF_OBJECT_GROUP || group.size < 4 || ( coff_get32 ( r.bytes + group.file_at ) & 1 ) == 0 )
			continue;

		if ( group.info >= static_cast < uint32_t > ( r.symbols.count ( ) ) )
			return false;

		int32_t named = static_cast < int32_t > ( group.info );
		const elf_symbol_entry& sign = r.symbols [ named ];
		stock::list < int32_t > members;
		int32_t leader = 0;

		for ( int64_t at = 4; at + 4 <= group.size; at += 4 ) {

			uint32_t member = coff_get32 ( r.bytes + group.file_at + at );

			if ( member >= static_cast < uint32_t > ( r.headers.count ( ) ) )
				return false;

			int32_t section = r.section_of [ static_cast < int32_t > ( member ) ];

			if ( section == 0 )
				continue;

			members.push ( section );

			if ( leader == 0 || static_cast < int32_t > ( member ) == sign.section )
				leader = section;

		}

		if ( leader == 0 )
			continue;

		for ( int32_t section : members ) {

			coff_section& one = r.out->sections [ section - 1 ];

			one.flags |= COFF_LINK_COMDAT;
			one.pick = section == leader ? COFF_PICK_ANY : COFF_PICK_ASSOCIATIVE;
			one.associate = section == leader ? 0 : leader;

		}

		bool inside = sign.section > 0 && r.section_of [ sign.section ] == leader && sign.kind != ELF_OBJECT_SECTION_SYMBOL;
		int32_t made = coff_add_symbol ( *r.out, sign.name, leader, inside ? static_cast < uint32_t > ( sign.value ) : 0, COFF_STORAGE_EXTERNAL );

		if ( inside ) {

			r.out->symbols [ made ].type = sign.kind == ELF_OBJECT_FUNCTION ? COFF_TYPE_FUNCTION : 0;
			r.symbol_of [ named ] = made;

		}

	}

	return true;

}

int32_t code::elf_object_zero ( elf_reading& r ) {

	return coff_add_symbol ( *r.out, stock::text ( "nothing" ), COFF_ABSOLUTE, 0, COFF_STORAGE_STATIC );

}

bool code::elf_object_add_symbols ( elf_reading& r ) {

	for ( int32_t i = 0; i < r.symbols.count ( ); i++ ) {

		const elf_symbol_entry& one = r.symbols [ i ];
		bool weak = one.bind == ELF_OBJECT_WEAK;
		int32_t section = one.section > 0 ? r.section_of [ one.section ] : one.section == -ELF_OBJECT_NO_VALUE ? COFF_ABSOLUTE : COFF_UNDEFINED;
		uint64_t value = one.section == -ELF_OBJECT_COMMON ? one.size : one.value;

		if ( r.symbol_of [ i ] >= 0 || one.kind == ELF_OBJECT_FILE || ( one.section > 0 && section == 0 ) )
			continue;

		if ( i == 0 ) {

			r.symbol_of [ i ] = elf_object_zero ( r );
			continue;

		}

		if ( one.kind == ELF_OBJECT_CHOSEN_AT_START || value > 0x7FFFFFFFull ) {

			r.why->add ( one.name ).add ( one.kind == ELF_OBJECT_CHOSEN_AT_START ? " is chosen when the program starts, which this linker does not do yet" : " lies past 2 GB" );
			return false;

		}

		bool local = one.bind == ELF_OBJECT_LOCAL;
		int32_t made = weak && section == COFF_UNDEFINED ? elf_object_zero ( r ) : coff_add_symbol ( *r.out, one.name, section, static_cast < uint32_t > ( value ), local || weak ? COFF_STORAGE_STATIC : COFF_STORAGE_EXTERNAL );
		uint16_t type = one.kind == ELF_OBJECT_FUNCTION ? COFF_TYPE_FUNCTION : 0;

		r.out->symbols [ made ].definition = one.kind == ELF_OBJECT_SECTION_SYMBOL;
		r.out->symbols [ made ].type = type;

		if ( weak ) {

			int32_t fallback = made;

			made = coff_add_symbol ( *r.out, one.name, COFF_UNDEFINED, 0, COFF_STORAGE_WEAK_EXTERNAL );
			r.out->symbols [ made ].type = type;
			r.out->symbols [ made ].fallback = fallback;
			r.out->symbols [ made ].search = COFF_WEAK_LIBRARY;

		}

		r.symbol_of [ i ] = made;

	}

	return true;

}

int32_t code::elf_object_slot ( elf_reading& r, int32_t symbol ) {

	if ( r.slot_of [ symbol ] >= 0 )
		return r.slot_of [ symbol ];

	int32_t section = coff_add_section ( *r.out, ".rdata", COFF_INITIALIZED | COFF_READ | COFF_LINK_COMDAT, 8 );
	coff_section& one = r.out->sections [ section - 1 ];
	coff_relocation& moved = one.relocations.emplace ( );

	one.size = 8;
	one.bytes.fill ( 8, 0 );
	moved.symbol = symbol;
	moved.kind = COFF_AMD64_ADDR64;
	r.slot_of [ symbol ] = coff_add_symbol ( *r.out, stock::text ( "address" ), section, 0, COFF_STORAGE_STATIC );
	return r.slot_of [ symbol ];

}

bool code::elf_object_thread_load ( stock::list < uint8_t >& bytes, int64_t offset ) {

	if ( offset < 3 )
		return false;

	uint8_t* at = bytes.data ( ) + offset - 3;
	uint8_t reg = at [ 2 ] >> 3 & 7;

	if ( ( at [ 0 ] & 0xFB ) != 0x48 || ( at [ 1 ] != 0x8B && at [ 1 ] != 0x03 ) || ( at [ 2 ] & 0xC7 ) != 5 )
		return false;

	at [ 0 ] = at [ 0 ] & 4 ? 0x49 : 0x48;
	at [ 1 ] = at [ 1 ] == 0x8B ? 0xC7 : 0x81;
	at [ 2 ] = static_cast < uint8_t > ( 0xC0 | reg );
	return true;

}

bool code::elf_object_relocate ( elf_reading& r, int32_t section, int64_t offset, uint32_t symbol, uint32_t kind, int64_t addend ) {

	stock::list < uint8_t >& bytes = r.out->sections [ section - 1 ].bytes;
	bool code = ( r.out->sections [ section - 1 ].flags & COFF_EXECUTE ) != 0;
	bool note = coff_is_note ( r.out->sections [ section - 1 ] );
	bool wide = kind == ELF_OBJECT_ADDRESS;
	bool distance = kind == ELF_OBJECT_DISTANCE || kind == ELF_OBJECT_CALL;
	bool slot = kind == ELF_OBJECT_SLOT || kind == ELF_OBJECT_SLOT_SHORT || kind == ELF_OBJECT_SLOT_LONG;
	bool thread = kind == ELF_OBJECT_THREAD_OFFSET || kind == ELF_OBJECT_THREAD_SLOT;
	int64_t held = distance || slot || kind == ELF_OBJECT_THREAD_SLOT ? addend + 4 : addend;

	if ( kind == 0 )
		return true;

	if ( note && ( ( !wide && kind != ELF_OBJECT_ADDRESS32 ) || symbol >= static_cast < uint32_t > ( r.symbols.count ( ) ) || r.symbol_of [ static_cast < int32_t > ( symbol ) ] < 0 ) )
		return true;

	if ( !wide && !distance && !slot && !thread && ( kind != ELF_OBJECT_ADDRESS32 || code ) ) {

		r.why->add ( "relocation kind " ).number ( static_cast < int64_t > ( kind ) ).add ( " is not one this linker applies; build the object with -fPIE" );
		return false;

	}

	if ( symbol >= static_cast < uint32_t > ( r.symbols.count ( ) ) || r.symbol_of [ static_cast < int32_t > ( symbol ) ] < 0 || offset < 0 || offset > bytes.count ( ) - ( wide ? 8 : 4 ) || ( !wide && held != static_cast < int32_t > ( held ) ) )
		return false;

	if ( kind == ELF_OBJECT_THREAD_SLOT && !elf_object_thread_load ( bytes, offset ) ) {

		r.why->add ( "a thread variable is reached by an instruction this linker does not know" );
		return false;

	}

	coff_relocation moved;

	moved.offset = static_cast < uint32_t > ( offset );
	moved.symbol = r.symbol_of [ static_cast < int32_t > ( symbol ) ];
	moved.kind = wide ? COFF_AMD64_ADDR64 : distance || slot ? COFF_AMD64_REL32 : thread || note ? COFF_AMD64_SECREL : COFF_AMD64_ADDR32NB;

	if ( wide )
		coff_put64 ( bytes.data ( ) + offset, static_cast < uint64_t > ( held ) );
	else
		coff_put32 ( bytes.data ( ) + offset, static_cast < uint32_t > ( held ) );

	if ( slot )
		moved.symbol = elf_object_slot ( r, moved.symbol );

	r.out->sections [ section - 1 ].relocations.push ( moved );
	return true;

}

bool code::elf_object_add_relocations ( elf_reading& r ) {

	r.slot_of.fill ( r.out->symbols.count ( ), -1 );

	for ( const elf_header& one : r.headers ) {

		if ( one.kind != ELF_OBJECT_RELOCATIONS )
			continue;

		if ( one.info >= static_cast < uint32_t > ( r.headers.count ( ) ) )
			return false;

		int32_t section = r.section_of [ static_cast < int32_t > ( one.info ) ];

		if ( section == 0 )
			continue;

		for ( int64_t at = 0; at + ELF_OBJECT_RELOCATION <= one.size; at += ELF_OBJECT_RELOCATION ) {

			const uint8_t* from = r.bytes + one.file_at + at;

			if ( !elf_object_relocate ( r, section, static_cast < int64_t > ( coff_get64 ( from ) ), coff_get32 ( from + 12 ), coff_get32 ( from + 8 ), static_cast < int64_t > ( coff_get64 ( from + 16 ) ) ) )
				return false;

		}

	}

	return true;

}

bool code::elf_object_read ( const uint8_t* bytes, int64_t size, const char* path, coff_object& out, stock::writer& why ) {

	elf_reading r;

	out = coff_object ( );
	out.path = stock::text ( path );
	out.system = os::system_kind::LINUX;
	r.bytes = bytes;
	r.size = size;
	r.out = &out;
	r.why = &why;

	if ( !elf_object_is ( bytes, size ) || size > COFF_MOST_BYTES || bytes [ 4 ] != 2 || bytes [ 5 ] != 1 || coff_get16 ( bytes + 16 ) != ELF_OBJECT_MOVABLE_PARTS || coff_get16 ( bytes + 18 ) != ELF_OBJECT_AMD64 ) {

		why.add ( "this is not an x86-64 object for Linux" );
		return false;

	}

	bool fine = elf_object_read_headers ( r ) && elf_object_read_symbols ( r ) && elf_object_add_sections ( r ) && elf_object_add_groups ( r ) && elf_object_add_symbols ( r ) && elf_object_add_relocations ( r );

	if ( !fine && why.empty ( ) )
		why.add ( "the object is damaged" );

	return fine;

}

bool code::elf_object_left_out ( const coff_section& one ) {

	return ( one.flags & ( COFF_LINK_INFO | COFF_LINK_REMOVE ) ) != 0 && one.name != ".drectve";

}

int32_t code::elf_object_leader ( const coff_object& from, int32_t section ) {

	const coff_section& one = from.sections [ section - 1 ];

	if ( ( one.flags & COFF_LINK_COMDAT ) == 0 )
		return 0;

	return one.pick == COFF_PICK_ASSOCIATIVE ? one.associate : section;

}

code::elf_header code::elf_object_header_of ( const coff_section& one ) {

	elf_header made;
	bool code = ( one.flags & COFF_EXECUTE ) != 0;
	bool written = ( one.flags & COFF_WRITE ) != 0;
	bool zeroed = ( one.flags & COFF_UNINITIALIZED ) != 0;
	bool threads = one.name.starts ( ".tls" );
	bool starters = one.name.starts ( ".CRT$XC" );
	bool moved = !code && !written && !one.relocations.empty ( );

	made.kind = zeroed ? ELF_OBJECT_ZEROED : starters ? ELF_OBJECT_STARTERS : ELF_OBJECT_BYTES;
	made.flags = ELF_OBJECT_LOADED | ( code ? ELF_OBJECT_EXECUTE : 0u ) | ( written || moved ? ELF_OBJECT_WRITE : 0u ) | ( threads ? ELF_OBJECT_THREADS : 0u ) | ( one.flags & COFF_LINK_COMDAT ? ELF_OBJECT_GROUPED : 0u );
	made.align = coff_alignment ( one.flags );
	made.size = one.size;
	made.name = one.name;

	for ( const elf_object_called& known : elf_object_names )
		if ( one.name == known.linked && !stock::equal ( known.written, moved ? ELF_OBJECT_PLAIN : ELF_OBJECT_SEALED ) )
			made.name = stock::text ( known.written );

	if ( made.name == ELF_OBJECT_DIRECTIVES )
		made.flags = ELF_OBJECT_LEFT_OUT;
	else if ( coff_is_note ( one ) )
		made.flags = 0;

	return made;

}

uint32_t code::elf_object_name ( stock::list < uint8_t >& names, const stock::text& name ) {

	uint32_t at = static_cast < uint32_t > ( names.count ( ) );

	names.add ( reinterpret_cast < const uint8_t* > ( name.get ( ) ), name.size ( ) + 1 );
	return at;

}

void code::elf_object_number ( elf_writing& w ) {

	const coff_object& from = *w.from;
	int32_t next = 1;

	w.group_of.fill ( from.sections.count ( ), 0 );
	w.number_of.fill ( from.sections.count ( ), 0 );
	w.symbol_of.fill ( from.symbols.count ( ), 0 );

	for ( int32_t k = 0; k < from.sections.count ( ); k++ )
		if ( elf_object_leader ( from, k + 1 ) == k + 1 )
			w.group_of [ k ] = next++;

	for ( int32_t k = 0; k < from.sections.count ( ); k++ ) {

		if ( elf_object_left_out ( from.sections [ k ] ) )
			continue;

		w.number_of [ k ] = next;
		next += from.sections [ k ].relocations.empty ( ) ? 1 : 2;

	}

	w.symbol_table = next;
	w.locals = 1;

	for ( int32_t j = 0; j < from.symbols.count ( ); j++ )
		if ( !coff_is_global ( from.symbols [ j ] ) )
			w.symbol_of [ j ] = w.locals++;

	next = w.locals;

	for ( int32_t j = 0; j < from.symbols.count ( ); j++ )
		if ( coff_is_global ( from.symbols [ j ] ) )
			w.symbol_of [ j ] = next++;

}

void code::elf_object_begin ( elf_writing& w, elf_header& one ) {

	int64_t past = w.out->count ( ) % one.align;

	coff_push_zeros ( *w.out, past == 0 ? 0 : one.align - past );
	one.name_at = elf_object_name ( w.section_names, one.name );
	one.file_at = w.out->count ( );

}

void code::elf_object_end ( elf_writing& w, elf_header& one ) {

	if ( one.kind != ELF_OBJECT_ZEROED )
		one.size = w.out->count ( ) - one.file_at;

	w.headers.push ( one );

}

void code::elf_object_write_groups ( elf_writing& w ) {

	const coff_object& from = *w.from;
	stock::list < stock::list < int32_t > > members;
	stock::list < int32_t > signs;

	members.resize ( from.sections.count ( ) );
	signs.fill ( from.sections.count ( ), 0 );

	for ( int32_t k = 0; k < from.sections.count ( ); k++ ) {

		int32_t leader = elf_object_leader ( from, k + 1 );

		if ( leader == 0 )
			continue;

		members [ leader - 1 ].push ( w.number_of [ k ] );

		if ( !from.sections [ k ].relocations.empty ( ) )
			members [ leader - 1 ].push ( w.number_of [ k ] + 1 );

	}

	for ( int32_t j = from.symbols.count ( ) - 1; j >= 0; j-- )
		if ( from.symbols [ j ].section > 0 && !from.symbols [ j ].definition )
			signs [ from.symbols [ j ].section - 1 ] = w.symbol_of [ j ];

	for ( int32_t k = 0; k < from.sections.count ( ); k++ ) {

		if ( w.group_of [ k ] == 0 )
			continue;

		elf_header one;

		one.name = stock::text ( ".group" );
		one.kind = ELF_OBJECT_GROUP;
		one.link = static_cast < uint32_t > ( w.symbol_table );
		one.info = static_cast < uint32_t > ( signs [ k ] );
		one.align = 4;
		one.step = 4;
		elf_object_begin ( w, one );
		coff_push32 ( *w.out, 1 );

		for ( int32_t member : members [ k ] )
			coff_push32 ( *w.out, static_cast < uint32_t > ( member ) );

		elf_object_end ( w, one );

	}

}

void code::elf_object_write_sections ( elf_writing& w ) {

	for ( int32_t k = 0; k < w.from->sections.count ( ); k++ ) {

		const coff_section& one = w.from->sections [ k ];

		if ( w.number_of [ k ] == 0 )
			continue;

		elf_header made = elf_object_header_of ( one );
		elf_header moves;

		elf_object_begin ( w, made );
		w.out->add ( one.bytes.data ( ), one.bytes.count ( ) );
		moves.name = stock::writer ( ).add ( ".rela" ).add ( made.name ).take ( );
		moves.kind = ELF_OBJECT_RELOCATIONS;
		moves.flags = ELF_OBJECT_INFO_NUMBER | ( made.flags & ELF_OBJECT_GROUPED );
		moves.link = static_cast < uint32_t > ( w.symbol_table );
		moves.info = static_cast < uint32_t > ( w.number_of [ k ] );
		moves.align = 8;
		moves.step = ELF_OBJECT_RELOCATION;

		stock::list < int64_t > addends;

		for ( const coff_relocation& moved : one.relocations ) {

			uint8_t* at = w.out->data ( ) + made.file_at + moved.offset;

			if ( moved.kind == COFF_AMD64_ADDR64 ) {

				addends.push ( static_cast < int64_t > ( coff_get64 ( at ) ) );
				coff_put64 ( at, 0 );
				continue;

			}

			int64_t held = static_cast < int32_t > ( coff_get32 ( at ) );

			addends.push ( moved.kind >= COFF_AMD64_REL32 && moved.kind <= COFF_AMD64_REL32_5 ? held - 4 - ( moved.kind - COFF_AMD64_REL32 ) : held );
			coff_put32 ( at, 0 );

		}

		elf_object_end ( w, made );

		if ( one.relocations.empty ( ) )
			continue;

		elf_object_begin ( w, moves );

		for ( int32_t i = 0; i < one.relocations.count ( ); i++ ) {

			const coff_relocation& moved = one.relocations [ i ];
			bool function = w.from->symbols [ moved.symbol ].type == COFF_TYPE_FUNCTION;
			uint32_t kind = moved.kind == COFF_AMD64_ADDR64 ? ELF_OBJECT_ADDRESS : moved.kind == COFF_AMD64_SECREL && !coff_is_note ( one ) ? ELF_OBJECT_THREAD_OFFSET : moved.kind == COFF_AMD64_ADDR32NB || moved.kind == COFF_AMD64_SECREL ? ELF_OBJECT_ADDRESS32 : function ? ELF_OBJECT_CALL : ELF_OBJECT_DISTANCE;

			coff_push64 ( *w.out, moved.offset );
			coff_push32 ( *w.out, kind );
			coff_push32 ( *w.out, static_cast < uint32_t > ( w.symbol_of [ moved.symbol ] ) );
			coff_push64 ( *w.out, static_cast < uint64_t > ( addends [ i ] ) );

		}

		elf_object_end ( w, moves );

	}

}

code::elf_symbol_entry code::elf_object_entry_of ( const elf_writing& w, int32_t symbol ) {

	const coff_object& from = *w.from;
	const coff_symbol& one = from.symbols [ symbol ];
	const coff_symbol& at = one.storage == COFF_STORAGE_WEAK_EXTERNAL && one.fallback >= 0 ? from.symbols [ one.fallback ] : one;
	const coff_section* owner = at.section > 0 ? &from.sections [ at.section - 1 ] : nullptr;
	bool shared = one.storage == COFF_STORAGE_WEAK_EXTERNAL || ( owner && ( owner->flags & COFF_LINK_COMDAT ) );
	elf_symbol_entry made;

	made.name = one.definition ? stock::text ( ) : one.name;
	made.bind = !coff_is_global ( one ) ? ELF_OBJECT_LOCAL : shared ? ELF_OBJECT_WEAK : ELF_OBJECT_GLOBAL;
	made.section = owner ? w.number_of [ at.section - 1 ] : at.section == COFF_ABSOLUTE ? -ELF_OBJECT_NO_VALUE : at.value > 0 ? -ELF_OBJECT_COMMON : 0;
	made.value = made.section == -ELF_OBJECT_COMMON ? 16 : at.value;
	made.size = one.definition ? 0 : owner ? static_cast < uint64_t > ( owner->size - at.value ) : at.value;

	if ( one.definition )
		made.kind = ELF_OBJECT_SECTION_SYMBOL;
	else if ( at.type == COFF_TYPE_FUNCTION )
		made.kind = ELF_OBJECT_FUNCTION;
	else if ( owner )
		made.kind = owner->name.starts ( ".tls" ) ? ELF_OBJECT_THREAD : ELF_OBJECT_DATA;

	return made;

}

void code::elf_object_write_symbols ( elf_writing& w ) {

	stock::list < elf_symbol_entry > entries;
	elf_header table;
	elf_header numbers;
	bool many = w.symbol_table >= ELF_OBJECT_FIRST_SPECIAL;

	entries.resize ( w.from->symbols.count ( ) + 1 );

	for ( int32_t j = 0; j < w.from->symbols.count ( ); j++ )
		entries [ w.symbol_of [ j ] ] = elf_object_entry_of ( w, j );

	table.name = stock::text ( ".symtab" );
	table.kind = ELF_OBJECT_SYMBOLS;
	table.link = static_cast < uint32_t > ( w.symbol_table + ( many ? 2 : 1 ) );
	table.info = static_cast < uint32_t > ( w.locals );
	table.align = 8;
	table.step = ELF_OBJECT_SYMBOL;
	elf_object_begin ( w, table );

	for ( const elf_symbol_entry& one : entries ) {

		int32_t section = one.section < 0 ? -one.section : one.section >= ELF_OBJECT_FIRST_SPECIAL ? ELF_OBJECT_ELSEWHERE : one.section;

		coff_push32 ( *w.out, one.name.empty ( ) ? 0 : elf_object_name ( w.symbol_names, one.name ) );
		w.out->push ( static_cast < uint8_t > ( one.bind << 4 | one.kind ) );
		w.out->push ( 0 );
		coff_push16 ( *w.out, static_cast < uint16_t > ( section ) );
		coff_push64 ( *w.out, one.value );
		coff_push64 ( *w.out, one.size );

	}

	elf_object_end ( w, table );

	if ( !many )
		return;

	numbers.name = stock::text ( ".symtab_shndx" );
	numbers.kind = ELF_OBJECT_NUMBERS;
	numbers.link = static_cast < uint32_t > ( w.symbol_table );
	numbers.align = 4;
	numbers.step = 4;
	elf_object_begin ( w, numbers );

	for ( const elf_symbol_entry& one : entries )
		coff_push32 ( *w.out, one.section >= ELF_OBJECT_FIRST_SPECIAL ? static_cast < uint32_t > ( one.section ) : 0 );

	elf_object_end ( w, numbers );

}

void code::elf_object_write_names ( elf_writing& w, stock::list < uint8_t >& names, const char* name ) {

	elf_header one;

	one.name = stock::text ( name );
	one.kind = ELF_OBJECT_NAMES;
	elf_object_begin ( w, one );
	w.out->add ( names.data ( ), names.count ( ) );
	elf_object_end ( w, one );

}

void code::elf_object_write ( const coff_object& from, stock::list < uint8_t >& out ) {

	elf_writing w;
	elf_header stack;

	w.from = &from;
	w.out = &out;
	w.section_names.push ( 0 );
	w.symbol_names.push ( 0 );
	w.headers.push ( elf_header ( ) );
	w.headers [ 0 ].align = 0;
	out.clear ( );
	coff_push_zeros ( out, ELF_OBJECT_HEADER );
	elf_object_number ( w );
	elf_object_write_groups ( w );
	elf_object_write_sections ( w );
	elf_object_write_symbols ( w );
	elf_object_write_names ( w, w.symbol_names, ".strtab" );
	stack.name = stock::text ( ".note.GNU-stack" );
	stack.kind = ELF_OBJECT_BYTES;
	elf_object_begin ( w, stack );
	elf_object_end ( w, stack );
	elf_object_write_names ( w, w.section_names, ".shstrtab" );

	int32_t count = w.headers.count ( );
	bool many = count >= ELF_OBJECT_FIRST_SPECIAL;
	const uint8_t start [ 7 ] = { 0x7F, 'E', 'L', 'F', 2, 1, 1 };

	coff_push_zeros ( out, ( 8 - out.count ( ) % 8 ) % 8 );

	int64_t table = out.count ( );

	if ( many ) {

		w.headers [ 0 ].size = count;
		w.headers [ 0 ].link = static_cast < uint32_t > ( count - 1 );

	}

	for ( const elf_header& one : w.headers ) {

		coff_push32 ( out, one.name_at );
		coff_push32 ( out, one.kind );
		coff_push64 ( out, one.flags );
		coff_push64 ( out, 0 );
		coff_push64 ( out, static_cast < uint64_t > ( one.file_at ) );
		coff_push64 ( out, static_cast < uint64_t > ( one.size ) );
		coff_push32 ( out, one.link );
		coff_push32 ( out, one.info );
		coff_push64 ( out, static_cast < uint64_t > ( one.align ) );
		coff_push64 ( out, static_cast < uint64_t > ( one.step ) );

	}

	uint8_t* at = out.data ( );

	stock::bytes_copy ( at, start, 7 );
	coff_put16 ( at + 16, ELF_OBJECT_MOVABLE_PARTS );
	coff_put16 ( at + 18, ELF_OBJECT_AMD64 );
	coff_put32 ( at + 20, 1 );
	coff_put64 ( at + 40, static_cast < uint64_t > ( table ) );
	coff_put16 ( at + 52, ELF_OBJECT_HEADER );
	coff_put16 ( at + 58, ELF_OBJECT_SECTION );
	coff_put16 ( at + 60, static_cast < uint16_t > ( many ? 0 : count ) );
	coff_put16 ( at + 62, static_cast < uint16_t > ( many ? ELF_OBJECT_ELSEWHERE : count - 1 ) );

}