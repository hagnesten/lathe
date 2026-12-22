#include "tests/global_tests/global_tests.h"
#include "tests/conformance_tests/conformance_tests.h"
#include "code/compile/link/system/system.h"

void tests::globals_start_before_main_and_end_after_it ( check& report ) {

	int32_t result = 0;

	if ( !conform_program ( R"(
		#ifdef _WIN32
		extern "C" __declspec ( dllimport ) void ExitProcess ( unsigned int );
		#else
		void ExitProcess ( unsigned int code ) { __asm__ volatile ( "syscall" : : "a" ( 231L ), "D" ( static_cast < long > ( code ) ) : "rcx", "r11", "memory" ); }
		#endif
		int steps = 0;
		int seen [ 40 ];
		void note ( int value ) { seen [ steps++ ] = value; }
		struct judge {
			~judge ( ) {
				const int starts [ 5 ] = { 1, 2, 3, 4, 14 };
				const int ends [ 3 ] = { 13, 12, 11 };
				int bad = steps == 40 ? 0 : 1;
				for ( int i = 0; i < 5; i++ ) bad += seen [ i ] != starts [ i ];
				for ( int i = 0; i < 3; i++ ) bad += seen [ 37 + i ] != ends [ i ];
				for ( int i = 5; i < 37; i++ ) bad += seen [ i ] != 20;
				ExitProcess ( bad == 0 ? 70 : 80 + bad );
			}
		};
		struct piece { int id; piece ( int given ) : id ( given ) { note ( id ); } ~piece ( ) { note ( 10 + id ); } };
		struct many { ~many ( ) { note ( 20 ); } };
		judge judged;
		int seed ( ) { return 41; }
		int answer = seed ( ) + 1;
		piece first ( 1 );
		inline piece second { 2 };
		template < class type > struct keeper { static piece kept; };
		template < class type > piece keeper < type >::kept ( 3 );
		template struct keeper < int >;
		int& alias = *&answer;
		many crowd [ 32 ];
		int main ( ) {
			static piece local ( 4 );
			return steps == 4 && alias == 42 && second.id == 2 ? 0 : 1;
		}
	)", result, report ) )
		return;

	report.same ( result, 70, "[basic.start.dynamic] globals start in order before main and end in reverse after it" );

}

void tests::programs_use_the_c_runtime ( check& report ) {

	stock::text tools;
	int32_t result = 0;

	if ( !code::system_windows_tools ( tools ) ) {

		report.skip ( "the C runtime of Visual Studio is not installed" );

		return;

	}

	if ( !conform_program ( R"(
		#pragma comment ( lib, "libcmt" )
		extern "C" int snprintf ( char*, unsigned long long, const char*, ... );
		extern "C" void _exit ( int );
		int started = 0;
		char text [ 32 ];
		struct last { last ( ) { started = 5; } ~last ( ) { _exit ( text [ 0 ] == '4' && text [ 3 ] == '5' ? 60 + started : 1 ); } };
		last one;
		int main ( ) { return snprintf ( text, sizeof ( text ), "%d %.1f", 42, 5.25 ) == 6 ? 2 : 3; }
	)", result, report ) )
		return;

	report.same ( result, 65, "the runtime starts first, runs the globals, formats and ends them" );

}

void tests::libraries_start_their_globals ( check& report ) {

	conform_library made;

	if ( conform_dll ( R"(
		int seed ( ) { return 41; }
		int held = seed ( ) + 1;
		int* watched = nullptr;
		struct last { ~last ( ) { if ( watched ) *watched = 7; } };
		last one;
		extern "C" int DllMain ( void*, unsigned int reason, void* ) { if ( reason == 1 ) held *= 2; return 1; }
		extern "C" __declspec ( dllexport ) int lathe_watch ( int* given ) { watched = given; return held; }
	)", made, report ) ) {

		using watch = int32_t ( * ) ( int32_t* );

		int32_t ended = 0;
		watch call = reinterpret_cast < watch > ( conform_dll_find ( made, "lathe_watch" ) );

		if ( report.expect ( call != nullptr, "the export is found" ) )
			report.same ( call ( &ended ), 84, "the globals start before DllMain" );

		conform_dll_release ( made );
		report.same ( ended, 7, "unloading the library ends them" );

		return;

	}

	conform_dll_release ( made );

}

void tests::globals_that_must_be_constant_are_refused ( check& report ) {

	conform_refused ( "int seed ( );\nconstinit int held = seed ( );\n", "a global needs a constant initializer", 2, 15, report );

}

void tests::templates_are_instantiated_on_request ( check& report ) {

	int32_t result = 0;

	if ( !conform_program ( R"(
		int made = 0;
		int next ( ) { return ++made; }
		template < class type > struct counted { static int first; static int second; int own ( ) { return first; } };
		template < class type > int counted < type >::first = next ( );
		template < class type > int counted < type >::second = next ( );
		template < class type > type twice ( type given ) { return given * 2; }
		template < class type, class other = type > int sized ( type, other* ) { return sizeof ( type ) + sizeof ( other ); }
		extern template struct counted < char >;
		extern template int twice < int > ( int );
		template struct counted < long long >;
		template int twice < int > ( int );
		template double twice ( double );
		template < > float twice ( float given ) { return given * 3; }
		template < > int sized < int > ( int, int* ) { return 100; }
		int main ( ) {
			counted < int > used;
			if ( made != 3 || used.own ( ) == 0 ) return 1;
			short held = 0;
			return twice ( 2 ) == 4 && twice ( 1.5 ) == 3 && twice ( 2.0f ) == 6 && sized ( 1, &made ) == 100 && sized ( held, &held ) == 4 ? 70 : 2;
		}
	)", result, report ) )
		return;

	report.same ( result, 70, "[temp.explicit] explicit instantiations, and statics of a class template started only where used" );

}

void tests::constructors_are_inherited ( check& report ) {

	language_runs ( R"(
		struct part { int value = 6; part ( ) { } part ( int given ) : value ( given ) { } };
		struct base {
			int a; int b;
			base ( int given ) : base ( given, 2 ) { }
			base ( int x, int y ) : a ( x ), b ( y ) { }
			template < class type > explicit base ( type* given ) : a ( *given ), b ( 9 ) { }
		};
		struct derived : base { using base::base; part held; int own = a + 1; };
		struct deeper : derived { using derived::derived; };
		struct replaced : base { using base::base; replaced ( int given ) : base ( given, 50 ) { } };
		struct shown { int f ( int given ) { return given; } int f ( ) { return 1; } };
		struct hides : shown { using shown::f; int f ( int given ) { return given * 2; } };
		struct plain { int v; plain ( ) : v ( 3 ) { } plain ( int given ) : v ( given ) { } };
		struct keeps : plain { using plain::plain; };
		template < class type > struct wrap : type { using type::type; using up = type; };
		int failed ( ) {
			derived one ( 5 );
			if ( one.a != 5 || one.b != 2 || one.held.value != 6 || one.own != 6 ) return 1;
			deeper two ( 7, 8 );
			if ( two.a != 7 || two.b != 8 || two.held.value != 6 || two.own != 8 ) return 2;
			int source = 30;
			derived three ( &source );
			if ( three.a != 30 || three.b != 9 ) return 3;
			replaced four ( 4 );
			if ( four.b != 50 ) return 4;
			hides over;
			if ( over.f ( 4 ) != 8 || over.f ( ) != 1 ) return 7;
			keeps five;
			keeps six { 12 };
			if ( five.v != 3 || six.v != 12 ) return 5;
			wrap < derived > seven ( 1, 2 );
			return seven.a + seven.b + seven.own == 5 ? 0 : 6;
		}
	)", "[class.inhctor.init] constructors taken from a base with using", report );

}

void tests::using_takes_attributes_and_lists ( check& report ) {

	language_runs ( R"(
		using number [[deprecated]] = int;
		namespace first { inline int one ( ) { return 1; } struct two { int held; }; }
		namespace second { using first::one, first::two; }
		template < class... types > struct joined : types... { using types::call...; };
		struct left { int call ( int ) { return 1; } };
		struct right { int call ( const char* ) { return 2; } };
		int failed ( ) {
			number seen = second::one ( );
			second::two pair { 4 };
			joined < left, right > both;
			return seen == 1 && pair.held == 4 && both.call ( 0 ) == 1 && both.call ( "a" ) == 2 ? 0 : 1;
		}
	)", "[namespace.udecl] several names and packs in one using, attributes on an alias", report );

}

void tests::global_tests ( suite& into ) {

	into.add ( "globals_start_before_main_and_end_after_it", globals_start_before_main_and_end_after_it );
	into.add ( "programs_use_the_c_runtime", programs_use_the_c_runtime );
	into.add ( "libraries_start_their_globals", libraries_start_their_globals );
	into.add ( "globals_that_must_be_constant_are_refused", globals_that_must_be_constant_are_refused );
	into.add ( "templates_are_instantiated_on_request", templates_are_instantiated_on_request );
	into.add ( "constructors_are_inherited", constructors_are_inherited );
	into.add ( "using_takes_attributes_and_lists", using_takes_attributes_and_lists );

}