#include "code/compile/start/start.h"
#include "code/compile/units/units.h"

constinit const char* const code::start_imports [ START_IMPORTS ] = { "ExitProcess", "GetProcessHeap", "HeapAlloc", "Sleep" };

constinit const char* const code::start_shared = R"(
typedef void ( *action ) ( );
struct action_block { action_block* before; int count; action actions [ 30 ]; };
extern "C" {
__declspec ( dllimport ) void ExitProcess ( unsigned int );
__declspec ( dllimport ) void* GetProcessHeap ( );
__declspec ( dllimport ) void* HeapAlloc ( void*, unsigned int, unsigned long long );
__declspec ( dllimport ) void Sleep ( unsigned int );
}
static action_block first_block;
static action_block* last_block = &first_block;
static int adding;
__declspec ( allocate ( ".CRT$XCA" ) ) static const action first_starter = nullptr;
__declspec ( allocate ( ".CRT$XCZ" ) ) static const action last_starter = nullptr;
extern "C" int atexit ( action given ) {
	while ( __atomic_exchange_n ( &adding, 1, 2 ) )
		Sleep ( 0 );
	action_block* block = last_block;
	if ( block->count == 30 ) {
		block = static_cast < action_block* > ( HeapAlloc ( GetProcessHeap ( ), 8, sizeof ( action_block ) ) );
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
	ExitProcess ( static_cast < unsigned int > ( result ) );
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

bool code::start_make ( link_options& options, coff_object& out, problems& report ) {

	for ( const char* name : start_imports ) {

		link_known_import& made = options.known.emplace ( );

		made.dll = stock::text ( START_DLL );
		made.name = stock::text ( name );

	}

	options.start_name = stock::text ( START_SYMBOL );
	options.start = &out;

	stock::writer letters;

	letters.add ( start_shared ).add ( options.kind == link_kind::DLL ? start_library : start_program );

	return units_compile_text ( "<start>", letters.get ( ), letters.size ( ), unit_settings ( ), out, report );

}