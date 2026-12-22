#pragma once

#include "code/compile/link/coff/coff.h"

#define ELF_OBJECT_HEADER 64
#define ELF_OBJECT_SECTION 64
#define ELF_OBJECT_SYMBOL 24
#define ELF_OBJECT_RELOCATION 24
#define ELF_OBJECT_MOVABLE_PARTS 1
#define ELF_OBJECT_AMD64 62
#define ELF_OBJECT_MOST_ALIGN 8192

#define ELF_OBJECT_BYTES 1u
#define ELF_OBJECT_SYMBOLS 2u
#define ELF_OBJECT_NAMES 3u
#define ELF_OBJECT_RELOCATIONS 4u
#define ELF_OBJECT_ZEROED 8u
#define ELF_OBJECT_STARTERS 14u
#define ELF_OBJECT_GROUP 17u
#define ELF_OBJECT_NUMBERS 18u

#define ELF_OBJECT_WRITE 0x1u
#define ELF_OBJECT_LOADED 0x2u
#define ELF_OBJECT_EXECUTE 0x4u
#define ELF_OBJECT_INFO_NUMBER 0x40u
#define ELF_OBJECT_GROUPED 0x200u
#define ELF_OBJECT_THREADS 0x400u
#define ELF_OBJECT_COMPRESSED 0x800u
#define ELF_OBJECT_LEFT_OUT 0x80000000u

#define ELF_OBJECT_FIRST_SPECIAL 0xFF00
#define ELF_OBJECT_NO_VALUE 0xFFF1
#define ELF_OBJECT_COMMON 0xFFF2
#define ELF_OBJECT_ELSEWHERE 0xFFFF

#define ELF_OBJECT_LOCAL 0
#define ELF_OBJECT_GLOBAL 1
#define ELF_OBJECT_WEAK 2
#define ELF_OBJECT_DATA 1
#define ELF_OBJECT_FUNCTION 2
#define ELF_OBJECT_SECTION_SYMBOL 3
#define ELF_OBJECT_FILE 4
#define ELF_OBJECT_THREAD 6
#define ELF_OBJECT_CHOSEN_AT_START 10

#define ELF_OBJECT_ADDRESS 1u
#define ELF_OBJECT_DISTANCE 2u
#define ELF_OBJECT_CALL 4u
#define ELF_OBJECT_SLOT 9u
#define ELF_OBJECT_ADDRESS32 10u
#define ELF_OBJECT_THREAD_SLOT 22u
#define ELF_OBJECT_THREAD_OFFSET 23u
#define ELF_OBJECT_SLOT_SHORT 41u
#define ELF_OBJECT_SLOT_LONG 42u

#define ELF_OBJECT_NAMED 6
#define ELF_OBJECT_DIRECTIVES ".lathe.directives"
#define ELF_OBJECT_SEALED ".data.rel.ro"
#define ELF_OBJECT_PLAIN ".rodata"

namespace code {

	struct elf_object_called {

		const char* linked;
		const char* written;

	};

	struct elf_header {

		stock::text name;
		uint32_t name_at = 0;
		uint32_t kind = 0;
		uint64_t flags = 0;
		int64_t file_at = 0;
		int64_t size = 0;
		uint32_t link = 0;
		uint32_t info = 0;
		int64_t align = 1;
		int64_t step = 0;

	};

	struct elf_symbol_entry {

		stock::text name;
		uint8_t bind = ELF_OBJECT_LOCAL;
		uint8_t kind = 0;
		int32_t section = 0;
		uint64_t value = 0;
		uint64_t size = 0;

	};

	struct elf_reading {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		coff_object* out = nullptr;
		stock::writer* why = nullptr;
		stock::list < elf_header > headers;
		stock::list < elf_symbol_entry > symbols;
		stock::list < int32_t > section_of;
		stock::list < int32_t > symbol_of;
		stock::list < int32_t > slot_of;

	};

	struct elf_writing {

		const coff_object* from = nullptr;
		stock::list < uint8_t >* out = nullptr;
		stock::list < elf_header > headers;
		stock::list < uint8_t > section_names;
		stock::list < uint8_t > symbol_names;
		stock::list < int32_t > group_of;
		stock::list < int32_t > number_of;
		stock::list < int32_t > symbol_of;
		int32_t locals = 0;
		int32_t symbol_table = 0;

	};

	extern const elf_object_called elf_object_names [ ELF_OBJECT_NAMED ];

	bool elf_object_is ( const uint8_t* bytes, int64_t size );
	bool elf_object_read ( const uint8_t* bytes, int64_t size, const char* path, coff_object& out, stock::writer& why );
	bool elf_object_read_text ( const elf_reading& r, uint32_t table, uint32_t at, stock::text& out );
	bool elf_object_read_headers ( elf_reading& r );
	bool elf_object_read_symbols ( elf_reading& r );
	bool elf_object_add_sections ( elf_reading& r );
	bool elf_object_add_groups ( elf_reading& r );
	bool elf_object_add_symbols ( elf_reading& r );
	int32_t elf_object_zero ( elf_reading& r );
	int32_t elf_object_slot ( elf_reading& r, int32_t symbol );
	bool elf_object_thread_load ( stock::list < uint8_t >& bytes, int64_t offset );
	bool elf_object_add_relocations ( elf_reading& r );
	bool elf_object_relocate ( elf_reading& r, int32_t section, int64_t offset, uint32_t symbol, uint32_t kind, int64_t addend );

	void elf_object_write ( const coff_object& from, stock::list < uint8_t >& out );
	bool elf_object_left_out ( const coff_section& one );
	int32_t elf_object_leader ( const coff_object& from, int32_t section );
	elf_header elf_object_header_of ( const coff_section& one );
	uint32_t elf_object_name ( stock::list < uint8_t >& names, const stock::text& name );
	void elf_object_number ( elf_writing& w );
	void elf_object_begin ( elf_writing& w, elf_header& one );
	void elf_object_end ( elf_writing& w, elf_header& one );
	void elf_object_write_groups ( elf_writing& w );
	void elf_object_write_sections ( elf_writing& w );
	void elf_object_write_symbols ( elf_writing& w );
	elf_symbol_entry elf_object_entry_of ( const elf_writing& w, int32_t symbol );
	void elf_object_write_names ( elf_writing& w, stock::list < uint8_t >& names, const char* name );

}