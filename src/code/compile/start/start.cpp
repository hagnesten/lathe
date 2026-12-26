#include "code/compile/start/start.h"
#include "code/compile/units/units.h"

constinit const char* const code::start_imports [ START_IMPORTS ] = { "ExitProcess", "GetProcessHeap", "HeapAlloc", "Sleep" };

constinit const char* const code::start_windows = R"(
extern "C" {
__declspec ( dllimport ) void ExitProcess ( unsigned int );
__declspec ( dllimport ) void* GetProcessHeap ( );
__declspec ( dllimport ) void* HeapAlloc ( void*, unsigned int, unsigned long long );
__declspec ( dllimport ) void Sleep ( unsigned int );
}
static void leave ( int result ) { ExitProcess ( static_cast < unsigned int > ( result ) ); }
static void* zeroed ( unsigned long long size ) { return HeapAlloc ( GetProcessHeap ( ), 8, size ); }
static void rest ( ) { Sleep ( 0 ); }
)";

constinit const char* const code::start_linux = R"(
static long call ( long number, long a, long b, long c, long d, long e ) {
	long result;
	__asm__ volatile (
		"mov %5, %%r10\n"
		"mov %6, %%r8\n"
		"xor %%r9d, %%r9d\n"
		"syscall\n"
		: "=a" ( result )
		: "a" ( number ), "D" ( a ), "S" ( b ), "d" ( c ), "r" ( d ), "r" ( e )
		: "rcx", "r8", "r9", "r10", "r11", "memory" );
	return result;
}
static void leave ( int result ) { call ( 231, result, 0, 0, 0, 0 ); }
static void* zeroed ( unsigned long size ) {
	long made = call ( 9, 0, static_cast < long > ( size ), 3, 34, -1 );
	return made < 0 ? nullptr : reinterpret_cast < void* > ( made );
}
static void rest ( ) { call ( 24, 0, 0, 0, 0, 0 ); }
)";

constinit const char* const code::start_linux_arm = R"(
static long call ( long number, long a, long b, long c, long d, long e ) {
	register long x8 __asm__ ( "x8" ) = number;
	register long x0 __asm__ ( "x0" ) = a;
	register long x1 __asm__ ( "x1" ) = b;
	register long x2 __asm__ ( "x2" ) = c;
	register long x3 __asm__ ( "x3" ) = d;
	register long x4 __asm__ ( "x4" ) = e;
	register long x5 __asm__ ( "x5" ) = 0;
	__asm__ volatile ( "svc #0" : "+r" ( x0 ) : "r" ( x8 ), "r" ( x1 ), "r" ( x2 ), "r" ( x3 ), "r" ( x4 ), "r" ( x5 ) : "memory", "cc" );
	return x0;
}
static void leave ( int result ) { call ( 94, result, 0, 0, 0, 0 ); }
static void* zeroed ( unsigned long size ) {
	long made = call ( 222, 0, static_cast < long > ( size ), 3, 34, -1 );
	return made < 0 ? nullptr : reinterpret_cast < void* > ( made );
}
static void rest ( ) { call ( 124, 0, 0, 0, 0, 0 ); }
)";

constinit const char* const code::start_shared = R"(
typedef void ( *action ) ( );
struct action_block { action_block* before; int count; action actions [ 30 ]; };
static action_block first_block;
static action_block* last_block = &first_block;
static int adding;
__declspec ( allocate ( ".CRT$XCA" ) ) static const action first_starter = nullptr;
__declspec ( allocate ( ".CRT$XCZ" ) ) static const action last_starter = nullptr;
extern "C" int atexit ( action given ) {
	while ( __atomic_exchange_n ( &adding, 1, 2 ) )
		rest ( );
	action_block* block = last_block;
	if ( block->count == 30 ) {
		block = static_cast < action_block* > ( zeroed ( sizeof ( action_block ) ) );
		if ( block ) {
			block->before = last_block;
			last_block = block;
		}
	}
	if ( block )
		block->actions [ block->count++ ] = given;
	__atomic_store_n ( &adding, 0, 3 );
	return block ? 0 : 1;
}
static void start_globals ( ) {
	for ( const action* one = &first_starter + 1; one < &last_starter; one++ )
		if ( *one )
			( *one ) ( );
}
static void end_globals ( ) {
	while ( last_block->count > 0 || last_block->before ) {
		if ( last_block->count == 0 )
			last_block = last_block->before;
		else
			last_block->actions [ --last_block->count ] ( );
	}
}
)";

