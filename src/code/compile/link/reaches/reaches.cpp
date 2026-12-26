#include "code/compile/link/reaches/reaches.h"
#include "code/compile/link/arm64/arm_reaches/arm_reaches.h"
#include "code/compile/link/elf_image/elf_image.h"
#include "code/compile/link/x64/x64_reaches/x64_reaches.h"

constinit const code::reaches_kinds code::reaches_known [ 2 ] = {
	{ COFF_AMD64_ADDR64, COFF_AMD64_ADDR32, COFF_AMD64_ADDR32NB, COFF_AMD64_REL32, COFF_AMD64_SECTION, COFF_AMD64_SECREL, 8, 6, 18, 1, "/lib64/ld-linux-x86-64.so.2" },
	{ COFF_ARM64_ADDR64, COFF_ARM64_ADDR32, COFF_ARM64_ADDR32NB, COFF_ARM64_REL32, COFF_ARM64_SECTION, COFF_ARM64_SECREL, 1027, 1025, 1030, 257, "/lib/ld-linux-aarch64.so.1" }
};

const code::reaches_kinds& code::reaches_kinds_of ( uint16_t machine ) {

	return reaches_known [ machine == COFF_MACHINE_ARM64 ? 1 : 0 ];

}

uint16_t code::reaches_machine_of ( os::processor_kind processor ) {

	return processor == os::processor_kind::ARM64 ? COFF_MACHINE_ARM64 : COFF_MACHINE_AMD64;

}

uint16_t code::reaches_elf_machine ( uint16_t machine ) {

	return machine == COFF_MACHINE_ARM64 ? REACHES_ELF_ARM64 : REACHES_ELF_AMD64;

}

uint16_t code::reaches_coff_machine ( uint16_t elf ) {

	return elf == REACHES_ELF_AMD64 ? COFF_MACHINE_AMD64 : elf == REACHES_ELF_ARM64 ? COFF_MACHINE_ARM64 : COFF_MACHINE_UNKNOWN;

}

int64_t code::reaches_width ( uint16_t machine, uint16_t kind ) {

	const reaches_kinds& kinds = reaches_kinds_of ( machine );

	return kind == kinds.address ? 8 : kind == kinds.section ? 2 : kind == COFF_NOTHING ? 0 : 4;

}

code::coff_relocation code::reaches_from_code ( uint16_t machine, const assembled_relocation& moved, int32_t symbol ) {

	coff_relocation made;

	made.offset = static_cast < uint32_t > ( moved.offset );
	made.symbol = symbol;

	if ( machine == COFF_MACHINE_ARM64 )
		arm_reaches_from_code ( moved, made );
	else
		x64_reaches_from_code ( moved, made );

	return made;

}

bool code::reaches_read ( elf_reading& r, int32_t section, int64_t offset, uint32_t symbol, uint32_t kind, int64_t addend ) {

	if ( r.out->machine == COFF_MACHINE_ARM64 )
		return arm_reaches_read ( r, section, offset, symbol, kind, addend );

	return x64_reaches_read ( r, section, offset, symbol, kind, addend );

}

code::elf_object_reach code::reaches_write ( const coff_object& from, const coff_section& section, const coff_relocation& moved, uint8_t* at ) {

	return from.machine == COFF_MACHINE_ARM64 ? arm_reaches_write ( from, section, moved, at ) : x64_reaches_write ( from, section, moved, at );

}

int64_t code::reaches_thunk_size ( const link_state& s ) {

	return s.options.processor == os::processor_kind::ARM64 ? ARM_REACHES_THUNK : X64_REACHES_THUNK;

}

void code::reaches_thunk ( const link_state& s, uint8_t* at, int64_t place, int64_t slot ) {

	if ( s.options.processor == os::processor_kind::ARM64 )
		arm_reaches_thunk ( at, place, slot );
	else
		x64_reaches_thunk ( at, place, slot );

}

code::layout_reach code::reaches_apply ( link_state& s, const coff_relocation& moved, uint8_t* at, int64_t place, int64_t target, bool absolute ) {

	const reaches_kinds& kinds = reaches_kinds_of ( reaches_machine_of ( s.options.processor ) );

	if ( moved.kind == kinds.address ) {

		coff_put64 ( at, coff_get64 ( at ) + static_cast < uint64_t > ( target ) + ( absolute ? 0 : s.base ) );

		if ( !absolute )
			s.fixups.push ( place );

		return layout_reach::DONE;

	}

	if ( moved.kind == kinds.section ) {

		int32_t output = absolute ? -1 : layout_output_at ( s, target );

		coff_put16 ( at, static_cast < uint16_t > ( output >= 0 ? s.outputs [ output ].number : 0 ) );

		return layout_reach::DONE;

	}

	if ( moved.kind == kinds.section_relative ) {

		int32_t output = absolute ? -1 : layout_output_at ( s, target );
		int64_t offset = s.options.system == os::system_kind::LINUX ? elf_image_thread_offset ( s, target ) : target - ( output >= 0 ? s.outputs [ output ].rva : 0 );

		coff_put32 ( at, static_cast < uint32_t > ( static_cast < int32_t > ( coff_get32 ( at ) ) + offset ) );

		return layout_reach::DONE;

	}

	if ( moved.kind == kinds.image ) {

		coff_put32 ( at, static_cast < uint32_t > ( static_cast < int32_t > ( coff_get32 ( at ) ) + target ) );

		return layout_reach::DONE;

	}

	if ( moved.kind == kinds.address_short ) {

		int64_t value = static_cast < int32_t > ( coff_get32 ( at ) ) + target + ( absolute ? 0 : static_cast < int64_t > ( s.base ) );

		coff_put32 ( at, static_cast < uint32_t > ( value ) );

		return value < 0 || value > 0xFFFFFFFFll ? layout_reach::TOO_FAR : layout_reach::DONE;

	}

	if ( s.options.processor == os::processor_kind::ARM64 )
		return arm_reaches_apply ( s, moved, at, place, target, absolute );

	return x64_reaches_apply ( s, moved, at, place, target );

}