#include "os/linux/elf/elf.h"
#include "os/linux/kernel/kernel.h"
#include "os/files/files/files.h"
#include "os/process/inside/inside.h"
#include "stock/containers/list/list.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "stock/essentials/basics/basics.h"

#if defined ( __linux__ )

constinit os::elf_modules os::elf_modules_now;

os::elf_module* os::elf_module_open ( const char* path, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( inside_load ( stock::text ( path ), bytes ) != file_error::NONE ) {

		why = stock::text ( "the library file cannot be read" );

		return nullptr;

	}

	const elf_header* header = reinterpret_cast < const elf_header* > ( bytes.data ( ) );

	if ( bytes.count ( ) < static_cast < int32_t > ( sizeof ( elf_header ) ) || bytes [ 0 ] != 0x7F || bytes [ 1 ] != 'E' || bytes [ 2 ] != 'L' || bytes [ 3 ] != 'F' || bytes [ 4 ] != 2 || header->type != ELF_ET_DYN || header->machine != ELF_EM_X86_64 ) {

		why = stock::text ( "the file is not a 64-bit x86 ELF shared library" );

		return nullptr;

	}

	if ( header->program_offset + static_cast < uint64_t > ( header->program_count ) * sizeof ( elf_program ) > static_cast < uint64_t > ( bytes.count ( ) ) ) {

		why = stock::text ( "the program headers are cut short" );

		return nullptr;

	}

	const elf_program* programs = reinterpret_cast < const elf_program* > ( bytes.data ( ) + header->program_offset );
	const elf_program* dynamic = nullptr;
	uint64_t low = ~0ull;
	uint64_t high = 0;

	for ( uint32_t i = 0; i < header->program_count; i++ ) {

		const elf_program& each = programs [ i ];

		if ( each.type == ELF_PT_DYNAMIC )
			dynamic = &each;

		if ( each.type == ELF_PT_TLS && each.memory_size > 0 ) {

			why = stock::text ( "the library has thread_local variables, which Lathe's loader does not place" );

			return nullptr;

		}

		if ( each.type != ELF_PT_LOAD )
			continue;

		if ( each.offset + each.file_size > static_cast < uint64_t > ( bytes.count ( ) ) || each.file_size > each.memory_size ) {

			why = stock::text ( "a segment of the library is cut short" );

			return nullptr;

		}

		low = stock::min ( low, each.address & ~( ELF_MODULE_PAGE - 1 ) );
		high = stock::max ( high, each.address + each.memory_size );

	}

	if ( !dynamic || low >= high ) {

		why = stock::text ( "the library has no dynamic section or nothing to load" );

		return nullptr;

	}

	int64_t size = static_cast < int64_t > ( ( high - low + ELF_MODULE_PAGE - 1 ) & ~( ELF_MODULE_PAGE - 1 ) );
	uint8_t* base = static_cast < uint8_t* > ( linux_map ( nullptr, size, LINUX_PROT_READ | LINUX_PROT_WRITE, LINUX_MAP_PRIVATE | LINUX_MAP_ANONYMOUS, -1, 0 ) );

	if ( !base ) {

		why = stock::text ( "there is no memory for the library" );

		return nullptr;

	}

	elf_module* module = stock::construct < elf_module > ( stock::allocate ( sizeof ( elf_module ), stock::memory_tag::CODE ) );
	elf_symbols table;

	module->base = base;
	module->size = size;
	module->bias = reinterpret_cast < uintptr_t > ( base ) - low;
	module->dynamic = reinterpret_cast < const elf_dynamic* > ( module->bias + dynamic->address );
	module->path = stock::text ( path );

	for ( uint32_t i = 0; i < header->program_count; i++ )
		if ( programs [ i ].type == ELF_PT_LOAD )
			stock::bytes_copy ( reinterpret_cast < void* > ( module->bias + programs [ i ].address ), bytes.data ( ) + programs [ i ].offset, static_cast < int64_t > ( programs [ i ].file_size ) );

	if ( !elf_mapped_symbols ( module->bias, module->dynamic, table ) || !elf_module_relocate ( *module, table, why ) ) {

		if ( why.empty ( ) )
			why = stock::text ( "the library has no symbol table" );

		elf_module_let_go ( *module );
		linux_call ( LINUX_CALL_MUNMAP, base, size );
		stock::destruct ( module );
		stock::release ( module );

		return nullptr;

	}

	uintptr_t covered = 0;
	int32_t covered_protection = 0;

	for ( uint32_t i = 0; i < header->program_count; i++ ) {

		if ( programs [ i ].type != ELF_PT_LOAD )
			continue;

		uintptr_t first = ( module->bias + programs [ i ].address ) & ~static_cast < uintptr_t > ( ELF_MODULE_PAGE - 1 );
		uintptr_t last = ( module->bias + programs [ i ].address + programs [ i ].memory_size + ELF_MODULE_PAGE - 1 ) & ~static_cast < uintptr_t > ( ELF_MODULE_PAGE - 1 );
		int32_t protection = elf_protection ( programs [ i ].flags );

		linux_call ( LINUX_CALL_MPROTECT, first, last - first, protection );

		if ( first < covered )
			linux_call ( LINUX_CALL_MPROTECT, first, ELF_MODULE_PAGE, protection | covered_protection );

		covered = last;
		covered_protection = protection;

	}

	{

		stock::spin_hold hold ( elf_modules_now.lock );

		module->next = elf_modules_now.first;
		elf_modules_now.first = module;

	}

	elf_module_calls ( *module, ELF_DT_INIT_ARRAY, ELF_DT_INIT_ARRAYSZ, ELF_DT_INIT, false );

	return module;

}

