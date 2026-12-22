#include "tests/placement_tests/placement_tests.h"
#include "tests/compile_link_tests/compile_link_tests.h"
#include "tests/conformance_tests/conformance_tests.h"
#include "tests/language_tests/language_tests.h"

void tests::placement_alignment_moves_and_pads_fields ( check& report ) {

	language_runs ( R"(
		#define AT( type, member ) __builtin_offsetof ( type, member )

		struct alignas ( 32 ) wide { int a; char b; };
		struct holder { char x; wide w; char y; };
		struct __declspec ( align ( 64 ) ) line { char c; };
		struct tail { char c; double d; } __attribute__ ( ( aligned ( 32 ) ) );
		struct after : wide { char c; };
		struct mixed { char a; alignas ( 16 ) int b; char c; __declspec ( align ( 8 ) ) char d; char e; alignas ( double ) char f; };
		struct alignas ( 16 ) alignas ( 64 ) twice { char c; };
		union alignas ( 32 ) either { int a; char b [ 3 ]; };
		template < class T, int N > struct alignas ( N ) boxed { T v; };
		template < class T > struct alignas ( T ) like { char v; };
		template < class T > struct alignas ( 64 ) like < T* > { char v; };
		template < > struct alignas ( 32 ) like < char > { char v; };

		static_assert ( sizeof ( wide ) == 32 && alignof ( wide ) == 32 );
		static_assert ( sizeof ( holder ) == 96 && AT ( holder, w ) == 32 && AT ( holder, y ) == 64 );
		static_assert ( sizeof ( line ) == 64 && sizeof ( tail ) == 32 );
		#ifdef _WIN32
		static_assert ( sizeof ( after ) == 32 && AT ( after, c ) == 8 );
		#else
		static_assert ( sizeof ( after ) == 64 && AT ( after, c ) == 32 );
		#endif
		static_assert ( sizeof ( mixed ) == 48 && AT ( mixed, b ) == 16 && AT ( mixed, c ) == 20 && AT ( mixed, d ) == 24 && AT ( mixed, e ) == 25 && AT ( mixed, f ) == 32 );
		static_assert ( alignof ( twice ) == 64 && sizeof ( either ) == 32 );
		static_assert ( sizeof ( boxed < int, 32 > ) == 32 && alignof ( like < double > ) == 8 && alignof ( like < int* > ) == 64 && alignof ( like < char > ) == 32 );
		int failed ( ) { return 0; }
	)", "[dcl.align] alignas, __declspec ( align ) and aligned on classes, fields and templates", report );

}

void tests::placement_pack_limits_fields ( check& report ) {

	language_runs ( R"code(
		#define AT( type, member ) __builtin_offsetof ( type, member )

		struct __attribute__ ( ( packed ) ) tight { char a; int b; double c; short d; };
		struct alignas ( 32 ) wide { int a; };
		#pragma pack ( push, 1 )
		struct one { char a; int b; double c; };
		struct keeps { char a; wide w; char b; };
		struct table { virtual int f ( ) { return 3; } char c; };
		template < class T > struct generic { char a; T b; };
		#pragma pack ( push, name, 2 )
		struct two { char a; int b; double c; };
		#pragma pack ( 4 )
		struct four { char a; double b; char c; };
		#pragma pack ( pop, name )
		struct again { char a; short b; };
		#pragma pack ( pop )
		struct plain { char a; double b; };
		_Pragma ( "pack ( push, 1 )" ) struct text { char a; int b; }; _Pragma ( "pack ( pop )" )
		__pragma ( pack ( push, 2 ) ) struct words { char a; int b; }; __pragma ( pack ( pop ) )
		struct last { char a; int b; };

		static_assert ( sizeof ( tight ) == 15 && alignof ( tight ) == 1 && AT ( tight, c ) == 5 );
		#ifdef _WIN32
		static_assert ( sizeof ( one ) == 13 && sizeof ( keeps ) == 96 && AT ( keeps, w ) == 32 );
		#else
		static_assert ( sizeof ( one ) == 13 && sizeof ( keeps ) == 34 && AT ( keeps, w ) == 1 );
		#endif
		static_assert ( sizeof ( table ) == 9 && alignof ( table ) == 1 && sizeof ( generic < double > ) == 9 );
		static_assert ( sizeof ( two ) == 14 && sizeof ( four ) == 16 && alignof ( four ) == 4 );
		static_assert ( sizeof ( again ) == 3 && sizeof ( plain ) == 16 );
		static_assert ( sizeof ( text ) == 5 && sizeof ( words ) == 6 && sizeof ( last ) == 8 );

		int failed ( ) {
			one here = { 1, 0x01020304, 2.5 };
			unsigned char* bytes = reinterpret_cast < unsigned char* > ( &here );
			table made;

			return bytes [ 1 ] == 4 && bytes [ 4 ] == 1 && here.c == 2.5 && made.f ( ) == 3 ? 0 : 1;
		}
	)code", "packed and #pragma pack, pushed, named, changed and popped, in all three spellings", report );

}

