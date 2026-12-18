#include "os/linux/elf/elf.h"
#include "os/linux/kernel/kernel.h"

#if defined ( __linux__ )

bool os::elf_loaded_symbols ( const uint8_t* base, elf_symbols& out ) {

	out = elf_symbols ( );

	if ( !base || base [ 0 ] != 0x7F || base [ 1 ] != 'E' || base [ 2 ] != 'L' || base [ 3 ] != 'F' || base [ 4 ] != 2 )
		return false;

	const elf_header* header = reinterpret_cast < const elf_header* > ( base );
	const elf_program* programs = reinterpret_cast < const elf_program* > ( base + header->program_offset );
	const elf_dynamic* dynamic = nullptr;
	bool loaded = false;

	for ( uint32_t i = 0; i < header->program_count; i++ ) {

		if ( programs [ i ].type == ELF_PT_LOAD && !loaded ) {

			out.bias = reinterpret_cast < uintptr_t > ( base ) + programs [ i ].offset - programs [ i ].address;
			loaded = true;

		}

	}

	if ( !loaded )
		return false;

	for ( uint32_t i = 0; i < header->program_count; i++ )
		if ( programs [ i ].type == ELF_PT_DYNAMIC )
			dynamic = reinterpret_cast < const elf_dynamic* > ( out.bias + programs [ i ].address );

	return dynamic && elf_mapped_symbols ( out.bias, dynamic, out );

}

bool os::elf_mapped_symbols ( uintptr_t bias, const elf_dynamic* dynamic, elf_symbols& out ) {

	out = elf_symbols ( );
	out.bias = bias;

	if ( !dynamic )
		return false;

	for ( const elf_dynamic* each = dynamic; each->tag != ELF_DT_NULL; each++ ) {

		uintptr_t at = each->value >= bias ? each->value : bias + each->value;

		if ( each->tag == ELF_DT_SYMTAB )
			out.symbols = reinterpret_cast < const elf_symbol* > ( at );
		else if ( each->tag == ELF_DT_STRTAB )
			out.names = reinterpret_cast < const char* > ( at );
		else if ( each->tag == ELF_DT_STRSZ )
			out.names_size = each->value;
		else if ( each->tag == ELF_DT_HASH )
			out.hash = reinterpret_cast < const uint32_t* > ( at );
		else if ( each->tag == ELF_DT_GNU_HASH )
			out.gnu_hash = reinterpret_cast < const uint32_t* > ( at );
		else if ( each->tag == ELF_DT_VERSYM )
			out.versions = reinterpret_cast < const uint16_t* > ( at );

	}

	return out.symbols && out.names && ( out.hash || out.gnu_hash );

}

const os::elf_symbol* os::elf_symbol_find ( const elf_symbols& table, const char* name ) {

	auto usable = [ & ] ( uint32_t index ) {

		const elf_symbol& symbol = table.symbols [ index ];
		uint32_t binding = symbol.info >> 4;
		uint32_t kind = symbol.info & 0xFu;

		if ( symbol.section == ELF_SHN_UNDEF || ( binding != ELF_STB_GLOBAL && binding != ELF_STB_WEAK ) )
			return false;

		if ( kind != ELF_STT_FUNC && kind != ELF_STT_OBJECT && kind != ELF_STT_NOTYPE && kind != ELF_STT_GNU_IFUNC && kind != ELF_STT_TLS )
			return false;

		if ( table.names_size > 0 && symbol.name >= table.names_size )
			return false;

		return elf_name_same ( table.names + symbol.name, name );

	};

	if ( table.gnu_hash ) {

		uint32_t buckets = table.gnu_hash [ 0 ];
		uint32_t first = table.gnu_hash [ 1 ];
		uint32_t bloom_size = table.gnu_hash [ 2 ];
		const uint32_t* bucket = table.gnu_hash + 4 + bloom_size * 2;
		const uint32_t* chain = bucket + buckets;
		uint32_t hash = elf_gnu_hash ( name );

		if ( buckets == 0 )
			return nullptr;

		uint32_t index = bucket [ hash % buckets ];

		if ( index < first )
			return nullptr;

		for ( ;; ) {

			uint32_t other = chain [ index - first ];

			if ( ( other | 1u ) == ( hash | 1u ) && usable ( index ) )
				return &table.symbols [ index ];

			if ( other & 1u )
				return nullptr;

			index++;

		}

	}

	if ( table.hash ) {

		uint32_t buckets = table.hash [ 0 ];
		const uint32_t* bucket = table.hash + 2;
		const uint32_t* chain = bucket + buckets;

		if ( buckets == 0 )
			return nullptr;

		for ( uint32_t index = bucket [ elf_hash ( name ) % buckets ]; index != 0; index = chain [ index ] )
			if ( usable ( index ) )
				return &table.symbols [ index ];

	}

	return nullptr;

}

void* os::elf_symbol_address ( const elf_symbols& table, const char* name ) {

	const elf_symbol* found = elf_symbol_find ( table, name );

	if ( !found )
		return nullptr;

	void* address = reinterpret_cast < void* > ( table.bias + found->value );

	if ( ( found->info & 0xFu ) == ELF_STT_GNU_IFUNC )
		address = reinterpret_cast < void* ( * ) ( ) > ( address ) ( );

	return address;

}

os::elf_link_map* os::elf_loaded_list ( ) {

	const uint64_t* dynamic = linux_process_now.dynamic;

	for ( ; dynamic && dynamic [ 0 ] != ELF_DT_NULL; dynamic += 2 ) {

		if ( dynamic [ 0 ] != ELF_DT_DEBUG )
			continue;

		const elf_debug* debug = reinterpret_cast < const elf_debug* > ( dynamic [ 1 ] );

		return debug ? debug->map : nullptr;

	}

	return nullptr;

}

uint32_t os::elf_hash ( const char* name ) {

	uint32_t hash = 0;

	for ( const uint8_t* at = reinterpret_cast < const uint8_t* > ( name ); *at; at++ ) {

		hash = ( hash << 4 ) + *at;

		uint32_t high = hash & 0xF0000000u;

		if ( high )
			hash ^= high >> 24;

		hash &= ~high;

	}

	return hash;

}

uint32_t os::elf_gnu_hash ( const char* name ) {

	uint32_t hash = 5381;

	for ( const uint8_t* at = reinterpret_cast < const uint8_t* > ( name ); *at; at++ )
		hash = hash * 33 + *at;

	return hash;

}

bool os::elf_name_same ( const char* a, const char* b ) {

	while ( *a && *a == *b ) {

		a++;
		b++;

	}

	return *a == *b;

}

#endif