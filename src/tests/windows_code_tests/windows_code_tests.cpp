#include "tests/windows_code_tests/windows_code_tests.h"
#include "tests/compile_back_tests/compile_back_tests.h"
#include "tests/conformance_tests/conformance_tests.h"
#include "tests/files_tests/files_tests.h"
#include "code/compile/command/command.h"
#include "code/compile/front/translate/translate.h"
#include "code/compile/link/system/system.h"
#include "os/files/files/files.h"
#include "os/process/machine/machine.h"
#include "os/process/spawn/spawn.h"

void tests::windows_uuids_become_shared_constants ( check& report ) {

	if ( os::system_now ( ) != os::system_kind::WINDOWS ) {

		report.skip ( "__uuidof is a word only in code for Windows" );

		return;

	}

	const char* letters =
		"struct _GUID { unsigned int a; unsigned short b, c; unsigned char d [ 8 ]; };\n"
		"struct __declspec ( uuid ( \"12345678-9abc-DEF0-1122-334455667788\" ) ) first { int v; };\n"
		"struct second;\n"
		"struct __declspec ( uuid ( \"{00000000-0000-0000-C000-000000000046}\" ) ) second;\n"
		"template < typename type > struct holder { };\n"
		"template < const _GUID* id > struct keyed { static int seen ( ) { return id->b; } };\n"
		"int byte_of ( int k ) { return reinterpret_cast < const unsigned char* > ( &__uuidof ( first ) ) [ k ]; }\n"
		"int last_of ( int k ) { return __uuidof ( second* ).d [ 7 ] + k; }\n"
		"int same ( int k ) { first one; return ( &__uuidof ( one ) == &__uuidof ( first ) ) + ( &__uuidof ( holder < first > ) == &__uuidof ( first& ) ) + k; }\n"
		"int null ( int k ) { return __uuidof ( 0 ).a == 0 && __uuidof ( nullptr ).d [ 7 ] == 0 ? k : -1; }\n"
		"int argument ( int k ) { return keyed < &__uuidof ( first ) >::seen ( ) + k; }\n";
	const uint8_t wanted [ 16 ] = { 0x78, 0x56, 0x34, 0x12, 0xBC, 0x9A, 0xF0, 0xDE, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88 };
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		int32_t wrong = 0;
		int32_t symbol = code::ir_symbol_find ( program.unit->module, "_GUID_12345678_9abc_def0_1122_334455667788", 42 );

		for ( int32_t i = 0; i < 16; i++ )
			wrong += reinterpret_cast < one_int > ( back_function ( program, "byte_of(int)" ) ) ( i ) != wanted [ i ];

		report.same ( wrong, 0, "the first three parts are numbers, stored low byte first, and the last eight bytes stand in order" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "last_of(int)" ) ) ( 1 ), 0x47, "a uuid may stand in { } and on a declaration without a body, and a pointer has the one of its class" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "same(int)" ) ) ( 5 ), 7, "a value, a reference and a template whose argument has one share its constant" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "null(int)" ) ) ( 3 ), 3, "0 and nullptr give the uuid of zeros" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "argument(int)" ) ) ( 0 ), 0x9ABC, "its address is a template argument" );
		report.expect ( symbol >= 0 && program.unit->module.symbols [ symbol ].shared, "every unit names the constant the same way and the linker keeps one" );

	}

	back_release ( program );

	conform_refused ( "struct _GUID { int a [ 4 ]; };\nstruct plain { };\nconst void* p = &__uuidof ( plain );\n", "plain was not given a uuid by __declspec", 3, 18, report );
	conform_refused ( "struct _GUID { int a [ 4 ]; };\nstruct __declspec ( uuid ( \"1234\" ) ) bad { };\nconst void* p = &__uuidof ( bad );\n", "a uuid is written as 8, 4, 4, 4 and 12 hexadecimal digits with - between them", 2, 28, report );
	conform_refused ( "struct __declspec ( uuid ( \"12345678-9abc-def0-1122-334455667788\" ) ) one { };\nconst void* p = &__uuidof ( one );\n", "__uuidof needs struct _GUID; include <guiddef.h>", 2, 18, report );

}

