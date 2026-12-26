#include "os/threading/thread_storage/thread_storage.h"
#include "os/windows/threads/threads.h"
#include "os/linux/threads/threads.h"
#include "os/linux/elf/elf.h"
#include "stock/memory/bytes/bytes.h"

#if defined ( _WIN32 )

#pragma comment ( linker, "/include:_tls_used" )
#pragma section ( ".tls", read, write )
#pragma section ( ".tls$ZZZ", read, write )
#pragma section ( ".rdata$T", read )

uint32_t _tls_index = 0;

__declspec ( allocate ( ".tls" ) ) char _tls_start = 0;

__declspec ( allocate ( ".tls$ZZZ" ) ) char _tls_end = 0;

constinit const os::thread_storage_call os::thread_storage_callbacks [ 2 ] = { os::thread_storage_callback, nullptr };

__declspec ( allocate ( ".rdata$T" ) ) constinit const os::win32_tls_directory _tls_used = { &_tls_start, &_tls_end, &_tls_index, os::thread_storage_callbacks, 0, 0 };

void os::thread_storage_callback ( void* module, uint32_t reason, void* reserved ) {

	if ( reason == WIN32_TLS_THREAD_DETACH )
		thread_storage_ended ( );

}

#elif defined ( __linux__ )

constinit os::linux_tls_facts os::linux_tls_now;

void os::linux_tls_find ( ) {

	const linux_process& now = linux_process_now;
	uintptr_t bias = 0;

	for ( int64_t i = 0; i < now.program_header_count; i++ ) {

		const elf_program* each = reinterpret_cast < const elf_program* > ( now.program_headers + i * now.program_header_size );

		if ( each->type == ELF_PT_PHDR )
			bias = reinterpret_cast < uintptr_t > ( now.program_headers ) - each->address;

	}

	for ( int64_t i = 0; i < now.program_header_count; i++ ) {

		const elf_program* each = reinterpret_cast < const elf_program* > ( now.program_headers + i * now.program_header_size );

		if ( each->type != ELF_PT_TLS )
			continue;

		linux_tls_now.image = reinterpret_cast < const uint8_t* > ( bias + each->address );
		linux_tls_now.image_size = each->file_size;
		linux_tls_now.size = each->memory_size;
		linux_tls_now.align = each->align > 1 ? each->align : 1;

	}

}

#if defined ( __aarch64__ )

int64_t os::linux_tls_above ( ) {

	uint64_t align = linux_tls_now.align;

	return static_cast < int64_t > ( ( ( LINUX_THREAD_HEAD + align - 1 ) & ~( align - 1 ) ) + linux_tls_now.size );

}

int64_t os::linux_tls_room ( ) {

	uint64_t align = linux_tls_now.align > 16 ? linux_tls_now.align : 16;

	return linux_tls_above ( ) + static_cast < int64_t > ( align ) + LINUX_THREAD_BLOCK;

}

uint8_t* os::linux_tls_place ( uint8_t* room ) {

	uint64_t align = linux_tls_now.align > 16 ? linux_tls_now.align : 16;
	uintptr_t pointer = ( reinterpret_cast < uintptr_t > ( room ) + align - 1 ) & ~static_cast < uintptr_t > ( align - 1 );
	uint8_t* first = reinterpret_cast < uint8_t* > ( pointer );
	int64_t above = linux_tls_above ( );

	stock::bytes_zero ( first, above );

	if ( linux_tls_now.image_size > 0 )
		stock::bytes_copy ( first + above - linux_tls_now.size, linux_tls_now.image, static_cast < int64_t > ( linux_tls_now.image_size ) );

	return first;

}

#else

int64_t os::linux_tls_above ( ) {

	return 0;

}

int64_t os::linux_tls_room ( ) {

	uint64_t align = linux_tls_now.align;
	uint64_t block = ( linux_tls_now.size + align - 1 ) & ~( align - 1 );
	uint64_t pointer_align = align > 16 ? align : 16;

	return static_cast < int64_t > ( block + pointer_align + LINUX_THREAD_BLOCK );

}

uint8_t* os::linux_tls_place ( uint8_t* room ) {

	uint64_t align = linux_tls_now.align;
	uint64_t block = ( linux_tls_now.size + align - 1 ) & ~( align - 1 );
	uint64_t pointer_align = align > 16 ? align : 16;
	uintptr_t pointer = ( reinterpret_cast < uintptr_t > ( room ) + block + pointer_align - 1 ) & ~static_cast < uintptr_t > ( pointer_align - 1 );
	uint8_t* first = reinterpret_cast < uint8_t* > ( pointer - block );

	stock::bytes_zero ( first, static_cast < int64_t > ( block ) + LINUX_THREAD_BLOCK );

	if ( linux_tls_now.image_size > 0 )
		stock::bytes_copy ( first, linux_tls_now.image, static_cast < int64_t > ( linux_tls_now.image_size ) );

	*reinterpret_cast < uintptr_t* > ( pointer ) = pointer;

	return reinterpret_cast < uint8_t* > ( pointer );

}

#endif

bool os::linux_tls_begin ( ) {

	uint8_t* room = static_cast < uint8_t* > ( linux_map ( nullptr, linux_tls_room ( ), LINUX_PROT_READ | LINUX_PROT_WRITE, LINUX_MAP_PRIVATE | LINUX_MAP_ANONYMOUS, -1, 0 ) );

	if ( !room )
		return false;

#if defined ( __aarch64__ )

	__asm__ volatile ( "msr tpidr_el0, %0" : : "r" ( linux_tls_place ( room ) ) );

	return true;

#else

	return !linux_failed ( linux_call ( LINUX_CALL_ARCH_PRCTL, LINUX_ARCH_SET_FS, linux_tls_place ( room ) ) );

#endif

}

#endif

constinit thread_local os::thread_block os::thread_block_here;

constinit os::thread_storage_state os::thread_storage_now;

os::thread_block& os::thread_block_now ( ) {

	return thread_block_here;

}

bool os::thread_end_hook_add ( thread_end_hook hook ) {

	stock::spin_hold hold ( thread_storage_now.lock );

	for ( int32_t i = 0; i < thread_storage_now.hook_count; i++ )
		if ( thread_storage_now.hooks [ i ] == hook )
			return true;

	if ( thread_storage_now.hook_count == THREAD_STORAGE_HOOK_MOST )
		return false;

	thread_storage_now.hooks [ thread_storage_now.hook_count++ ] = hook;

	return true;

}

void os::thread_end_hook_remove ( thread_end_hook hook ) {

	stock::spin_hold hold ( thread_storage_now.lock );
	int32_t kept = 0;

	for ( int32_t i = 0; i < thread_storage_now.hook_count; i++ )
		if ( thread_storage_now.hooks [ i ] != hook )
			thread_storage_now.hooks [ kept++ ] = thread_storage_now.hooks [ i ];

	thread_storage_now.hook_count = kept;

}

void os::thread_storage_ended ( ) {

	thread_block& block = thread_block_now ( );
	thread_end_hook hooks [ THREAD_STORAGE_HOOK_MOST ];
	int32_t count = 0;

	if ( block.ending )
		return;

	block.ending = true;
	thread_storage_now.lock.lock ( );
	count = thread_storage_now.hook_count;

	for ( int32_t i = 0; i < count; i++ )
		hooks [ i ] = thread_storage_now.hooks [ i ];

	thread_storage_now.lock.unlock ( );

	for ( int32_t i = count - 1; i >= 0; i-- )
		hooks [ i ] ( block );

}