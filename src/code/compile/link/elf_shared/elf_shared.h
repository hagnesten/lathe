#pragma once

#include "code/compile/link/linker/linker.h"

#define ELF_SHARED_HEADER 64
#define ELF_SHARED_SEGMENT 56
#define ELF_SHARED_SYMBOL 24
#define ELF_SHARED_SECTION 64
#define ELF_SHARED_KIND 3
#define ELF_SHARED_AMD64 62
#define ELF_SHARED_LOAD 1u
#define ELF_SHARED_DYNAMIC 2u
#define ELF_SHARED_TAG_NAMES 5
#define ELF_SHARED_TAG_SYMBOLS 6
#define ELF_SHARED_TAG_NAMES_SIZE 10
#define ELF_SHARED_TAG_CALLED 14
#define ELF_SHARED_SYMBOLS_SECTION 11u
#define ELF_SHARED_FUNCTION 2
#define ELF_SHARED_CHOSEN_AT_START 10
#define ELF_SHARED_LOCAL 0

namespace code {

	struct elf_shared_reading {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		int64_t names = 0;
		int64_t names_size = 0;
		int64_t symbols = 0;
		int64_t called = -1;

	};

	bool elf_shared_is ( const uint8_t* bytes, int64_t size );

	bool elf_shared_within ( const elf_shared_reading& r, int64_t at, int64_t size );

	int64_t elf_shared_place ( const elf_shared_reading& r, uint64_t address );

	bool elf_shared_tables ( elf_shared_reading& r );

	bool elf_shared_word ( const elf_shared_reading& r, int64_t at, stock::text& out );

	bool elf_shared_read ( const uint8_t* bytes, int64_t size, const stock::text& path, link_shared& out, stock::writer& why );

}