void tests::windows_short_pointers_take_four_bytes ( check& report ) {

	const char* letters =
		"struct request { short kind; int* __ptr32 data; unsigned char* __ptr32 __uptr bytes; int after; };\n"
		"int sizes ( int k ) { return sizeof ( request ) * 100 + sizeof ( int* __ptr32 ) * 10 + sizeof ( int* __ptr64 ) + k; }\n"
		"long long extended ( long long given ) { request one = { }; one.data = ( int* __ptr32 ) given; return ( long long ) one.data; }\n"
		"long long cleared ( long long given ) { request one = { }; one.bytes = ( unsigned char* __ptr32 __uptr ) given; return ( long long ) one.bytes; }\n"
		"long long moved ( long long given ) { int* __ptr32 at = ( int* __ptr32 ) given; at++; at += 2; --at; return ( long long ) ( at + 1 ); }\n"
		"int named ( int* __ptr32 given ) { return given != nullptr; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );
		using one_wide = int64_t ( * ) ( int64_t );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "sizes(int)" ) ) ( 0 ), 1648, "a class with two short pointers takes 16 bytes; one pointer takes 4, and 8 with __ptr64" );
		report.same ( reinterpret_cast < one_wide > ( back_function ( program, "extended(long long)" ) ) ( 0x1FFFFFFF0ll ), -16ll, "an address read back has its sign spread over the upper half" );
		report.same ( reinterpret_cast < one_wide > ( back_function ( program, "cleared(long long)" ) ) ( 0x1FFFFFFF0ll ), 0xFFFFFFF0ll, "with __uptr the upper half is zero" );
		report.same ( reinterpret_cast < one_wide > ( back_function ( program, "moved(long long)" ) ) ( 0x1000 ), 0x100Cll, "it steps like any pointer" );

		if ( os::system_now ( ) == os::system_kind::WINDOWS )
			report.expect ( code::ir_symbol_find ( program.unit->module, "?named@@YAHPAH@Z", 16 ) >= 0, "its name in the object leaves out the letter of a wide pointer" );

	}

	back_release ( program );

}

void tests::windows_arrays_without_a_size_end_a_class ( check& report ) {

	const char* letters =
		"struct packet { int count; short tag; int items [ ]; };\n"
		"struct none { char kind; double at [ 0 ]; };\n"
		"struct pick { int level; union { int small [ ]; long long large [ ]; }; };\n"
		"int sizes ( int k ) { return sizeof ( packet ) * 10000 + sizeof ( none ) * 100 + sizeof ( pick ) + k; }\n"
		"int sum ( int k ) { int room [ 5 ] = { 2, 0, 30, 4, 500 }; packet* one = reinterpret_cast < packet* > ( room ); int total = k; for ( int i = 0; i < one->count; i++ ) total += one->items [ i ]; return total; }\n"
		"template < int n > char tried ( char ( * ) [ n ] ); template < int n > int tried ( ... );\n"
		"int chosen ( int k ) { return sizeof ( tried < 0 > ( nullptr ) ) * 10 + sizeof ( tried < 3 > ( nullptr ) ) + k; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "sizes(int)" ) ) ( 0 ), 80816, "the array adds its alignment and nothing else; a union of such arrays is as large as its alignment" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "sum(int)" ) ) ( 0 ), 34, "its elements follow the class" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "chosen(int)" ) ) ( 0 ), 41, "in a template's declaration a size of 0 still rules the template out" );

	}

	back_release ( program );

	conform_refused ( "struct a { int n [ ]; int m; };\n", "no field can follow an array without a size", 1, 27, report );

}

void tests::windows_names_decide_what_is_compiled ( check& report ) {

	if ( os::system_now ( ) != os::system_kind::WINDOWS ) {

		report.skip ( "__if_exists is a word only in code for Windows" );

		return;

	}

	const char* letters =
		"struct known { int v; };\n"
		"__if_exists ( known ) { int found = 1; }\n"
		"__if_not_exists ( known ) { this is not compiled }\n"
		"__if_not_exists ( unknown ) { struct unknown { int v = 20; }; }\n"
		"struct holder { __if_exists ( known::v ) { int more = 300; } __if_exists ( known::w ) { int less; } };\n"
		"int counted ( int k ) { __if_exists ( unknown ) { int inside = 4000; } __if_exists ( nothing ) { inside = 0; } return found + unknown ( ).v + holder ( ).more + inside + k; }\n"
		"int touched = 0; int touch ( ) { return ++touched; }\n"
		"int ignored ( int k ) { int none = __noop ( touch ( ), \"text\" ); __noop ( ); return touched * 10 + none + k; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "counted(int)" ) ) ( 0 ), 4321, "__if_exists and __if_not_exists choose at namespace scope, in a class and in a function, and what they hold belongs to the scope around them" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "ignored(int)" ) ) ( 5 ), 5, "__noop checks its arguments, runs none of them and is 0" );

	}

	back_release ( program );

}