void os::elf_module_close ( elf_module* module ) {

	if ( !module )
		return;

	{

		stock::spin_hold hold ( elf_modules_now.lock );
		elf_module** link = &elf_modules_now.first;

		if ( --module->users > 0 )
			return;

		while ( *link && *link != module )
			link = &( *link )->next;

		if ( *link )
			*link = module->next;

	}

	elf_module_calls ( *module, ELF_DT_FINI_ARRAY, ELF_DT_FINI_ARRAYSZ, ELF_DT_FINI, true );
	linux_call ( LINUX_CALL_MUNMAP, module->base, module->size );
	elf_module_let_go ( *module );
	stock::destruct ( module );
	stock::release ( module );

}

void os::elf_module_let_go ( elf_module& module ) {

	for ( int32_t i = module.needs.count ( ) - 1; i >= 0; i-- )
		elf_module_close ( module.needs [ i ] );

	module.needs.clear ( );

}

os::elf_module* os::elf_module_share ( const stock::text& path ) {

	stock::spin_hold hold ( elf_modules_now.lock );

	for ( elf_module* each = elf_modules_now.first; each; each = each->next ) {

		if ( each->path != path )
			continue;

		each->users++;

		return each;

	}

	return nullptr;

}

bool os::elf_module_need ( elf_module& module, const char* name, stock::text& why ) {

	stock::text beside = stock::path_join ( stock::path_parent ( module.path ), stock::text ( name ) );
	elf_module* found = elf_module_share ( beside );

	if ( !found && file_exists ( beside ) ) {

		found = elf_module_open ( beside.get ( ), why );

		if ( !found ) {

			why = stock::writer ( ).add ( name ).add ( ": " ).add ( why ).take ( );

			return false;

		}

	}

	if ( found ) {

		module.needs.push ( found );

		return true;

	}

	if ( elf_loaded_find ( name ) ) {

		module.hosted = true;

		return true;

	}

	why = stock::writer ( ).add ( "the library needs " ).add ( name ).add ( ", which is not beside it" ).take ( );

	return false;

}

void* os::elf_module_outside ( const elf_module& module, const char* name ) {

	elf_symbols table;

	for ( const elf_module* each : module.needs ) {

		void* found = elf_mapped_symbols ( each->bias, each->dynamic, table ) ? elf_symbol_address ( table, name ) : nullptr;

		if ( found )
			return found;

	}

	for ( const elf_link_map* each = module.hosted ? elf_loaded_list ( ) : nullptr; each; each = each->next ) {

		void* found = elf_mapped_symbols ( each->base, each->dynamic, table ) ? elf_symbol_address ( table, name ) : nullptr;

		if ( found )
			return found;

	}

	return nullptr;

}

os::elf_link_map* os::elf_loaded_find ( const char* name ) {

	for ( elf_link_map* each = elf_loaded_list ( ); each; each = each->next ) {

		const char* path = each->name;
		const char* last = path;

		if ( !path || !path [ 0 ] )
			continue;

		for ( const char* at = path; *at; at++ )
			if ( *at == '/' )
				last = at + 1;

		if ( elf_name_same ( last, name ) || elf_name_same ( path, name ) )
			return each;

	}

	return nullptr;

}

bool os::elf_module_known ( const void* handle ) {

	stock::spin_hold hold ( elf_modules_now.lock );

	for ( const elf_module* each = elf_modules_now.first; each; each = each->next )
		if ( each == handle )
			return true;

	return false;

}