void tests::placement_aligned_variables_start_on_their_boundary ( check& report ) {

	language_runs ( R"(
		typedef unsigned long long u64;

		struct alignas ( 32 ) wide { int a; int b; };
		alignas ( 256 ) int first = 7;
		__declspec ( align ( 512 ) ) static char second;
		int third __attribute__ ( ( aligned ( 1024 ) ) ) = 3;

		int past ( const void* at, u64 size ) { return static_cast < int > ( reinterpret_cast < u64 > ( at ) & ( size - 1 ) ); }

		int nest ( int depth ) {
			char odd [ 3 ] = { 1, 2, 3 };
			alignas ( 64 ) char room [ 40 ];
			wide here = { depth, 2 };
			alignas ( 128 ) static int kept = 5;
			alignas ( 128 ) static int zero;

			room [ 39 ] = odd [ 2 ];

			int bad = past ( room, 64 ) + past ( &here, 32 ) + past ( &kept, 128 ) + past ( &zero, 128 );

			return ( depth == 0 ? 0 : nest ( depth - 1 ) ) + bad + ( here.a == depth && here.b == 2 && room [ 39 ] == 3 ? 0 : 1 );
		}

		int failed ( ) {
			alignas ( 4096 ) char page [ 3 ];

			return past ( &first, 256 ) + past ( &second, 512 ) + past ( &third, 1024 ) + past ( page, 4096 ) + nest ( 9 ) + first - 7;
		}
	)", "aligned globals, static locals and locals, ten frames deep", report );

}

void tests::placement_marks_are_checked ( check& report ) {

	conform_refused ( "alignas ( 3 ) int a;\n", "an alignment must be a power of two, 8192 at most", 1, 11, report );
	conform_refused ( "alignas ( 16384 ) int a;\n", "an alignment must be a power of two, 8192 at most", 1, 11, report );
	conform_refused ( "alignas ( 2 ) int a;\n", "alignas ( 2 ) is less than the 4 this needs", 1, 1, report );
	conform_refused ( "struct alignas ( 4 ) s { double d; };\n", "alignas ( 4 ) is less than the 8 this needs", 1, 8, report );
	conform_refused ( "#pragma pack ( push, 3 )\nint a;\n", "#pragma pack takes 1, 2, 4, 8 or 16", 1, 22, report );
	conform_refused ( "__pragma pack\nint a;\n", "__pragma needs ( words )", 1, 1, report );

}

void tests::placement_sections_and_directives_reach_the_object ( check& report ) {

	code::coff_object made;
	const char* letters =
		"#pragma comment ( lib, \"user32.lib\" )\n"
		"#pragma comment ( linker, \"/include:kept\" )\n"
		"__declspec ( allocate ( \".early\" ) ) int kept = 0x01020304;\n"
		"__attribute__ ( ( section ( \".empty\" ) ) ) int empty;\n"
		"__attribute__ ( ( section ( \".apart\" ) ) ) int f ( ) { return kept; }\n";

	if ( !link_compile ( letters, "unit.cpp", made, report ) )
		return;

	const placed_section wanted [ 3 ] = { { ".early", 4, false }, { ".empty", 0, false }, { ".apart", 0, true } };

	for ( const placed_section& one : wanted ) {

		const code::coff_section* found = nullptr;

		for ( const code::coff_section& section : made.sections )
			if ( section.name == one.name )
				found = &section;

		if ( !report.expect ( found != nullptr, one.name ) )
			continue;

		report.expect ( ( ( found->flags & COFF_CODE ) != 0 ) == one.code, "only the function is in a section of code" );

		if ( !one.code )
			report.expect ( found->bytes.count ( ) == 4 && found->bytes [ 0 ] == one.first, "the variable's four bytes are written, zeros too" );

	}

	for ( const code::coff_section& section : made.sections )
		if ( section.name == ".drectve" )
			report.expect ( stock::text ( reinterpret_cast < const char* > ( section.bytes.data ( ) ), section.bytes.count ( ) ) == " /DEFAULTLIB:\"user32.lib\" /include:kept", "both comments are passed to the linker" );

}

void tests::placement_a_program_can_bring_its_thread_directory ( check& report ) {

	const char* letters = R"(
		extern "C" {
			int _tls_index = 0;
			__declspec ( allocate ( ".tls" ) ) char _tls_start = 0;
			__declspec ( allocate ( ".tls$ZZZ" ) ) char _tls_end = 0;
		}

		struct directory { const void* start; const void* end; int* index; void ( **callbacks ) ( void*, unsigned, void* ); unsigned zeros; unsigned marks; };

		int started = 0;

		void begin ( void*, unsigned reason, void* ) { if ( reason == 1 ) started = 40; }

		void ( *calls [ 2 ] ) ( void*, unsigned, void* ) = { begin, nullptr };

		extern "C" __declspec ( allocate ( ".rdata$T" ) ) extern const directory _tls_used = { &_tls_start, &_tls_end, &_tls_index, calls, 0, 0 };

		thread_local int own = 2;

		int main ( ) { return started + own; }
	)";
	int32_t exit_code = -1;

	if ( link_windows ( report ) && conform_program ( letters, exit_code, report ) )
		report.same ( exit_code, 42, "the callback of the program's own directory ran and its thread variables have their values" );

}

void tests::placement_tests ( suite& into ) {

	into.add ( "placement_alignment_moves_and_pads_fields", placement_alignment_moves_and_pads_fields );
	into.add ( "placement_pack_limits_fields", placement_pack_limits_fields );
	into.add ( "placement_aligned_variables_start_on_their_boundary", placement_aligned_variables_start_on_their_boundary );
	into.add ( "placement_marks_are_checked", placement_marks_are_checked );
	into.add ( "placement_sections_and_directives_reach_the_object", placement_sections_and_directives_reach_the_object );
	into.add ( "placement_a_program_can_bring_its_thread_directory", placement_a_program_can_bring_its_thread_directory );

}