void tests::windows_declarations_take_every_form ( check& report ) {

	const char* letters =
		"typedef void nothing;\n"
		"int plain ( nothing ) { return 7; }\n"
		"int freed = 0;\n"
		"struct kept { void* ( operator new ) ( unsigned long long, void* at ) { return at; } void ( operator delete ) ( void* ) { freed++; } int v = 3; };\n"
		"struct base { virtual int one ( ) { return 1; } }; struct middle : base { int one ( ) = 0; }; struct last : middle { int one ( ) override { return 30; } };\n"
		"__interface shape { int area ( ); int sides ( ) ; }; struct square : shape { int area ( ) { return 400; } int sides ( ) { return 4000; } };\n"
		"int through ( shape* given ) { return given->area ( ) + given->sides ( ); }\n"
		"int all ( int k ) { last one; middle& two = one; square three; return plain ( ) + two.one ( ) + through ( &three ) + k; }\n"
		"float dotted ( float x ) { return x * 2.f + 1.e1f + 3.; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );
		using one_float = float ( * ) ( float );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "all(int)" ) ) ( 0 ), 4437, "a parameter list of a name for void is empty, = 0 follows a function that is virtual through its base, and the functions of an __interface are virtual" );
		report.expect ( reinterpret_cast < one_float > ( back_function ( program, "dotted(float)" ) ) ( 1.5f ) == 16.0f, "a number may end with its point" );

	}

	back_release ( program );

	conform_refused ( "__interface shape {\n~shape ( ); };\n", "an __interface holds no static functions, constructors or destructor", 2, 1, report );
	conform_refused ( "struct a { }; struct b : a {\nvoid f ( ) = 0; };\n", "f is marked = 0, but it is not virtual", 2, 6, report );

}

void tests::windows_pragmas_expand_their_macros ( check& report ) {

	const char* letters =
		"#define PACKING 1\n"
		"#define STEM \"lib\" \"part\"\n"
		"#pragma pack ( push, PACKING )\n"
		"struct tight { char a; int b; };\n"
		"#pragma pack ( pop )\n"
		"struct loose { char a; int b; };\n"
		"#pragma comment ( lib, STEM \"s\" )\n"
		"static_assert ( sizeof ( tight ) == 5 && sizeof ( loose ) == 8 );\n";
	code::translation* unit = stock::create < code::translation > ( );
	code::problems problems;
	code::unit_settings settings;

	report.expect ( code::translate_text ( "test.cpp", letters, stock::length ( letters ), settings, *unit, problems ), "#pragma pack takes its number from a macro" );
	report.expect ( stock::text ( unit->source.directives.get ( ), unit->source.directives.size ( ) ) == " /DEFAULTLIB:\"libparts\"", "#pragma comment joins the strings its macros make" );
	stock::destroy ( unit );

}

void tests::operators_take_the_address_of_a_class ( check& report ) {

	const char* letters =
		"struct part { int v; };\n"
		"template < typename type > struct place { type* of; type* operator * ( ) { return of; } };\n"
		"struct owner { part* held; place < part* > operator & ( ) { return { &held }; } };\n"
		"struct plain { int v; };\n"
		"struct wide { int v; operator part ( ) const { return { v * 2 }; } };\n"
		"int taken ( part given ) { return given.v; }\n"
		"int all ( int k ) { part one { k }; owner two { &one }; plain three { 100 }; wide four { 1000 }; return ( **&two )->v + ( &three )->v + taken ( four ); }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "all(int)" ) ) ( 7 ), 2107, "[over.unary] & calls the operator of a class that has one; [class.conv.fct] a class without constructors is passed what a conversion function makes" );

	}

	back_release ( program );

}

void tests::windows_run ( const char* letters, const char* option, uint32_t wanted, const char* clause, check& report ) {

	stock::list < stock::text > folders;
	stock::text folder;

	code::system_include_folders ( folders );

	if ( os::system_now ( ) != os::system_kind::WINDOWS || folders.count ( ) < 2 ) {

		report.skip ( "the headers of Visual Studio and the Windows SDK are not on this computer" );

		return;

	}

	if ( !files_scratch ( report, folder ) )
		return;

	stock::text source = files_in ( folder, "main.cpp" );
	stock::text output = files_in ( folder, "main.exe" );
	stock::list < stock::text > given;
	code::command_options asked;
	stock::writer printed;

	given.push ( source );
	given.push ( stock::text ( option ) );
	given.push ( stock::text ( "-o" ) );
	given.push ( output );

	bool fine = os::file_save ( source, letters, stock::length ( letters ) ) == os::file_error::NONE && code::command_parse ( given, 0, asked, printed ) && code::command_run ( asked, printed ) == 0;

	if ( report.expect ( fine, printed.empty ( ) ? "a program compiles and links with the C runtime no option names" : printed.get ( ) ) ) {

		os::spawn_settings settings;
		os::process run;

		settings.program = output;

		if ( report.expect ( run.start ( settings ) && run.wait ( ), "it starts and ends" ) )
			report.same ( run.exit_code ( ), wanted, clause );

	}

	files_clean ( report, folder );

}

