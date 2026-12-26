#include "code/compile/link/arm64/arm_reaches/arm_reaches.h"
#include "code/compile/back/arm64/arm_encode/arm_encode.h"
#include "code/compile/link/elf_image/elf_image.h"
#include "code/compile/link/reaches/reaches.h"

bool code::arm_reaches_in_code ( uint16_t kind ) {

	return ( kind >= COFF_ARM64_BRANCH26 && kind <= COFF_ARM64_PAGE_LOAD ) || ( kind >= COFF_ARM64_SECREL_LOW12 && kind <= COFF_ARM64_SECREL_LOAD ) || kind == COFF_ARM64_BRANCH19 || kind == COFF_ARM64_BRANCH14 || kind >= ARM_REACHES_BY_SLOT_PAGE;

}

int64_t code::arm_reaches_written ( const uint8_t* at, uint16_t kind ) {

	uint32_t word = coff_get32 ( at );
	int64_t number = word >> 10 & 0xFFFu;

	switch ( kind ) {

		case COFF_ARM64_PAGE_REL21:
		case COFF_ARM64_REL21: return static_cast < int32_t > ( ( word >> 5 & 0x7FFFFu ) << 13 | ( word >> 29 & 3u ) << 11 ) >> 11;
		case COFF_ARM64_PAGE_ADD:
		case COFF_ARM64_SECREL_LOW12: return number;
		case COFF_ARM64_SECREL_HIGH12: return number << 12;
		case COFF_ARM64_PAGE_LOAD:
		case COFF_ARM64_SECREL_LOAD: return number << arm_reaches_load_size ( word );
		default: return 0;

	}

}

void code::arm_reaches_keep ( uint8_t* at, uint16_t kind, int64_t addend ) {

	uint32_t low = static_cast < uint32_t > ( addend & 4095 );

	switch ( kind ) {

		case COFF_ARM64_PAGE_REL21:
		case COFF_ARM64_REL21: return arm_reaches_put_page ( at, addend );
		case COFF_ARM64_PAGE_ADD:
		case COFF_ARM64_SECREL_LOW12: return arm_reaches_put ( at, 0x003FFC00u, low << 10 );
		case COFF_ARM64_SECREL_HIGH12: return arm_reaches_put ( at, 0x003FFC00u, static_cast < uint32_t > ( addend >> 12 & 4095 ) << 10 );
		case COFF_ARM64_PAGE_LOAD:
		case COFF_ARM64_SECREL_LOAD: return arm_reaches_put ( at, 0x003FFC00u, low >> arm_reaches_load_size ( coff_get32 ( at ) ) << 10 );
		default: return;

	}

}

code::coff_object code::arm_reaches_settle ( const coff_object& from ) {

	coff_object made = from;

	for ( coff_section& one : made.sections ) {

		for ( coff_relocation& moved : one.relocations ) {

			if ( moved.addend == 0 )
				continue;

			bool branches = moved.kind == COFF_ARM64_BRANCH26 || moved.kind == COFF_ARM64_BRANCH19 || moved.kind == COFF_ARM64_BRANCH14;

			if ( branches || moved.addend < 0 || moved.addend >= ARM_REACHES_MOST_WRITTEN ) {

				const coff_symbol owner = made.symbols [ moved.symbol ];

				if ( owner.section > 0 ) {

					moved.symbol = coff_add_symbol ( made, "$place", owner.section, static_cast < uint32_t > ( owner.value + moved.addend ), COFF_STORAGE_STATIC );
					moved.addend = 0;

					continue;

				}

			}

			arm_reaches_keep ( one.bytes.data ( ) + moved.offset, moved.kind, moved.addend );
			moved.addend = 0;

		}

	}

	return made;

}

