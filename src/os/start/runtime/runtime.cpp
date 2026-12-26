#include "os/start/runtime/runtime.h"
#include "os/linux/kernel/kernel.h"
#include "os/linux/elf/elf.h"
#include "os/linux/threads/threads.h"
#include "os/process/environment/environment.h"
#include "os/process/library/library.h"

#if defined ( _WIN32 )

int _fltused = 0;

__attribute__ ( ( naked ) ) void __chkstk ( ) {

#if defined ( __aarch64__ )

	__asm__ (
		"lsl x16, x15, #4\n"
		"mov x17, sp\n"
		"1:\n"
		"sub x17, x17, #4096\n"
		"subs x16, x16, #4096\n"
		"ldr xzr, [x17]\n"
		"b.gt 1b\n"
		"ret\n"
	);

#else

	__asm__ (
		"push %rcx\n"
		"push %rax\n"
		"cmp $0x1000, %rax\n"
		"lea 24(%rsp), %rcx\n"
		"jb 2f\n"
		"1:\n"
		"sub $0x1000, %rcx\n"
		"testq %rcx, (%rcx)\n"
		"sub $0x1000, %rax\n"
		"cmp $0x1000, %rax\n"
		"ja 1b\n"
		"2:\n"
		"sub %rax, %rcx\n"
		"testq %rcx, (%rcx)\n"
		"pop %rax\n"
		"pop %rcx\n"
		"ret\n"
	);

#endif

}

#elif defined ( __linux__ )

constinit os::linux_process os::linux_process_now;

__attribute__ ( ( naked ) ) void _start ( ) {

#if defined ( __aarch64__ )

	__asm__ (
		"mov x29, xzr\n"
		"mov x30, xzr\n"
		"mov x0, sp\n"
		"bl linux_start\n"
		"brk #1\n"
	);

#else

	__asm__ (
		"xor %ebp, %ebp\n"
		"mov %rsp, %rdi\n"
		"and $-16, %rsp\n"
		"call linux_start\n"
		"ud2\n"
	);

#endif

}

void linux_start ( uint64_t* stack ) {

	os::linux_process& now = os::linux_process_now;

	now.argument_count = static_cast < int64_t > ( stack [ 0 ] );
	now.arguments = reinterpret_cast < char** > ( stack + 1 );
	now.environment = now.arguments + now.argument_count + 1;

	char** after = now.environment;
	uintptr_t highest = reinterpret_cast < uintptr_t > ( stack );

	while ( *after )
		after++;

	now.auxiliary = reinterpret_cast < uint64_t* > ( after + 1 );

	for ( char** each = now.arguments; each < after; each++ ) {

		if ( !*each )
			continue;

		const char* end = *each;

		while ( *end )
			end++;

		if ( reinterpret_cast < uintptr_t > ( end ) > highest )
			highest = reinterpret_cast < uintptr_t > ( end );

	}

	uint64_t page = os::linux_auxiliary ( LINUX_AT_PAGESZ );
	os::linux_limit stack_limit;

	now.page_size = page >= 4096 ? static_cast < int64_t > ( page ) : 4096;
	now.program_headers = reinterpret_cast < const uint8_t* > ( os::linux_auxiliary ( LINUX_AT_PHDR ) );
	now.program_header_count = static_cast < int64_t > ( os::linux_auxiliary ( LINUX_AT_PHNUM ) );
	now.program_header_size = static_cast < int64_t > ( os::linux_auxiliary ( LINUX_AT_PHENT ) );
	now.vdso = reinterpret_cast < const uint8_t* > ( os::linux_auxiliary ( LINUX_AT_SYSINFO_EHDR ) );
	now.stack_top = reinterpret_cast < uint8_t* > ( ( highest + static_cast < uintptr_t > ( now.page_size ) ) & ~static_cast < uintptr_t > ( now.page_size - 1 ) );
	now.stack_size = LINUX_THREAD_STACK;

	if ( !os::linux_failed ( os::linux_call ( LINUX_CALL_GETRLIMIT, LINUX_RLIMIT_STACK, &stack_limit ) ) && stack_limit.now >= 65536 && stack_limit.now < 0x100000000ull )
		now.stack_size = static_cast < int64_t > ( stack_limit.now );

	now.hosted = os::linux_auxiliary ( LINUX_AT_BASE ) != 0;

	uintptr_t bias = 0;

	for ( int64_t i = 0; i < now.program_header_count; i++ ) {

		const os::elf_program* each = reinterpret_cast < const os::elf_program* > ( now.program_headers + i * now.program_header_size );

		if ( each->type == ELF_PT_PHDR )
			bias = reinterpret_cast < uintptr_t > ( now.program_headers ) - each->address;

	}

	for ( int64_t i = 0; i < now.program_header_count; i++ ) {

		const os::elf_program* each = reinterpret_cast < const os::elf_program* > ( now.program_headers + i * now.program_header_size );

		if ( each->type == ELF_PT_DYNAMIC )
			now.dynamic = reinterpret_cast < const uint64_t* > ( bias + each->address );

	}

	os::linux_tls_find ( );

	if ( !now.hosted && !os::linux_tls_begin ( ) )
		os::linux_call ( LINUX_CALL_EXIT_GROUP, 127 );

	if ( now.hosted )
		os::linux_preload ( );

	os::linux_signals_begin ( );
	os::linux_vdso_begin ( );
	start ( );
	os::linux_call ( LINUX_CALL_EXIT_GROUP, 0 );

}