void tests::windows_h_program_runs ( check& report ) {

	const char* letters =
		"#include <windows.h>\n"
		"#include <stdio.h>\n"
		"#include <vector>\n"
		"struct __declspec ( uuid ( \"a1b2c3d4-0001-0002-0003-000000000004\" ) ) counted : IUnknown { virtual int answer ( ) = 0; };\n"
		"struct made : counted {\n"
		"\tlong count = 1;\n"
		"\tSTDMETHODIMP QueryInterface ( REFIID id, void** out ) { *out = id == __uuidof ( counted ) ? this : nullptr; return *out ? S_OK : E_NOINTERFACE; }\n"
		"\tSTDMETHODIMP_ ( ULONG ) AddRef ( ) { return ++count; }\n"
		"\tSTDMETHODIMP_ ( ULONG ) Release ( ) { return --count; }\n"
		"\tint answer ( ) { return 40; }\n"
		"};\n"
		"DWORD WINAPI worker ( LPVOID given ) { InterlockedAdd ( static_cast < volatile LONG* > ( given ), 5 ); return 3; }\n"
		"int main ( ) {\n"
		"\tLONG total = 0;\n"
		"\tstd::vector < HANDLE > threads;\n"
		"\tfor ( int i = 0; i < 4; i++ ) threads.push_back ( CreateThread ( nullptr, 0, worker, &total, 0, nullptr ) );\n"
		"\tfor ( HANDLE one : threads ) { DWORD code = 0; WaitForSingleObject ( one, INFINITE ); GetExitCodeThread ( one, &code ); total += code; CloseHandle ( one ); }\n"
		"\tmade one; IUnknown* first = &one; counted* second = nullptr; void* third = nullptr;\n"
		"\tif ( FAILED ( first->QueryInterface ( IID_PPV_ARGS ( &second ) ) ) || first->QueryInterface ( IID_IDispatch, &third ) != E_NOINTERFACE ) return 1;\n"
		"\tLARGE_INTEGER wide; wide.QuadPart = 0x700000002; char text [ 8 ]; sprintf_s ( text, \"%d\", 1 );\n"
		"\treturn total + second->answer ( ) + wide.HighPart + ( text [ 0 ] - '0' );\n"
		"}\n";
	windows_run ( letters, "-fexceptions", 80, "four threads, a COM class, LARGE_INTEGER and sprintf_s: 20 + 12 + 40 + 7 + 1", report );

}

void tests::windows_longjmp_lands_where_setjmp_was ( check& report ) {

	const char* letters =
		"#include <setjmp.h>\n"
		"jmp_buf place; int seen;\n"
		"void leaps ( int n ) { char room [ 200 ]; room [ n ] = 1; if ( n == 0 ) longjmp ( place, 5 ); leaps ( n - 1 ); seen += room [ n ]; }\n"
		"void guarded ( ) { __try { leaps ( 3 ); } __finally { seen += 10; } }\n"
		"int lands ( int a, int b ) {\n"
		"\tint kept = a * b, only = a + b;\n"
		"\tint back = setjmp ( place );\n"
		"\tif ( back == 0 ) { int rows [ 8 ]; for ( int i = 0; i < 8; i++ ) rows [ i ] = i * a; guarded ( ); return rows [ b ]; }\n"
		"\treturn kept * 10 + only + back;\n"
		"}\n"
		"int again ( ) { volatile int tries = 0; int back = setjmp ( place ); tries = tries + 1; if ( back < 3 ) longjmp ( place, back + 1 ); return tries; }\n"
		"int main ( ) { int first = lands ( 3, 4 ); return first + seen + again ( ); }\n";
	const char* clause = "120 + 7 + 5 where setjmp was called, 10 from the __finally in between, and four rounds";

	windows_run ( letters, "-O0", 146, clause, report );
	windows_run ( letters, "-O2", 146, clause, report );

}

void tests::windows_code_tests ( suite& into ) {

	into.add ( "windows_uuids_become_shared_constants", windows_uuids_become_shared_constants );
	into.add ( "windows_short_pointers_take_four_bytes", windows_short_pointers_take_four_bytes );
	into.add ( "windows_arrays_without_a_size_end_a_class", windows_arrays_without_a_size_end_a_class );
	into.add ( "windows_names_decide_what_is_compiled", windows_names_decide_what_is_compiled );
	into.add ( "windows_declarations_take_every_form", windows_declarations_take_every_form );
	into.add ( "windows_pragmas_expand_their_macros", windows_pragmas_expand_their_macros );
	into.add ( "operators_take_the_address_of_a_class", operators_take_the_address_of_a_class );
	into.add ( "windows_h_program_runs", windows_h_program_runs );
	into.add ( "windows_longjmp_lands_where_setjmp_was", windows_longjmp_lands_where_setjmp_was );

}