uint16_t code::arm_reaches_kind_of ( uint32_t kind, bool note ) {

	switch ( kind ) {

		case ARM_REACHES_ADDRESS: return COFF_ARM64_ADDR64;
		case ARM_REACHES_ADDRESS32: return note ? COFF_ARM64_SECREL : COFF_ARM64_ADDR32NB;
		case ARM_REACHES_DISTANCE: return COFF_ARM64_REL32;
		case ARM_REACHES_NEAR: return COFF_ARM64_REL21;
		case ARM_REACHES_PAGE:
		case ARM_REACHES_PAGE_UNCHECKED: return COFF_ARM64_PAGE_REL21;
		case ARM_REACHES_PAGE_ADD: return COFF_ARM64_PAGE_ADD;
		case ARM_REACHES_LOAD8:
		case ARM_REACHES_LOAD16:
		case ARM_REACHES_LOAD32:
		case ARM_REACHES_LOAD64:
		case ARM_REACHES_LOAD128: return COFF_ARM64_PAGE_LOAD;
		case ARM_REACHES_BRANCH_TEST: return COFF_ARM64_BRANCH14;
		case ARM_REACHES_BRANCH_SHORT: return COFF_ARM64_BRANCH19;
		case ARM_REACHES_JUMP:
		case ARM_REACHES_CALL: return COFF_ARM64_BRANCH26;
		case ARM_REACHES_THREAD_HIGH: return COFF_ARM64_SECREL_HIGH12;
		case ARM_REACHES_THREAD_LOW:
		case ARM_REACHES_THREAD_LOW_UNCHECKED: return COFF_ARM64_SECREL_LOW12;
		case ARM_REACHES_DISTANCE_WIDE: return ARM_REACHES_APART;
		case ARM_REACHES_SLOT_PAGE: return ARM_REACHES_BY_SLOT_PAGE;
		case ARM_REACHES_SLOT_LOAD: return ARM_REACHES_BY_SLOT_LOAD;
		case ARM_REACHES_THREAD_SLOT_PAGE: return ARM_REACHES_BY_THREAD_PAGE;
		case ARM_REACHES_THREAD_SLOT_LOAD: return ARM_REACHES_BY_THREAD_LOAD;
		case ARM_REACHES_THREAD_ASKED_PAGE: return ARM_REACHES_ASKED_PAGE;
		case ARM_REACHES_THREAD_ASKED_LOAD: return ARM_REACHES_ASKED_LOAD;
		case ARM_REACHES_THREAD_ASKED_ADD:
		case ARM_REACHES_THREAD_ASKED_CALL: return ARM_REACHES_ASKED_REST;
		default: return COFF_NOTHING;

	}

}

bool code::arm_reaches_read ( elf_reading& r, int32_t section, int64_t offset, uint32_t symbol, uint32_t kind, int64_t addend ) {

	stock::list < uint8_t >& bytes = r.out->sections [ section - 1 ].bytes;
	bool note = coff_is_note ( r.out->sections [ section - 1 ] );
	bool named = symbol < static_cast < uint32_t > ( r.symbols.count ( ) ) && r.symbol_of [ static_cast < int32_t > ( symbol ) ] >= 0;
	int64_t width = kind == ARM_REACHES_ADDRESS || kind == ARM_REACHES_DISTANCE_WIDE ? 8 : 4;
	uint16_t made = arm_reaches_kind_of ( kind, note );
	coff_relocation moved;

	if ( kind == 0 || kind == 256 )
		return true;

	if ( note && ( ( kind != ARM_REACHES_ADDRESS && kind != ARM_REACHES_ADDRESS32 ) || !named ) )
		return true;

	if ( !named || offset < 0 || offset > bytes.count ( ) - width )
		return false;

	uint8_t* at = bytes.data ( ) + offset;

	if ( made == COFF_NOTHING ) {

		r.why->add ( "relocation kind " ).number ( static_cast < int64_t > ( kind ) ).add ( " is not one this linker applies; build the object with -fPIE" );

		return false;

	}

	moved.offset = static_cast < uint32_t > ( offset );
	moved.symbol = r.symbol_of [ static_cast < int32_t > ( symbol ) ];
	moved.kind = made;

	if ( kind == ARM_REACHES_ADDRESS )
		coff_put64 ( at, static_cast < uint64_t > ( addend ) );
	else if ( kind == ARM_REACHES_ADDRESS32 || kind == ARM_REACHES_DISTANCE )
		coff_put32 ( at, static_cast < uint32_t > ( addend + ( kind == ARM_REACHES_DISTANCE ? 4 : 0 ) ) );
	else
		moved.addend = addend;

	r.out->sections [ section - 1 ].relocations.push ( moved );

	return true;

}

uint32_t code::arm_reaches_load_size ( uint32_t word ) {

	uint32_t log = word >> 30;

	return ( word & 0x04800000u ) == 0x04800000u && log == 0 ? 4 : log;

}

