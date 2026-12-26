#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/strings/text/text.h"

#if defined ( __linux__ )

#define ELF_ET_DYN 3u
#if defined ( __aarch64__ )

#define ELF_EM_HERE 183u
#define ELF_R_NONE 0u
#define ELF_R_64 257u
#define ELF_R_GLOB_DAT 1025u
#define ELF_R_JUMP_SLOT 1026u
#define ELF_R_RELATIVE 1027u
#define ELF_R_IRELATIVE 1032u

#else

#define ELF_EM_HERE 62u
#define ELF_R_NONE 0u
#define ELF_R_64 1u
#define ELF_R_GLOB_DAT 6u
#define ELF_R_JUMP_SLOT 7u
#define ELF_R_RELATIVE 8u
#define ELF_R_IRELATIVE 37u

#endif

#define ELF_PF_X 1u
#define ELF_PF_W 2u
#define ELF_PF_R 4u
#define ELF_MODULE_PAGE 4096ull

#define ELF_PT_NULL 0u
#define ELF_PT_LOAD 1u
#define ELF_PT_DYNAMIC 2u
#define ELF_PT_INTERP 3u
#define ELF_PT_PHDR 6u
#define ELF_PT_TLS 7u
#define ELF_PT_GNU_STACK 0x6474E551u
#define ELF_PT_GNU_RELRO 0x6474E552u

#define ELF_DT_NULL 0
#define ELF_DT_NEEDED 1
#define ELF_DT_PLTRELSZ 2
#define ELF_DT_HASH 4
#define ELF_DT_STRTAB 5
#define ELF_DT_SYMTAB 6
#define ELF_DT_RELA 7
#define ELF_DT_RELASZ 8
#define ELF_DT_RELAENT 9
#define ELF_DT_STRSZ 10
#define ELF_DT_SYMENT 11
#define ELF_DT_INIT 12
#define ELF_DT_FINI 13
#define ELF_DT_SONAME 14
#define ELF_DT_DEBUG 21
#define ELF_DT_JMPREL 23
#define ELF_DT_INIT_ARRAY 25
#define ELF_DT_FINI_ARRAY 26
#define ELF_DT_INIT_ARRAYSZ 27
#define ELF_DT_FINI_ARRAYSZ 28
#define ELF_DT_RUNPATH 29
#define ELF_DT_GNU_HASH 0x6FFFFEF5ll
#define ELF_DT_VERSYM 0x6FFFFFF0ll

#define ELF_SHN_UNDEF 0u
#define ELF_STB_LOCAL 0u
#define ELF_STB_GLOBAL 1u
#define ELF_STB_WEAK 2u
#define ELF_STT_NOTYPE 0u
#define ELF_STT_OBJECT 1u
#define ELF_STT_FUNC 2u
#define ELF_STT_TLS 6u
#define ELF_STT_GNU_IFUNC 10u

namespace os {

	struct elf_header {

		uint8_t ident [ 16 ];
		uint16_t type;
		uint16_t machine;
		uint32_t version;
		uint64_t entry;
		uint64_t program_offset;
		uint64_t section_offset;
		uint32_t flags;
		uint16_t header_size;
		uint16_t program_entry_size;
		uint16_t program_count;
		uint16_t section_entry_size;
		uint16_t section_count;
		uint16_t section_names;

	};

	struct elf_program {

		uint32_t type;
		uint32_t flags;
		uint64_t offset;
		uint64_t address;
		uint64_t physical;
		uint64_t file_size;
		uint64_t memory_size;
		uint64_t align;

	};

	struct elf_dynamic {

		int64_t tag;
		uint64_t value;

	};

	struct elf_symbol {

		uint32_t name;
		uint8_t info;
		uint8_t other;
		uint16_t section;
		uint64_t value;
		uint64_t size;

	};

	struct elf_relocation {

		uint64_t offset;
		uint64_t info;
		int64_t addend;

	};

	struct elf_module {

		uint8_t* base = nullptr;
		int64_t size = 0;
		uintptr_t bias = 0;
		const elf_dynamic* dynamic = nullptr;
		elf_module* next = nullptr;
		stock::text path;
		stock::list < elf_module* > needs;
		int32_t users = 1;
		bool hosted = false;

	};

	struct elf_modules {

		stock::spin lock;
		elf_module* first = nullptr;

	};

	extern elf_modules elf_modules_now;

	struct elf_link_map {

		uintptr_t base;
		const char* name;
		const elf_dynamic* dynamic;
		elf_link_map* next;
		elf_link_map* previous;

	};

	struct elf_debug {

		int32_t version;
		elf_link_map* map;
		uintptr_t brk;
		int32_t state;
		uintptr_t loader_base;

	};

	struct elf_symbols {

		uintptr_t bias = 0;
		const elf_symbol* symbols = nullptr;
		const char* names = nullptr;
		uint64_t names_size = 0;
		const uint32_t* hash = nullptr;
		const uint32_t* gnu_hash = nullptr;
		const uint16_t* versions = nullptr;

	};

	bool elf_loaded_symbols ( const uint8_t* base, elf_symbols& out );

	bool elf_mapped_symbols ( uintptr_t bias, const elf_dynamic* dynamic, elf_symbols& out );

	elf_link_map* elf_loaded_list ( );

	elf_module* elf_module_open ( const char* path, stock::text& why );

	void elf_module_close ( elf_module* module );

	bool elf_module_known ( const void* handle );

	elf_module* elf_module_share ( const stock::text& path );

	bool elf_module_need ( elf_module& module, const char* name, stock::text& why );

	void elf_module_let_go ( elf_module& module );

	void* elf_module_outside ( const elf_module& module, const char* name );

	elf_link_map* elf_loaded_find ( const char* name );

	bool elf_module_relocate ( elf_module& module, const elf_symbols& table, stock::text& why );

	void elf_module_calls ( const elf_module& module, int64_t list_tag, int64_t size_tag, int64_t single_tag, bool backward );

	int32_t elf_protection ( uint32_t flags );

	const elf_symbol* elf_symbol_find ( const elf_symbols& table, const char* name );

	void* elf_symbol_address ( const elf_symbols& table, const char* name );

	uint32_t elf_hash ( const char* name );

	uint32_t elf_gnu_hash ( const char* name );

	bool elf_name_same ( const char* a, const char* b );

}

#endif