constinit const char* const code::start_program = R"(
extern "C" int main ( int, char** );
extern "C" void lathe_start ( ) {
	start_globals ( );
	int result = main ( 0, nullptr );
	end_globals ( );
	leave ( result );
}
)";

constinit const char* const code::start_linux_program = R"(
extern "C" int main ( int, char**, char** );
extern "C" void lathe_run ( long* given ) {
	int count = static_cast < int > ( *given );
	char** words = reinterpret_cast < char** > ( given + 1 );
	start_globals ( );
	int result = main ( count, words, words + count + 1 );
	end_globals ( );
	leave ( result );
}
extern "C" __attribute__ ( ( naked ) ) void lathe_start ( ) {
#ifdef __aarch64__
	__asm__ (
		"mov x29, #0\n"
		"mov x30, #0\n"
		"mov x0, sp\n"
		"bl lathe_run\n"
		"brk #1\n"
	);
#else
	__asm__ (
		"xor %ebp, %ebp\n"
		"mov %rsp, %rdi\n"
		"and $-16, %rsp\n"
		"call lathe_run\n"
		"ud2\n"
	);
#endif
}
)";

constinit const char* const code::start_linux_through = R"(
typedef void ( *action ) ( );
extern "C" {
int main ( int, char**, char** );
int __libc_start_main ( int ( * ) ( int, char**, char** ), int, char**, action, action, action, void* );
[[noreturn]] void abort ( );
void* __dso_handle = nullptr;
}
__declspec ( allocate ( ".CRT$XCA" ) ) static const action first_starter = nullptr;
__declspec ( allocate ( ".CRT$XCZ" ) ) static const action last_starter = nullptr;
static void start_globals ( ) {
	for ( const action* one = &first_starter + 1; one < &last_starter; one++ )
		if ( *one )
			( *one ) ( );
}
extern "C" void lathe_run ( long* given, action ending ) {
	__libc_start_main ( main, static_cast < int > ( *given ), reinterpret_cast < char** > ( given + 1 ), start_globals, nullptr, ending, given );
	abort ( );
}
extern "C" __attribute__ ( ( naked ) ) void lathe_start ( ) {
	__asm__ (
		"mov x29, #0\n"
		"mov x30, #0\n"
		"mov x1, x0\n"
		"mov x0, sp\n"
		"bl lathe_run\n"
		"brk #1\n"
	);
}
)";

constinit const char* const code::start_library = R"(
#pragma comment ( linker, "/ALTERNATENAME:DllMain=lathe_no_main" )
extern "C" int DllMain ( void*, unsigned int, void* );
extern "C" int lathe_no_main ( void*, unsigned int, void* ) { return 1; }
extern "C" int lathe_start ( void* library, unsigned int reason, void* reserved ) {
	if ( reason == 1 )
		start_globals ( );
	int result = DllMain ( library, reason, reserved );
	if ( reason == 0 || ( reason == 1 && result == 0 ) )
		end_globals ( );
	return result;
}
)";

constinit const char* const code::start_linux_library = R"(
extern "C" void lathe_start ( ) { start_globals ( ); }
extern "C" void lathe_end ( ) { end_globals ( ); }
)";

bool code::start_make ( link_options& options, coff_object& out, problems& report ) {

	bool linux = options.system == os::system_kind::LINUX;
	bool library = options.kind == link_kind::DLL;
	unit_settings settings;
	stock::writer letters;

	for ( int32_t i = 0; i < START_IMPORTS && !linux; i++ ) {

		link_known_import& made = options.known.emplace ( );

		made.dll = stock::text ( START_DLL );
		made.name = stock::text ( start_imports [ i ] );

	}
	settings.system = options.system;
	settings.processor = options.processor;
	options.start_name = stock::text ( START_SYMBOL );
	options.start = &out;
	letters.add ( !linux ? start_windows : options.processor == os::processor_kind::ARM64 ? start_linux_arm : start_linux ).add ( start_shared );

	if ( linux )
		letters.add ( library ? start_linux_library : start_linux_program );
	else
		letters.add ( library ? start_library : start_program );

	if ( linux && library )
		options.end_name = stock::text ( START_END_SYMBOL );

	return units_compile_text ( "<start>", letters.get ( ), letters.size ( ), settings, out, report );

}

bool code::start_make_through ( link_options& options, coff_object& out, problems& report ) {

	unit_settings settings;

	if ( options.system != os::system_kind::LINUX || options.processor != os::processor_kind::ARM64 || options.kind == link_kind::DLL )
		return true;

	settings.system = options.system;
	settings.processor = options.processor;
	options.system_start = &out;

	return units_compile_text ( "<start>", start_linux_through, stock::length ( start_linux_through ), settings, out, report );

}