void os::linux_preload ( ) {

	const char* wanted = "libvulkan.so.1";
	linux_process& now = linux_process_now;
	const char* earlier = nullptr;
	int64_t count = 0;

	for ( char** each = now.environment; each && *each; each++ ) {

		count++;

		if ( linux_environment_match ( *each, LINUX_PRELOADED, linux_text_length ( LINUX_PRELOADED ) ) )
			earlier = *each + linux_text_length ( LINUX_PRELOADED ) + 1;

	}

	if ( earlier ) {

		environment_set ( LINUX_PRELOAD, earlier [ 0 ] ? earlier : nullptr );
		environment_set ( LINUX_PRELOADED, nullptr );

		return;

	}

	if ( library_open ( wanted ) || !linux_library_exists ( wanted ) )
		return;

	int64_t room = ( count + 3 ) * static_cast < int64_t > ( sizeof ( char* ) ) + 2 * LINUX_PATH_ROOM;
	char** made = static_cast < char** > ( linux_map ( nullptr, room, LINUX_PROT_READ | LINUX_PROT_WRITE, LINUX_MAP_PRIVATE | LINUX_MAP_ANONYMOUS, -1, 0 ) );

	if ( !made )
		return;

	char* preload = reinterpret_cast < char* > ( made + count + 3 );
	char* marker = preload + LINUX_PATH_ROOM;
	const char* before = "";
	int64_t used = 0;

	for ( char** each = now.environment; each && *each; each++ )
		if ( linux_environment_match ( *each, LINUX_PRELOAD, linux_text_length ( LINUX_PRELOAD ) ) )
			before = *each + linux_text_length ( LINUX_PRELOAD ) + 1;
		else
			made [ used++ ] = *each;

	auto join = [ ] ( char* into, const char* a, const char* b, const char* c ) {

		int64_t at = 0;
		const char* parts [ 3 ] = { a, b, c };

		for ( const char* part : parts )
			for ( int64_t i = 0; part [ i ] && at < LINUX_PATH_ROOM - 1; i++ )
				into [ at++ ] = part [ i ];

		into [ at ] = 0;

	};

	join ( preload, LINUX_PRELOAD "=", wanted, before [ 0 ] ? ":" : "" );
	join ( preload + linux_text_length ( preload ), before, "", "" );
	join ( marker, LINUX_PRELOADED "=", before, "" );
	made [ used++ ] = preload;
	made [ used++ ] = marker;
	made [ used ] = nullptr;
	linux_call ( LINUX_CALL_EXECVE, "/proc/self/exe", now.arguments, made );
	linux_call ( LINUX_CALL_MUNMAP, made, room );

}

bool os::linux_library_exists ( const char* name ) {

#if defined ( __aarch64__ )
	const char* folders [ ] = { "/usr/lib/aarch64-linux-gnu", "/lib/aarch64-linux-gnu", "/usr/lib64", "/lib64", "/usr/local/lib", "/usr/lib", "/lib" };
#else
	const char* folders [ ] = { "/usr/lib/x86_64-linux-gnu", "/lib/x86_64-linux-gnu", "/usr/lib64", "/lib64", "/usr/local/lib", "/usr/lib", "/lib" };
#endif
	char path [ LINUX_PATH_ROOM ];

	for ( const char* folder : folders ) {

		int64_t at = 0;

		for ( int64_t i = 0; folder [ i ] && at < LINUX_PATH_ROOM - 2; i++ )
			path [ at++ ] = folder [ i ];

		path [ at++ ] = '/';

		for ( int64_t i = 0; name [ i ] && at < LINUX_PATH_ROOM - 1; i++ )
			path [ at++ ] = name [ i ];

		path [ at ] = 0;

		if ( linux_call ( LINUX_CALL_FACCESSAT, LINUX_AT_HERE, path, LINUX_R_OK, 0 ) == 0 )
			return true;

	}

	return false;

}

uint64_t os::linux_auxiliary ( uint64_t kind ) {

	for ( const uint64_t* each = linux_process_now.auxiliary; each && each [ 0 ] != LINUX_AT_NULL; each += 2 )
		if ( each [ 0 ] == kind )
			return each [ 1 ];

	return 0;

}

void os::linux_signals_begin ( ) {

	linux_signal_action ignore;

	ignore.handler = LINUX_SIG_IGNORE;
	linux_call ( LINUX_CALL_SIGNAL_ACTION, LINUX_SIGPIPE, &ignore, nullptr, 8 );

}

void os::linux_vdso_begin ( ) {

	elf_symbols table;

	if ( !elf_loaded_symbols ( linux_process_now.vdso, table ) )
		return;

	linux_process_now.clock_read = reinterpret_cast < int32_t ( * ) ( int32_t, linux_time* ) > ( elf_symbol_address ( table, LINUX_VDSO_CLOCK ) );
	linux_process_now.core_read = reinterpret_cast < int32_t ( * ) ( uint32_t*, uint32_t*, void* ) > ( elf_symbol_address ( table, "__vdso_getcpu" ) );

}

#endif