code::elf_object_reach code::arm_reaches_write ( const coff_object&, const coff_section& section, const coff_relocation& moved, uint8_t* at ) {

	const uint32_t loads [ 5 ] = { ARM_REACHES_LOAD8, ARM_REACHES_LOAD16, ARM_REACHES_LOAD32, ARM_REACHES_LOAD64, ARM_REACHES_LOAD128 };
	elf_object_reach made;

	made.addend = moved.addend;

	if ( !arm_reaches_in_code ( moved.kind ) ) {

		bool wide = moved.kind == COFF_ARM64_ADDR64;

		made.addend = wide ? static_cast < int64_t > ( coff_get64 ( at ) ) : static_cast < int32_t > ( coff_get32 ( at ) );
		coff_put32 ( at, 0 );

		if ( wide )
			coff_put32 ( at + 4, 0 );

	}

	switch ( moved.kind ) {

		case COFF_ARM64_ADDR64: made.kind = ARM_REACHES_ADDRESS; break;

		case COFF_ARM64_REL32:

			made.kind = ARM_REACHES_DISTANCE;
			made.addend -= 4;

			break;

		case COFF_ARM64_BRANCH26: made.kind = ( coff_get32 ( at ) >> 31 ) != 0 ? ARM_REACHES_CALL : ARM_REACHES_JUMP; break;
		case COFF_ARM64_PAGE_REL21: made.kind = ARM_REACHES_PAGE; break;
		case COFF_ARM64_REL21: made.kind = ARM_REACHES_NEAR; break;
		case COFF_ARM64_PAGE_ADD: made.kind = ARM_REACHES_PAGE_ADD; break;
		case COFF_ARM64_PAGE_LOAD: made.kind = loads [ arm_reaches_load_size ( coff_get32 ( at ) ) ]; break;
		case COFF_ARM64_BRANCH19: made.kind = ARM_REACHES_BRANCH_SHORT; break;
		case COFF_ARM64_BRANCH14: made.kind = ARM_REACHES_BRANCH_TEST; break;
		case COFF_ARM64_SECREL_HIGH12: made.kind = ARM_REACHES_THREAD_HIGH; break;
		case COFF_ARM64_SECREL_LOW12: made.kind = ARM_REACHES_THREAD_LOW_UNCHECKED; break;
		case ARM_REACHES_APART: made.kind = ARM_REACHES_DISTANCE_WIDE; break;
		case ARM_REACHES_BY_SLOT_PAGE: made.kind = ARM_REACHES_SLOT_PAGE; break;
		case ARM_REACHES_BY_SLOT_LOAD: made.kind = ARM_REACHES_SLOT_LOAD; break;
		case ARM_REACHES_BY_THREAD_PAGE: made.kind = ARM_REACHES_THREAD_SLOT_PAGE; break;
		case ARM_REACHES_BY_THREAD_LOAD: made.kind = ARM_REACHES_THREAD_SLOT_LOAD; break;
		default: made.kind = ARM_REACHES_ADDRESS32; break;

	}

	return made;

}

void code::arm_reaches_from_code ( const assembled_relocation& moved, coff_relocation& made ) {

	made.addend = moved.addend;

	switch ( moved.kind ) {

		case ARM_ENCODE_BRANCH: made.kind = COFF_ARM64_BRANCH26; break;
		case ARM_ENCODE_PAGE: made.kind = COFF_ARM64_PAGE_REL21; break;
		case ARM_ENCODE_PAGE_ADD: made.kind = COFF_ARM64_PAGE_ADD; break;
		case ARM_ENCODE_PAGE_LOAD: made.kind = COFF_ARM64_PAGE_LOAD; break;
		case ARM_ENCODE_THREAD_HIGH: made.kind = COFF_ARM64_SECREL_HIGH12; break;
		case ARM_ENCODE_THREAD_LOW: made.kind = COFF_ARM64_SECREL_LOW12; break;
		case ARM_ENCODE_THREAD_LOAD: made.kind = COFF_ARM64_SECREL_LOAD; break;
		case ARM_ENCODE_BRANCH_SHORT: made.kind = COFF_ARM64_BRANCH19; break;
		case ARM_ENCODE_BRANCH_TEST: made.kind = COFF_ARM64_BRANCH14; break;
		case ARM_ENCODE_SLOT_PAGE: made.kind = ARM_REACHES_BY_SLOT_PAGE; break;
		case ARM_ENCODE_SLOT_LOAD: made.kind = ARM_REACHES_BY_SLOT_LOAD; break;
		case ARM_ENCODE_THREAD_PAGE: made.kind = ARM_REACHES_BY_THREAD_PAGE; break;
		case ARM_ENCODE_THREAD_SLOT: made.kind = ARM_REACHES_BY_THREAD_LOAD; break;
		case ARM_ENCODE_NEAR: made.kind = COFF_ARM64_REL21; break;
		default: made.kind = COFF_ARM64_REL32; break;

	}

}

