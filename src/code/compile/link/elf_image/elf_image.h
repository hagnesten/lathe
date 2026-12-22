#pragma once

#include "code/compile/link/linker/linker.h"

#define ELF_IMAGE_LOADER "/lib64/ld-linux-x86-64.so.2"
#define ELF_IMAGE_HEADER 64
#define ELF_IMAGE_SEGMENT 56
#define ELF_IMAGE_RELOCATION 24
#define ELF_IMAGE_SYMBOL 24
#define ELF_IMAGE_NAMES 8
#define ELF_IMAGE_TAGS 12
#define ELF_IMAGE_TAG 16
#define ELF_IMAGE_MOVABLE 3
#define ELF_IMAGE_AMD64 62
#define ELF_IMAGE_LOAD 1u
#define ELF_IMAGE_DYNAMIC 2u
#define ELF_IMAGE_INTERPRETER 3u
#define ELF_IMAGE_HEADERS 6u
#define ELF_IMAGE_THREADS 7u
#define ELF_IMAGE_STACK 0x6474E551u
#define ELF_IMAGE_SEALED 0x6474E552u
#define ELF_IMAGE_EXECUTE 1u
#define ELF_IMAGE_WRITE 2u
#define ELF_IMAGE_READ 4u
#define ELF_IMAGE_RELATIVE 8
#define ELF_IMAGE_TAG_HASHES 4
#define ELF_IMAGE_TAG_NAMES 5
#define ELF_IMAGE_TAG_SYMBOLS 6
#define ELF_IMAGE_TAG_RELOCATIONS 7
#define ELF_IMAGE_TAG_RELOCATIONS_SIZE 8
#define ELF_IMAGE_TAG_RELOCATION_SIZE 9
#define ELF_IMAGE_TAG_NAMES_SIZE 10
#define ELF_IMAGE_TAG_SYMBOL_SIZE 11
#define ELF_IMAGE_TAG_DEBUGGER 21
#define ELF_IMAGE_TAG_RELATIVES 0x6FFFFFF9
#define ELF_IMAGE_TAG_FLAGS 0x6FFFFFFB
#define ELF_IMAGE_PROGRAM_NOW 0x08000001

namespace code {

	struct elf_segment {

		uint32_t kind = ELF_IMAGE_LOAD;
		uint32_t rights = ELF_IMAGE_READ;
		int64_t file_at = 0;
		int64_t rva = 0;
		int64_t filled = 0;
		int64_t size = 0;
		int64_t align = LINK_SECTION_ALIGN;

	};

	int64_t elf_image_thread_align ( const link_state& s );

	int64_t elf_image_thread_offset ( const link_state& s, int64_t rva );

	void elf_image_dynamic ( link_state& s );

	void elf_image_write ( link_state& s, stock::list < uint8_t >& out );

}