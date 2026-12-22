#pragma once

#include "code/compile/link/elf_image/elf_image.h"

#define ELF_SECTIONS_HEADER 64
#define ELF_SECTIONS_SYMBOL 24
#define ELF_SECTIONS_BYTES 1u
#define ELF_SECTIONS_SYMBOLS 2u
#define ELF_SECTIONS_NAMES 3u
#define ELF_SECTIONS_DYNAMIC 6u
#define ELF_SECTIONS_ZEROED 8u
#define ELF_SECTIONS_WRITE 0x1u
#define ELF_SECTIONS_LOADED 0x2u
#define ELF_SECTIONS_EXECUTE 0x4u
#define ELF_SECTIONS_THREADS 0x400u
#define ELF_SECTIONS_GLOBAL 0x10
#define ELF_SECTIONS_FUNCTION 2
#define ELF_SECTIONS_OBJECT 1
#define ELF_SECTIONS_START_AT 40
#define ELF_SECTIONS_COUNT_AT 58

namespace code {

	struct elf_part {

		const char* name = "";
		uint32_t kind = ELF_SECTIONS_BYTES;
		uint32_t flags = 0;
		int64_t rva = 0;
		int64_t file_at = 0;
		int64_t size = 0;
		uint32_t link = 0;
		uint32_t info = 0;
		int64_t align = 1;
		int64_t step = 0;

	};

	struct elf_symbols {

		stock::list < uint8_t > entries;
		stock::list < uint8_t > names;

	};

	void elf_sections_write ( const link_state& s, const elf_dynamic& linking, stock::list < uint8_t >& out );

	void elf_sections_loaded ( const link_state& s, stock::list < elf_part >& parts );

	void elf_sections_dynamic ( const link_output& from, int64_t file_at, const elf_dynamic& linking, stock::list < elf_part >& parts );

	int64_t elf_sections_file_at ( const link_state& s, int32_t output );

	void elf_sections_symbols ( const link_state& s, const stock::list < elf_part >& parts, bool global, elf_symbols& made );

	void elf_sections_append ( stock::list < elf_part >& parts, elf_part one, const stock::list < uint8_t >& bytes, stock::list < uint8_t >& out );

}