bool os::elf_module_relocate ( elf_module& module, const elf_symbols& table, stock::text& why ) {

	uint64_t places [ 2 ] = { };
	uint64_t sizes [ 2 ] = { };

	for ( const elf_dynamic* each = module.dynamic; each->tag != ELF_DT_NULL; each++ ) {

		if ( each->tag == ELF_DT_NEEDED && !elf_module_need ( module, table.names + each->value, why ) )
			return false;

		if ( each->tag == ELF_DT_RELA )
			places [ 0 ] = each->value;
		else if ( each->tag == ELF_DT_RELASZ )
			sizes [ 0 ] = each->value;
		else if ( each->tag == ELF_DT_JMPREL )
			places [ 1 ] = each->value;
		else if ( each->tag == ELF_DT_PLTRELSZ )
			sizes [ 1 ] = each->value;

	}

	for ( int32_t part = 0; part < 2; part++ ) {

		const elf_relocation* list = reinterpret_cast < const elf_relocation* > ( module.bias + places [ part ] );
		uint64_t count = places [ part ] ? sizes [ part ] / sizeof ( elf_relocation ) : 0;

		for ( uint64_t i = 0; i < count; i++ ) {

			const elf_relocation& one = list [ i ];
			uint32_t kind = static_cast < uint32_t > ( one.info & 0xFFFFFFFFu );
			uint32_t index = static_cast < uint32_t > ( one.info >> 32 );
			uint64_t* place = reinterpret_cast < uint64_t* > ( module.bias + one.offset );
			uint64_t symbol = 0;

			if ( index != 0 ) {

				const elf_symbol& found = table.symbols [ index ];

				if ( found.section != ELF_SHN_UNDEF ) {

					symbol = module.bias + found.value;

				} else {

					symbol = reinterpret_cast < uint64_t > ( elf_module_outside ( module, table.names + found.name ) );

					if ( symbol == 0 && ( found.info >> 4 ) != ELF_STB_WEAK ) {

						why = stock::writer ( ).add ( "the library needs " ).add ( table.names + found.name ).add ( ", which neither it nor the libraries it names hold" ).take ( );

						return false;

					}

				}

			}

			if ( kind == ELF_R_NONE )
				continue;

			if ( kind == ELF_R_64 )
				*place = symbol + static_cast < uint64_t > ( one.addend );
			else if ( kind == ELF_R_GLOB_DAT || kind == ELF_R_JUMP_SLOT )
				*place = symbol;
			else if ( kind == ELF_R_RELATIVE )
				*place = module.bias + static_cast < uint64_t > ( one.addend );
			else if ( kind == ELF_R_IRELATIVE )
				*place = reinterpret_cast < uint64_t ( * ) ( ) > ( module.bias + static_cast < uint64_t > ( one.addend ) ) ( );
			else {

				why = stock::writer ( ).add ( "the library uses relocation type " ).number ( kind ).add ( ", which Lathe's loader does not apply" ).take ( );

				return false;

			}

		}

	}

	return true;

}

void os::elf_module_calls ( const elf_module& module, int64_t list_tag, int64_t size_tag, int64_t single_tag, bool backward ) {

	uint64_t list = 0;
	uint64_t size = 0;
	uint64_t single = 0;

	for ( const elf_dynamic* each = module.dynamic; each->tag != ELF_DT_NULL; each++ ) {

		if ( each->tag == list_tag )
			list = each->value;
		else if ( each->tag == size_tag )
			size = each->value;
		else if ( each->tag == single_tag )
			single = each->value;

	}

	const uint64_t* calls = reinterpret_cast < const uint64_t* > ( module.bias + list );
	int64_t count = list ? static_cast < int64_t > ( size / sizeof ( uint64_t ) ) : 0;

	if ( single && !backward )
		reinterpret_cast < void ( * ) ( ) > ( module.bias + single ) ( );

	for ( int64_t i = 0; i < count; i++ ) {

		uint64_t target = calls [ backward ? count - 1 - i : i ];

		if ( target && target != ~0ull )
			reinterpret_cast < void ( * ) ( ) > ( target ) ( );

	}

	if ( single && backward )
		reinterpret_cast < void ( * ) ( ) > ( module.bias + single ) ( );

}

int32_t os::elf_protection ( uint32_t flags ) {

	return ( flags & ELF_PF_R ? LINUX_PROT_READ : 0 ) | ( flags & ELF_PF_W ? LINUX_PROT_WRITE : 0 ) | ( flags & ELF_PF_X ? LINUX_PROT_EXEC : 0 );

}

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