void code::arm_reaches_put ( uint8_t* at, uint32_t mask, uint32_t field ) {

	coff_put32 ( at, ( coff_get32 ( at ) & ~mask ) | ( field & mask ) );

}

void code::arm_reaches_put_page ( uint8_t* at, int64_t pages ) {

	uint32_t field = static_cast < uint32_t > ( pages );

	arm_reaches_put ( at, 0x60FFFFE0u, ( field & 3u ) << 29 | ( field >> 2 & 0x7FFFFu ) << 5 );

}

code::layout_reach code::arm_reaches_branch ( uint8_t* at, int64_t distance, int32_t bits, int32_t shift ) {

	int64_t most = 1ll << ( bits + 1 );

	arm_reaches_put ( at, ( ( 1u << bits ) - 1 ) << shift, static_cast < uint32_t > ( distance >> 2 ) << shift );

	return distance < -most || distance >= most || ( distance & 3 ) != 0 ? layout_reach::TOO_FAR : layout_reach::DONE;

}

code::layout_reach code::arm_reaches_apply ( link_state& s, const coff_relocation& moved, uint8_t* at, int64_t place, int64_t target, bool absolute ) {

	int64_t value = target + moved.addend - ( absolute ? static_cast < int64_t > ( s.base ) : 0 );

	switch ( moved.kind ) {

		case COFF_ARM64_REL32: {

			int64_t distance = static_cast < int32_t > ( coff_get32 ( at ) ) + value - ( place + 4 );

			coff_put32 ( at, static_cast < uint32_t > ( distance ) );

			return distance < -2147483648ll || distance > 2147483647ll ? layout_reach::TOO_FAR : layout_reach::DONE;

		}

		case COFF_ARM64_BRANCH26:

			if ( absolute && target == 0 ) {

				coff_put32 ( at, ARM_NOTHING );

				return layout_reach::DONE;

			}

			return arm_reaches_branch ( at, value - place, 26, 0 );

		case COFF_ARM64_BRANCH19:

			return arm_reaches_branch ( at, value - place, 19, 5 );

		case COFF_ARM64_BRANCH14:

			return arm_reaches_branch ( at, value - place, 14, 5 );

		case ARM_REACHES_BY_SLOT_PAGE:
		case COFF_ARM64_PAGE_REL21: {

			if ( absolute && target + moved.addend == 0 ) {

				coff_put32 ( at, 0xD2800000u | ( coff_get32 ( at ) & 31u ) );

				return layout_reach::DONE;

			}

			int64_t pages = ( value >> 12 ) - ( place >> 12 );

			arm_reaches_put_page ( at, pages );

			return pages < -1048576 || pages >= 1048576 ? layout_reach::TOO_FAR : layout_reach::DONE;

		}

		case ARM_REACHES_APART:

			coff_put64 ( at, static_cast < uint64_t > ( value - place ) );

			return layout_reach::DONE;

		case COFF_ARM64_REL21:

			arm_reaches_put_page ( at, value - place );

			return value - place < -1048576 || value - place >= 1048576 ? layout_reach::TOO_FAR : layout_reach::DONE;

		case ARM_REACHES_BY_SLOT_LOAD:

			coff_put32 ( at, ARM_REACHES_ADD | ( coff_get32 ( at ) & 1023u ) );
			arm_reaches_put ( at, 0x003FFC00u, static_cast < uint32_t > ( value & 4095 ) << 10 );

			return layout_reach::DONE;

		case COFF_ARM64_PAGE_ADD:

			arm_reaches_put ( at, 0x003FFC00u, static_cast < uint32_t > ( value & 4095 ) << 10 );

			return layout_reach::DONE;

		case COFF_ARM64_PAGE_LOAD: {

			uint32_t log = arm_reaches_load_size ( coff_get32 ( at ) );

			arm_reaches_put ( at, 0x003FFC00u, static_cast < uint32_t > ( value & 4095 ) >> log << 10 );

			return ( value & ( ( 1 << log ) - 1 ) ) != 0 ? layout_reach::TOO_FAR : layout_reach::DONE;

		}

		case COFF_ARM64_SECREL_HIGH12:
		case COFF_ARM64_SECREL_LOW12:
		case COFF_ARM64_SECREL_LOAD:
		case ARM_REACHES_BY_THREAD_PAGE:
		case ARM_REACHES_BY_THREAD_LOAD:
		case ARM_REACHES_ASKED_PAGE:
		case ARM_REACHES_ASKED_LOAD:
		case ARM_REACHES_ASKED_REST: {

			int32_t output = absolute ? -1 : layout_output_at ( s, target );
			int64_t offset = moved.addend + ( s.options.system == os::system_kind::LINUX ? elf_image_thread_offset ( s, target ) : target - ( output >= 0 ? s.outputs [ output ].rva : 0 ) );
			uint32_t field = static_cast < uint32_t > ( offset );

			if ( moved.kind >= ARM_REACHES_BY_THREAD_PAGE && moved.kind <= ARM_REACHES_ASKED_REST )
				return arm_reaches_thread ( moved, at, field );

			if ( moved.kind == COFF_ARM64_SECREL_LOAD )
				arm_reaches_put ( at, 0x003FFC00u, ( field & 4095u ) >> arm_reaches_load_size ( coff_get32 ( at ) ) << 10 );
			else
				arm_reaches_put ( at, 0x003FFC00u, ( moved.kind == COFF_ARM64_SECREL_HIGH12 ? field >> 12 : field & 4095u ) << 10 );

			return offset < 0 || offset >= 16777216 ? layout_reach::TOO_FAR : layout_reach::DONE;

		}

		default:

			return layout_reach::UNKNOWN;

	}

}

