#include "code/compile/link/x64/x64_reaches/x64_reaches.h"
#include "code/compile/link/elf_image/elf_image.h"

bool code::x64_reaches_thread_load ( uint8_t* at ) {

	uint8_t reg = at [ 2 ] >> 3 & 7;

	if ( ( at [ 0 ] & 0xFB ) != 0x48 || ( at [ 1 ] != 0x8B && at [ 1 ] != 0x03 ) || ( at [ 2 ] & 0xC7 ) != 5 )
		return false;

	at [ 0 ] = at [ 0 ] & 4 ? 0x49 : 0x48;
	at [ 1 ] = at [ 1 ] == 0x8B ? 0xC7 : 0x81;
	at [ 2 ] = static_cast < uint8_t > ( 0xC0 | reg );
	return true;

}

bool code::x64_reaches_read ( elf_reading& r, int32_t section, int64_t offset, uint32_t symbol, uint32_t kind, int64_t addend ) {

	stock::list < uint8_t >& bytes = r.out->sections [ section - 1 ].bytes;
	bool code = ( r.out->sections [ section - 1 ].flags & COFF_EXECUTE ) != 0;
	bool note = coff_is_note ( r.out->sections [ section - 1 ] );
	bool wide = kind == X64_REACHES_ADDRESS;
	bool distance = kind == X64_REACHES_DISTANCE || kind == X64_REACHES_CALL;
	bool slot = kind == X64_REACHES_SLOT || kind == X64_REACHES_SLOT_SHORT || kind == X64_REACHES_SLOT_LONG;
	bool thread = kind == X64_REACHES_THREAD_OFFSET || kind == X64_REACHES_THREAD_SLOT;
	int64_t held = distance || slot || kind == X64_REACHES_THREAD_SLOT ? addend + 4 : addend;

	if ( kind == 0 )
		return true;

	if ( note && ( ( !wide && kind != X64_REACHES_ADDRESS32 ) || symbol >= static_cast < uint32_t > ( r.symbols.count ( ) ) || r.symbol_of [ static_cast < int32_t > ( symbol ) ] < 0 ) )
		return true;

	if ( !wide && !distance && !slot && !thread && ( kind != X64_REACHES_ADDRESS32 || code ) ) {

		r.why->add ( "relocation kind " ).number ( static_cast < int64_t > ( kind ) ).add ( " is not one this linker applies; build the object with -fPIE" );
		return false;

	}

	if ( symbol >= static_cast < uint32_t > ( r.symbols.count ( ) ) || r.symbol_of [ static_cast < int32_t > ( symbol ) ] < 0 || offset < 0 || offset > bytes.count ( ) - ( wide ? 8 : 4 ) || ( !wide && held != static_cast < int32_t > ( held ) ) )
		return false;

	if ( kind == X64_REACHES_THREAD_SLOT && ( offset < 3 || !x64_reaches_thread_load ( bytes.data ( ) + offset - 3 ) ) ) {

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

code::elf_object_reach code::x64_reaches_write ( const coff_object& from, const coff_section& section, const coff_relocation& moved, uint8_t* at ) {

	bool function = from.symbols [ moved.symbol ].type == COFF_TYPE_FUNCTION;
	bool wide = moved.kind == COFF_AMD64_ADDR64;
	bool distance = moved.kind >= COFF_AMD64_REL32 && moved.kind <= COFF_AMD64_REL32_5;
	int64_t held = wide ? static_cast < int64_t > ( coff_get64 ( at ) ) : static_cast < int32_t > ( coff_get32 ( at ) );
	bool slot = moved.kind == X64_REACHES_BY_THREAD;
	elf_object_reach made;

	if ( wide )
		coff_put64 ( at, 0 );
	else
		coff_put32 ( at, 0 );

	made.kind = wide ? X64_REACHES_ADDRESS : slot ? X64_REACHES_THREAD_SLOT : moved.kind == COFF_AMD64_SECREL && !coff_is_note ( section ) ? X64_REACHES_THREAD_OFFSET : moved.kind == COFF_AMD64_ADDR32NB || moved.kind == COFF_AMD64_SECREL ? X64_REACHES_ADDRESS32 : function ? X64_REACHES_CALL : X64_REACHES_DISTANCE;
	made.addend = distance ? held - 4 - ( moved.kind - COFF_AMD64_REL32 ) : slot ? held - 4 : held;

	return made;

}

void code::x64_reaches_from_code ( const assembled_relocation& moved, coff_relocation& made ) {

	made.kind = moved.kind == ENCODE_SECTION_RELATIVE ? COFF_AMD64_SECREL : moved.kind == ENCODE_THREAD_SLOT ? X64_REACHES_BY_THREAD : COFF_AMD64_REL32;

}

code::layout_reach code::x64_reaches_apply ( link_state& s, const coff_relocation& moved, uint8_t* at, int64_t place, int64_t target ) {

	if ( moved.kind == X64_REACHES_BY_THREAD ) {

		x64_reaches_thread_load ( at - 3 );
		coff_put32 ( at, static_cast < uint32_t > ( elf_image_thread_offset ( s, target ) ) );

		return layout_reach::DONE;

	}

	if ( moved.kind < COFF_AMD64_REL32 || moved.kind > COFF_AMD64_REL32_5 )
		return layout_reach::UNKNOWN;

	int64_t distance = static_cast < int32_t > ( coff_get32 ( at ) ) + target - ( place + 4 + ( moved.kind - COFF_AMD64_REL32 ) );

	coff_put32 ( at, static_cast < uint32_t > ( distance ) );

	return distance < -2147483648ll || distance > 2147483647ll ? layout_reach::TOO_FAR : layout_reach::DONE;

}

void code::x64_reaches_thunk ( uint8_t* at, int64_t place, int64_t slot ) {

	at [ 0 ] = 0xFF;
	at [ 1 ] = 0x25;
	coff_put32 ( at + 2, static_cast < uint32_t > ( slot - ( place + X64_REACHES_THUNK_JUMP ) ) );
	at [ 6 ] = 0xCC;
	at [ 7 ] = 0xCC;

}