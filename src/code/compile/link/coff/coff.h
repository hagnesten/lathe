#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "os/process/machine/machine.h"

#define COFF_MACHINE_UNKNOWN 0x0000
#define COFF_MACHINE_AMD64 0x8664
#define COFF_MACHINE_ARM64 0xAA64
#define COFF_HEADER_SIZE 20
#define COFF_BIG_HEADER_SIZE 56
#define COFF_SECTION_HEADER_SIZE 40
#define COFF_SYMBOL_SIZE 18
#define COFF_BIG_SYMBOL_SIZE 20
#define COFF_RELOCATION_SIZE 10
#define COFF_MOST_SMALL_SECTIONS 65279
#define COFF_MOST_SECTIONS 16777216
#define COFF_MOST_SYMBOLS 67108864
#define COFF_MOST_BYTES 2147483647ll
#define COFF_MOST_ZEROED 1073741824ll
#define COFF_CODE 0x00000020u
#define COFF_INITIALIZED 0x00000040u
#define COFF_UNINITIALIZED 0x00000080u
#define COFF_LINK_INFO 0x00000200u
#define COFF_LINK_REMOVE 0x00000800u
#define COFF_LINK_COMDAT 0x00001000u
#define COFF_ALIGN_MASK 0x00F00000u
#define COFF_ALIGN_SHIFT 20
#define COFF_RELOCATIONS_OVERFLOW 0x01000000u
#define COFF_DISCARDABLE 0x02000000u
#define COFF_SHARED 0x10000000u
#define COFF_EXECUTE 0x20000000u
#define COFF_READ 0x40000000u
#define COFF_WRITE 0x80000000u
#define COFF_NOTHING 0x0000
#define COFF_AMD64_ABSOLUTE 0x0000
#define COFF_AMD64_ADDR64 0x0001
#define COFF_AMD64_ADDR32 0x0002
#define COFF_AMD64_ADDR32NB 0x0003
#define COFF_AMD64_REL32 0x0004
#define COFF_AMD64_REL32_5 0x0009
#define COFF_AMD64_SECTION 0x000A
#define COFF_AMD64_SECREL 0x000B
#define COFF_AMD64_SECREL7 0x000C
#define COFF_AMD64_TOKEN 0x000D
#define COFF_AMD64_SREL32 0x000E
#define COFF_ARM64_ABSOLUTE 0x0000
#define COFF_ARM64_ADDR32 0x0001
#define COFF_ARM64_ADDR32NB 0x0002
#define COFF_ARM64_BRANCH26 0x0003
#define COFF_ARM64_PAGE_REL21 0x0004
#define COFF_ARM64_REL21 0x0005
#define COFF_ARM64_PAGE_ADD 0x0006
#define COFF_ARM64_PAGE_LOAD 0x0007
#define COFF_ARM64_SECREL 0x0008
#define COFF_ARM64_SECREL_LOW12 0x0009
#define COFF_ARM64_SECREL_HIGH12 0x000A
#define COFF_ARM64_SECREL_LOAD 0x000B
#define COFF_ARM64_TOKEN 0x000C
#define COFF_ARM64_SECTION 0x000D
#define COFF_ARM64_ADDR64 0x000E
#define COFF_ARM64_BRANCH19 0x000F
#define COFF_ARM64_BRANCH14 0x0010
#define COFF_ARM64_REL32 0x0011
#define COFF_UNDEFINED 0
#define COFF_ABSOLUTE -1
#define COFF_DEBUG -2
#define COFF_STORAGE_END_OF_FUNCTION 0xFF
#define COFF_STORAGE_EXTERNAL 2
#define COFF_STORAGE_STATIC 3
#define COFF_STORAGE_LABEL 6
#define COFF_STORAGE_FUNCTION 101
#define COFF_STORAGE_FILE 103
#define COFF_STORAGE_SECTION 104
#define COFF_STORAGE_WEAK_EXTERNAL 105
#define COFF_TYPE_FUNCTION 0x20
#define COFF_TYPE_THREAD 0x100
#define COFF_PICK_NO_DUPLICATES 1
#define COFF_PICK_ANY 2
#define COFF_PICK_SAME_SIZE 3
#define COFF_PICK_EXACT_MATCH 4
#define COFF_PICK_ASSOCIATIVE 5
#define COFF_PICK_LARGEST 6
#define COFF_NOTES ".debug"
#define COFF_FRAMES ".eh_frame"

#define COFF_WEAK_NO_LIBRARY 1
#define COFF_WEAK_LIBRARY 2
#define COFF_WEAK_ALIAS 3
#define COFF_WEAK_ANTI_DEPENDENCY 4

namespace code {

	struct coff_relocation {

		uint32_t offset = 0;
		int32_t symbol = -1;
		uint16_t kind = 0;
		int64_t addend = 0;

	};

	struct coff_section {

		stock::text name;
		uint32_t flags = 0;
		int64_t size = 0;
		stock::list < uint8_t > bytes;
		stock::list < coff_relocation > relocations;
		uint8_t pick = 0;
		int32_t associate = 0;

	};

	struct coff_symbol {

		stock::text name;
		int32_t section = COFF_UNDEFINED;
		uint32_t value = 0;
		uint16_t type = 0;
		uint8_t storage = COFF_STORAGE_EXTERNAL;
		bool definition = false;
		int32_t fallback = -1;
		uint32_t search = 0;

	};

	struct coff_object {

		stock::text path;
		os::system_kind system = os::system_kind::WINDOWS;
		uint16_t machine = COFF_MACHINE_AMD64;
		stock::list < coff_section > sections;
		stock::list < coff_symbol > symbols;

	};

	extern const uint8_t coff_big_class [ 16 ];

	bool coff_read ( const uint8_t* bytes, int64_t size, const char* path, coff_object& out, stock::writer& why );

	bool coff_read_symbols ( const uint8_t* bytes, int64_t size, bool big, int64_t table, int64_t count, coff_object& out, stock::list < int32_t >& raw_to_mine, stock::writer& why );

	void coff_write ( const coff_object& from, stock::list < uint8_t >& out );

	bool coff_is_big ( const uint8_t* bytes, int64_t size );

	bool coff_is_import ( const uint8_t* bytes, int64_t size );

	int32_t coff_alignment ( uint32_t flags );

	uint32_t coff_alignment_flags ( int32_t align );

	int32_t coff_add_section ( coff_object& into, const char* name, uint32_t flags, int32_t align );

	int32_t coff_add_symbol ( coff_object& into, const stock::text& name, int32_t section, uint32_t value, uint8_t storage );

	bool coff_is_global ( const coff_symbol& one );

	bool coff_is_note ( const coff_section& one );

	uint16_t coff_get16 ( const uint8_t* at );

	uint32_t coff_get32 ( const uint8_t* at );

	uint64_t coff_get64 ( const uint8_t* at );

	void coff_put16 ( uint8_t* at, uint16_t value );

	void coff_put32 ( uint8_t* at, uint32_t value );

	void coff_put64 ( uint8_t* at, uint64_t value );

	void coff_push16 ( stock::list < uint8_t >& out, uint16_t value );

	void coff_push32 ( stock::list < uint8_t >& out, uint32_t value );

	void coff_push64 ( stock::list < uint8_t >& out, uint64_t value );

	void coff_push_zeros ( stock::list < uint8_t >& out, int64_t count );

	void coff_push_natural ( stock::list < uint8_t >& out, uint64_t value );

	void coff_push_signed ( stock::list < uint8_t >& out, int64_t value );

	stock::text coff_name_text ( const uint8_t* bytes, int32_t most );

}