code::layout_reach code::arm_reaches_thread ( const coff_relocation& moved, uint8_t* at, uint32_t field ) {

	bool asked = moved.kind >= ARM_REACHES_ASKED_PAGE;
	bool high = moved.kind == ARM_REACHES_BY_THREAD_PAGE || moved.kind == ARM_REACHES_ASKED_PAGE;
	uint32_t reg = asked ? 0u : coff_get32 ( at ) & 31u;

	if ( moved.kind == ARM_REACHES_ASKED_REST )
		coff_put32 ( at, ARM_NOTHING );
	else
		coff_put32 ( at, ( high ? ARM_REACHES_HIGH_NUMBER | ( field >> 16 ) << 5 : ARM_REACHES_LOW_NUMBER | ( field & 0xFFFFu ) << 5 ) | reg );

	return layout_reach::DONE;

}

code::layout_reach code::arm_reaches_import ( link_state& s, const coff_relocation& moved, uint8_t* at, int64_t place, int64_t target, int32_t import ) {

	const link_import& one = s.imports [ import ];
	int64_t slot = s.pieces [ s.made [ LINK_MADE_ADDRESSES ] ].rva + one.slot;
	coff_relocation inner;

	if ( moved.kind == COFF_ARM64_ADDR64 ) {

		s.filled.push ( { place, static_cast < int64_t > ( coff_get64 ( at ) ), import } );
		coff_put64 ( at, 0 );

		return layout_reach::DONE;

	}

	switch ( moved.kind ) {

		case ARM_REACHES_BY_SLOT_PAGE:
		case ARM_REACHES_BY_THREAD_PAGE:
		case ARM_REACHES_ASKED_PAGE:

			inner.kind = COFF_ARM64_PAGE_REL21;
			coff_put32 ( at, coff_get32 ( at ) & ( moved.kind == ARM_REACHES_ASKED_PAGE ? ~31u : ~0u ) );

			return reaches_apply ( s, inner, at, place, slot, false );

		case ARM_REACHES_BY_SLOT_LOAD:
		case ARM_REACHES_BY_THREAD_LOAD:

			inner.kind = COFF_ARM64_PAGE_LOAD;

			return reaches_apply ( s, inner, at, place, slot, false );

		case ARM_REACHES_ASKED_LOAD:

			inner.kind = COFF_ARM64_PAGE_LOAD;
			coff_put32 ( at, coff_get32 ( at ) & ~1023u );

			return reaches_apply ( s, inner, at, place, slot, false );

		case ARM_REACHES_ASKED_REST:

			coff_put32 ( at, ARM_NOTHING );

			return layout_reach::DONE;

		default:

			return one.code ? reaches_apply ( s, moved, at, place, target, false ) : layout_reach::OUTSIDE;

	}

}

void code::arm_reaches_thunk ( uint8_t* at, int64_t place, int64_t slot ) {

	coff_put32 ( at, ARM_PAGE | ARM_X16 );
	arm_reaches_put_page ( at, ( slot >> 12 ) - ( place >> 12 ) );
	coff_put32 ( at + 4, 0xF9400000u | static_cast < uint32_t > ( slot & 4095 ) >> 3 << 10 | ARM_X16 << 5 | ARM_X16 );
	coff_put32 ( at + 8, ARM_BRANCH_TO | ARM_X16 << 5 );
	coff_put32 ( at + 12, ARM_BREAK | 1u << 5 );

}