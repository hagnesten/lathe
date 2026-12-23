#include "tests/c_language_tests/c_language_tests.h"
#include "tests/compile_back_tests/compile_back_tests.h"
#include "tests/exception_tests/exception_tests.h"
#include "tests/files_tests/files_tests.h"
#include "tests/linux_object_tests/linux_object_tests.h"
#include "code/compile/back/generate/generate.h"
#include "code/compile/command/command.h"
#include "code/compile/front/predefined/predefined.h"
#include "code/compile/front/translate/translate.h"
#include "code/compile/link/memory/memory.h"
#include "os/files/files/files.h"

void tests::c_language_runs ( const char* letters, const char* language, const char* what, check& report ) {

	for ( int32_t round = 0; round < 2; round++ ) {

		back_program program;
		code::problems problems;
		code::unit_settings settings;
		stock::writer why;

		settings.system = os::system_now ( );
		settings.language = language;
		settings.optimize = round == 1;
		program.unit = stock::create < code::translation > ( );

		bool fine = code::translate_text ( "test.c", letters, stock::length ( letters ), settings, *program.unit, problems );

		if ( !fine && !problems.items.empty ( ) )
			why.add ( problems.items [ 0 ].message ).add ( " at line " ).number ( problems.items [ 0 ].line ).add ( ":" ).number ( problems.items [ 0 ].column );

		fine = fine && code::generate_unit ( program.unit->module, program.made, why ) && code::memory_load ( program.unit->module, program.made, nullptr, 0, program.image, why );

		if ( report.expect ( fine, stock::writer ( ).add ( what ).add ( ": " ).add ( why.take ( ) ).take ( ).get ( ) ) ) {

			using none = int32_t ( * ) ( );

			report.same ( reinterpret_cast < none > ( back_function ( program, "failed" ) ) ( ), 0, what );

		}

		back_release ( program );

	}

}

void tests::c_language_said ( const char* letters, const char* language, const char* message, int32_t line, int32_t column, bool refused, check& report ) {

	code::translation* unit = stock::create < code::translation > ( );
	code::problems problems;
	code::unit_settings settings;
	stock::writer seen;
	bool found = false;

	settings.language = language;

	bool translated = code::translate_text ( "test.c", letters, stock::length ( letters ), settings, *unit, problems );

	for ( const code::problem& one : problems.items ) {

		seen.add ( one.message ).letter ( ' ' ).number ( one.line ).letter ( ':' ).number ( one.column ).add ( "; " );
		found = found || ( ( one.level == code::problem_level::ERROR ) == refused && one.message.find ( message ) >= 0 && one.line == line && one.column == column );

	}

	stock::destroy ( unit );
	report.expect ( translated != refused && found, stock::writer ( ).add ( message ).add ( " at " ).number ( line ).letter ( ':' ).number ( column ).add ( "; saw: " ).add ( seen.take ( ) ).take ( ).get ( ) );

}

void tests::c_language_refuses ( const char* letters, const char* message, int32_t line, int32_t column, check& report ) {

	c_language_said ( letters, LANGUAGE_C_17, message, line, column, true, report );

}

void tests::c_language_warns ( const char* letters, const char* message, int32_t line, int32_t column, check& report ) {

	c_language_said ( letters, LANGUAGE_C_17, message, line, column, false, report );

}

void tests::c_initializers_fill_what_they_name ( check& report ) {

	c_language_runs ( R"(
		struct point { int x, y; };
		struct shape { struct point corners [ 3 ]; const char* name; union { int whole; char parts [ 4 ]; }; };
		static const struct shape made = { .name = "tri", .corners = { [ 2 ] = { 5, 6 }, [ 0 ].y = 1 }, .parts = { 1, 2 } };
		static struct shape filled = { 1, 2, 3, 4, 5, 6, "all", 7 };
		static int spread [ ] = { [ 3 ... 5 ] = 9, 4, [ 1 ] = 2 };
		static int grid [ 3 ] [ 2 ] = { 1, 2, 3, [ 2 ] = { 5 } };
		static struct { int count; short tail [ ]; } open = { 2, { 8, 9 } };
		static const char cut [ 3 ] = "abc";
		static struct point *kept = &( struct point ) { .y = 11 };
		static int sum ( struct point p ) { return p.x * 10 + p.y; }
		int failed ( void ) {
			if ( made.corners [ 2 ].x != 5 || made.corners [ 0 ].x != 0 || made.corners [ 0 ].y != 1 || made.name [ 1 ] != 'r' || made.whole != 513 ) return 1;
			if ( filled.corners [ 1 ].y != 4 || filled.corners [ 2 ].y != 6 || filled.whole != 7 ) return 2;
			if ( sizeof spread / sizeof *spread != 7 || spread [ 1 ] != 2 || spread [ 2 ] != 0 || spread [ 4 ] != 9 || spread [ 6 ] != 4 ) return 3;
			if ( grid [ 1 ] [ 0 ] != 3 || grid [ 1 ] [ 1 ] != 0 || grid [ 2 ] [ 0 ] != 5 ) return 4;
			if ( open.tail [ 1 ] != 9 || sizeof cut != 3 || cut [ 2 ] != 'c' || kept->x != 0 || kept->y != 11 ) return 5;
			int start = 3;
			struct shape local = { .corners [ 1 ] = { start, start + 1 }, .corners [ 1 ].x = 8, .name = 0 };
			if ( local.corners [ 1 ].x != 8 || local.corners [ 1 ].y != 4 || local.corners [ 2 ].y != 0 ) return 6;
			if ( sum ( ( struct point ) { .y = 2, .x = 4 } ) != 42 ) return 7;
			int total = 0;
			for ( int* at = ( int [ ] ) { 1, 2, 3, 0 }; *at; at++ ) total += *at;
			return total == 6 ? 0 : 8;
		}
	)", LANGUAGE_C_17, "[6.7.10] designators in any order, ranges, left out braces, lengths and compound literals", report );

}

void tests::c_tags_and_names_live_apart ( check& report ) {

	c_language_runs ( R"(
		struct class { int new, this; struct class* template; };
		typedef struct class class;
		enum private { try = 3, catch = 5 };
		static int delete ( class* operator, int private ) { return operator->new * private + operator->this; }
		struct list { struct node { int value; } first; enum { SMALL = 7 } kind; };
		static struct node loose = { 21 };
		int failed ( void ) {
			class one = { 4, 2, 0 };
			struct list held = { { 6 }, SMALL };
			int class = 9;
			enum private how = try;
			if ( delete ( &one, catch ) != 22 || class != 9 || how + 1 != 4 ) return 1;
			if ( held.first.value + held.kind + loose.value != 34 ) return 2;
			struct node { char small; } inner = { 1 };
			if ( sizeof inner != 1 || sizeof ( struct list ) != 8 ) return 3;
			{ struct class; struct class* unknown = 0; if ( unknown ) return 4; }
			return sizeof try == sizeof ( int ) ? 0 : 5;
		}
	)", LANGUAGE_C_17, "[6.2.3] tags have names of their own, and the words only C++ reserves are free", report );

}

void tests::c_functions_follow_old_and_new_declarations ( check& report ) {

	c_language_runs ( R"(
		static int later ( int, int );
		double open ( );
		static int shared;
		static int shared = 5;
		int table [ ];
		int table [ 3 ] = { 1, 2, 3 };
		int unset;
		int unset;
		static int old ( count, step, letter ) int count; double step; char letter; { return count * 100 + ( int ) ( step * 10 ) + letter; }
		static float narrow ( value ) float value; { return value / 4; }
		static inline int small ( int x ) { return x + 1; }
		typedef int action ( int );
		static action twice;
		static int twice ( int x ) { return 2 * x; }
		static action* pick ( int which ) { return which ? &twice : small; }
		static int counter ( ) { static int calls = 10; return calls++; }
		int failed ( void ) {
			int ( *any ) ( ) = old;
			if ( old ( 4, 5.5, 'b' ) != 553 || any ( 1, 2.5, 'a' ) != 222 || narrow ( 3 ) != 0.75f ) return 1;
			if ( open ( 9.0, 2, 1.5f ) != 6 || later ( 7, 3 ) != 4 || shared != 5 || table [ 2 ] != 3 || unset != 0 ) return 2;
			if ( pick ( 1 ) ( 8 ) != 16 || ( *pick ( 0 ) ) ( 8 ) != 9 || ( **twice ) ( 3 ) != 6 ) return 3;
			counter ( );
			return counter ( ) == 11 ? 0 : 4;
		}
		static int later ( int a, int b ) { return a - b; }
		double open ( double a, int b, double c ) { return a / b + c; }
	)", LANGUAGE_C_17, "[6.9.2] functions declared without parameters, with old-style ones, before and after use, and tentative definitions", report );

}

void tests::c_arrays_take_lengths_at_run_time ( check& report ) {

	c_language_runs ( R"(
		static int sum ( int rows, int columns, int cells [ rows ] [ columns ] ) { int all = 0; for ( int i = 0; i < rows; i++ ) for ( int k = 0; k < columns; k++ ) all += cells [ i ] [ k ]; return all; }
		static int filled ( int n ) {
			int held [ n ] [ n + 1 ];
			for ( int i = 0; i < n; i++ ) for ( int k = 0; k <= n; k++ ) held [ i ] [ k ] = i * 10 + k;
			int ( *row ) [ n + 1 ] = held + 1;
			int size = sizeof held;
			n = 1;
			if ( sizeof held != size || ( *row ) [ 2 ] != 12 || row [ 1 ] [ 0 ] != 20 || &held [ 2 ] - row != 1 ) return -1;
			return size;
		}
		static int looped ( int turns ) { int all = 0; for ( int i = 1; i <= turns; i++ ) { char room [ 1000 + i % 7 ]; room [ 999 ] = i & 1; all += room [ 999 ] + ( sizeof room - 1000 == i % 7 ); } return all; }
		static int called = 0;
		static int length ( void ) { return ++called + 4; }
		int failed ( void ) {
			int cells [ 2 ] [ 3 ] = { { 1, 2, 3 }, { 4, 5, 6 } };
			if ( sum ( 2, 3, cells ) != 21 || filled ( 3 ) != 48 || filled ( 9 ) != 360 ) return 1;
			if ( looped ( 100000 ) != 150000 ) return 2;
			typedef int row [ length ( ) ];
			row one, two;
			if ( called != 1 || sizeof one != 20 || sizeof two != 20 || sizeof ( int [ length ( ) ] ) != 24 || called != 2 ) return 3;
			return 0;
		}
	)", LANGUAGE_C_17, "[6.7.7.3] arrays with a length known at run time, in parameters, pointers, typedefs, sizeof and long loops", report );

}

void tests::c_statements_give_values_and_jump_by_address ( check& report ) {

	c_language_runs ( R"(
		#define LARGER( a, b ) ( { __typeof__ ( a ) x = ( a ); __typeof__ ( b ) y = ( b ); x > y ? x : y; } )
		static int run ( const char* code ) {
			static void* const steps [ ] = { &&stop, &&push, &&add, &&times };
			int kept [ 8 ], top = 0;
			goto *steps [ *code++ - '0' ];
			push: kept [ top++ ] = *code++ - '0'; goto *steps [ *code++ - '0' ];
			add: top--; kept [ top - 1 ] += kept [ top ]; goto *steps [ *code++ - '0' ];
			times: top--; kept [ top - 1 ] *= kept [ top ]; goto *steps [ *code++ - '0' ];
			stop: return kept [ 0 ];
		}
		static int asked = 0;
		static int ask ( int value ) { asked++; return value; }
		int failed ( void ) {
			if ( LARGER ( ask ( 3 ), 2 ) != 3 || asked != 1 || LARGER ( 1.5, 2 ) != 2.0 ) return 1;
			if ( run ( "131420" ) != 7 || run ( "131421530" ) != 35 ) return 2;
			if ( ( ask ( 7 ) ?: 9 ) != 7 || asked != 2 || ( 0 ?: 9 ) != 9 ) return 3;
			int at = 0;
			goto inside;
			int skipped = 4;
			inside: skipped = 6;
			switch ( skipped ) { int hidden; case 6: hidden = 2; at += hidden; default: at += 10; }
			if ( at != 12 ) return 4;
			int left = 1, right = 2;
			return __builtin_choose_expr ( sizeof ( int ) == 4, left, "no" ) == 1 && __builtin_types_compatible_p ( __typeof__ ( right ), const int ) && !__builtin_types_compatible_p ( int, long ) ? 0 : 5;
		}
	)", LANGUAGE_C_17, "the extensions real C code leans on: ( { } ), addresses of labels, ?: without a middle", report );

}

void tests::c_values_convert_as_c_says ( check& report ) {

	c_language_runs ( R"(
		enum color { RED, GREEN = 5, BLUE };
		struct flags { unsigned a : 3, : 2, b : 5; int c : 4; };
		#define NAME( x ) _Generic ( ( x ), int: 1, double: 2, char*: 3, const char*: 4, void*: 5, default: 6 )
		_Static_assert ( sizeof 'a' == sizeof ( int ) && sizeof ( 1 == 1 ) == sizeof ( int ), "both are int" );
		int failed ( void ) {
			enum color one = 7;
			int number = GREEN;
			void* raw = &number;
			int* typed = raw;
			one++;
			if ( one != 8 || number + BLUE != 11 || *typed != 5 || raw != typed ) return 1;
			if ( NAME ( 'a' ) != 1 || NAME ( 1.0 ) != 2 || NAME ( "text" ) != 3 || NAME ( ( const char* ) 0 ) != 4 || NAME ( raw ) != 5 || NAME ( 1.0f ) != 6 || NAME ( RED ) != 1 ) return 2;
			struct flags bits = { 7, 31, -8 };
			bits.a++;
			bits.c--;
			if ( bits.a != 0 || bits.b != 31 || bits.c != 7 ) return 3;
			unsigned char small = 250;
			small += 10;
			_Bool yes = 0.5;
			if ( small != 4 || ~small != -5 || yes != 1 || -7 / 2 != -3 || -7 % 3 != -1 ) return 4;
			char* bytes = raw;
			void* after = raw + 4;
			return ( char* ) after - bytes == 4 && sizeof ( void ) == 1 && ( raw ? typed : 0 ) == raw ? 0 : 5;
		}
	)", LANGUAGE_C_17, "[6.5] enums are ints, void* becomes any pointer, characters are ints", report );

}

void tests::c_atomic_values_change_in_one_step ( check& report ) {

	c_language_runs ( R"(
		_Atomic int count = 3;
		_Atomic ( float ) ratio = 1.5f;
		static int cells [ 4 ];
		static int* _Atomic at = cells;
		static _Atomic _Bool yes;
		static _Atomic unsigned char tiny = 250;
		struct both { short a, b; };
		static _Atomic struct both two;
		int failed ( void ) {
			int before = count++;
			int after = ++count;
			if ( before != 3 || after != 5 || ( count += 4 ) != 9 || ( count *= 3 ) != 27 || ( count -= 20 ) != 7 || ( count /= 2 ) != 3 ) return 1;
			count <<= 3; count ^= 5; count |= 64; count &= ~1;
			if ( count != 92 ) return 2;
			ratio += 2; ratio *= 1.5; ratio--;
			if ( ratio != 4.25f || ( ratio = 7.25 ) != 7.25f ) return 3;
			at += 2; at--; *at = 9;
			if ( at != cells + 1 || cells [ 1 ] != 9 ) return 4;
			tiny += 10; yes = 5;
			if ( tiny != 4 || yes != 1 || ( yes ^= 1 ) != 0 ) return 5;
			struct both given = { 4, 5 };
			two = given;
			struct both read = two;
			if ( read.a != 4 || read.b != 5 ) return 6;
			_Atomic long long big;
			long long want = 6;
			__c11_atomic_init ( &big, 5 );
			if ( __c11_atomic_compare_exchange_strong ( &big, &want, 8, 5, 5 ) || want != 5 || !__c11_atomic_compare_exchange_weak ( &big, &want, 8, 4, 0 ) || big != 8 ) return 7;
			if ( __c11_atomic_exchange ( &ratio, 2.5f, 5 ) != 7.25f || __c11_atomic_load ( &ratio, 0 ) != 2.5f || __c11_atomic_fetch_add ( &big, 2, 5 ) != 8 || big != 10 ) return 8;
			return _Generic ( count, int: 0, default: 9 );
		}
	)", LANGUAGE_C_17, "[6.5.17.3] each change of an _Atomic value reads and writes it in one step and gives the new value", report );

	back_program program;
	code::problems problems;
	code::unit_settings settings;
	const char* letters = "_Atomic int a; int add ( int k ) { return a += k; } int set ( int k ) { return a = k; } int get ( void ) { return a; }";

	settings.language = LANGUAGE_C_17;
	program.unit = stock::create < code::translation > ( );

	if ( report.expect ( code::translate_text ( "test.c", letters, stock::length ( letters ), settings, *program.unit, problems ), "the functions compile" ) ) {

		int32_t changes = 0;
		int32_t swaps = 0;

		for ( const code::ir_function& function : program.unit->module.functions )
			for ( const code::ir_instruction& one : function.values ) {

				changes += one.op == code::ir_op::ATOMIC_CAS;
				swaps += one.op == code::ir_op::ATOMIC_SWAP;

			}

		report.same ( changes, 1, "a change is one compare and exchange" );
		report.same ( swaps, 1, "an assignment is one exchange" );

	}

	stock::destroy ( program.unit );
	c_language_refuses ( "struct wide { int a [ 4 ]; };\n_Atomic struct wide a;\nvoid f ( struct wide b ) { a = b; }\n", "an _Atomic value has 1, 2, 4 or 8 bytes, not 16", 3, 30, report );

}

void tests::c_language_program ( const char* letters, const char* language, int32_t status, check& report ) {

	bool linux = os::system_now ( ) == os::system_kind::LINUX;
	code::toolset tools;
	stock::text folder;

	if ( !code::tools_find ( code::tool_places_here ( nullptr ), tools ) ) {

		report.skip ( "this needs the headers and libraries of a C compiler" );

		return;

	}

	if ( !files_scratch ( report, folder ) )
		return;

	stock::text source = files_in ( folder, "program.c" );
	stock::text program = files_in ( folder, "program.exe" );

	os::file_save ( source, letters, stock::length ( letters ) );

	for ( int32_t level = 0; level <= 2; level += 2 ) {

		code::command_options options;
		stock::writer printed;

		options.sources.push ( source );
		options.level = level;
		options.c_language = language;
		options.compile_only = linux;
		options.output = linux ? files_in ( folder, "program.o" ) : program;

		if ( report.expect ( code::command_run ( options, printed ) == 0, printed.get ( ) ) && ( !linux || exceptions_link ( tools, options.output, stock::text ( ), program, report ) ) )
			linux_object_run ( program, status, report );

	}

	files_clean ( report, folder );

}

void tests::c_programs_use_the_c_library ( check& report ) {

	const char* letters = "#include <assert.h>\n#include <errno.h>\n#include <setjmp.h>\n#include <stdarg.h>\n#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n" R"(
		static jmp_buf back;
		static void leave ( int depth ) { char room [ depth * 100 ]; room [ depth ] = 1; if ( depth == 3 ) longjmp ( back, room [ 3 ] + 4 ); leave ( depth + 1 ); }
		static int returns ( int n ) { int held [ n ]; held [ n - 1 ] = 20; int from = setjmp ( back ); if ( from == 0 ) leave ( 1 ); return held [ n - 1 ] + from; }
		static int order ( const void* a, const void* b ) { return *( const int* ) a - *( const int* ) b; }
		static int written ( char* out, size_t size, const char* form, ... ) { va_list all; va_start ( all, form ); int made = vsnprintf ( out, size, form, all ); va_end ( all ); return made; }
		int main ( void ) {
			int values [ ] = { 5, 2, 9, 1 };
			char text [ 40 ];
			qsort ( values, 4, sizeof *values, order );
			assert ( values [ 0 ] == 1 && values [ 3 ] == 9 );
			if ( returns ( 50 ) != 25 ) return 1;
			if ( written ( text, sizeof text, "%d %.2f %s %c", 7, 1.25, "ab", 'z' ) != 11 || strcmp ( text, "7 1.25 ab z" ) ) return 2;
			errno = 0;
			strtoll ( "99999999999999999999", NULL, 10 );
			return errno == ERANGE ? 74 : 3;
		}
	)";
	c_language_program ( letters, LANGUAGE_C_17, 74, report );

}

void tests::c_23_has_its_own_words ( check& report ) {

	c_language_runs ( R"(
		constexpr int size = 3 + 0b1'01;
		static int table [ size ] = { };
		static_assert ( sizeof table == 32 );
		enum small : unsigned char { ONE = 1, TOP = 200 };
		struct pair { int a; enum small b; };
		struct pair { int a; enum small b; };
		enum small : unsigned char { ONE = 1, TOP = 200 };
		enum wide { FAR = 0x100000000, NEAR = 1 };
		static_assert ( FAR >> 32 == 1 && sizeof ( enum wide ) == 8 && sizeof NEAR == 8 );
		#if __has_c_attribute ( nodiscard ) != 202311 || __has_c_attribute ( likely ) || __has_embed ( "no such file" )
		#error "asked wrongly"
		#endif
		[[nodiscard]] static int second ( int, [[maybe_unused]] char* unused, int last ) { return last; }
		static int count ( ... ) { return 4; }
		static int sum ( int a, int b ) { return a + b; }
		#define FIRST( a, ... ) a __VA_OPT__ ( + sum ( __VA_ARGS__ ) )
		static int none ( ) { return 5; }
		int failed ( ) {
			auto x = 1.5;
			typeof ( x ) y = 2;
			typeof_unqual ( const int ) z = 4;
			z++;
			if ( x + y != 3.5 || z != 5 || sizeof ( enum small ) != 1 || TOP != 200 ) return 1;
			if ( second ( 1, nullptr, 5 ) != 5 || FIRST ( 1, 2, 3 ) != 6 || FIRST ( 7 ) != 7 || count ( 1, 2 ) != 4 || none ( ) != 5 ) return 2;
			struct pair made = { };
			alignas ( 32 ) int wide = 1;
			bool right = true;
			if ( made.a != 0 || ( unsigned long long ) &wide % 32 != 0 || right != 1 || sizeof ( u8"x" [ 0 ] ) != 1 ) return 3;
			int cleared [ size + z ] [ 2 ] = { };
			for ( int i = 0; i < 26; i++ ) if ( cleared [ i / 2 ] [ i % 2 ] != 0 ) return 5;
			switch ( z ) { case 5: int inner = 3; z = inner; break; default: }
			return z == 3 ? 0 : 4;
			last:
		}
	)", LANGUAGE_C_23, "C23: constexpr, auto, typeof, nullptr, enums with a base, empty braces, a type defined twice alike, labels at the end", report );

	c_language_runs ( "static int bool = 1, true = 2, nullptr = 3, constexpr = 4, alignas = 5, thread_local = 6, typeof_unqual = 7; int failed ( void ) { return bool + true + nullptr + constexpr + alignas + thread_local + typeof_unqual == 28 ? 0 : 1; }", LANGUAGE_C_17, "the same words are plain names before C23", report );

	c_language_said ( "struct pair { int a; };\nstruct pair { long a; };\n", LANGUAGE_C_23, "this class is defined twice, and not the same way", 2, 8, true, report );
	c_language_said ( "enum e { A };\nenum e { A = 1 };\n", LANGUAGE_C_23, "this enum is defined twice, and not the same way", 2, 6, true, report );

}

void tests::c_literals_say_how_long_they_last ( check& report ) {

	c_language_runs ( R"(
		struct pair { int a, b; };
		static int* far = ( static int [ ] ) { 1, 2 };
		static int* kept ( void ) { return ( static int [ ] ) { 4, 5 }; }
		static const struct pair* both ( void ) { return & ( static constexpr struct pair ) { 8, 9 }; }
		int failed ( void ) {
			static_assert ( ( constexpr int ) { 7 } == 7 );
			kept ( ) [ 1 ]++;
			if ( kept ( ) [ 1 ] != 6 || far [ 1 ] != 2 || both ( )->b != 9 || both ( ) != both ( ) ) return 1;
			const int* at = & ( constexpr int ) { 3 };
			return *at + ( register int ) { 4 } == 7 ? 0 : 2;
		}
	)", LANGUAGE_C_23, "[6.5.3.6] compound literals with a storage class", report );

}

void tests::c_23_headers_are_there_everywhere ( check& report ) {

	c_language_program ( "#include <float.h>\n#include <limits.h>\n#include <stdarg.h>\n#include <stdbit.h>\n#include <stdckdint.h>\n#include <stddef.h>\n#include <stdint.h>\n" R"(
		static int sum ( ... ) { va_list all; va_start ( all ); int a = va_arg ( all, int ), b = va_arg ( all, int ); va_end ( all ); return a + b; }
		int main ( void ) {
			nullptr_t none = nullptr;
			short small;
			int whole;
			unsigned char bits = 0x2C;
			if ( none != nullptr || sum ( 5, 6 ) != 11 ) return 1;
			if ( !ckd_add ( &small, 30000, 3000 ) || small != -32536 || ckd_mul ( &whole, 70000, 7 ) || whole != 490000 || ckd_sub ( &whole, 1u, 2u ) || whole != -1 ) return 2;
			if ( stdc_leading_zeros ( bits ) != 2 || stdc_trailing_zeros ( bits ) != 2 || stdc_count_ones ( bits ) != 3 || stdc_count_zeros ( bits ) != 5 || stdc_leading_ones ( ~0ull << 60 ) != 4 || stdc_trailing_ones ( 7u ) != 3 ) return 3;
			if ( stdc_first_leading_one ( bits ) != 3 || stdc_first_trailing_one ( bits ) != 3 || stdc_first_leading_zero ( 1ull << 63 ) != 2 || stdc_first_trailing_zero ( ( unsigned short ) 65535 ) != 0 ) return 4;
			if ( stdc_has_single_bit ( bits ) || stdc_bit_width ( bits ) != 6 || stdc_bit_floor ( bits ) != 32 || stdc_bit_ceil ( bits ) != 64 || stdc_bit_ceil ( 0u ) != 1 || stdc_bit_floor ( 0u ) != 0 ) return 5;
			if ( BOOL_WIDTH != 1 || SCHAR_WIDTH != 8 || LLONG_WIDTH != 64 || BITINT_MAXWIDTH < 64 || SIZE_WIDTH != 64 || INT16_WIDTH != 16 || FLT_NORM_MAX != FLT_MAX ) return 6;
			return sum ( 80, 3 ) == 83 ? 83 : ( unreachable ( ), 7 );
		}
	)", LANGUAGE_C_23, 83, report );

}

void tests::c_math_follows_the_type_it_is_given ( check& report ) {

	c_language_program ( "#include <tgmath.h>\n" R"(
		int main ( void ) {
			float small = 4;
			double wide = 4;
			int whole = 9;
			if ( sizeof sqrt ( small ) != 4 || sizeof sqrt ( wide ) != 8 || sizeof sqrt ( whole ) != 8 || sizeof fmax ( small, small ) != 4 || sizeof fmax ( small, wide ) != 8 ) return 1;
			if ( sqrt ( small ) != 2 || sqrt ( whole ) != 3 || pow ( wide, 3 ) != 64 || hypot ( 3, 4 ) != 5 || fma ( small, 3.0f, 1 ) != 13 ) return 2;
			#ifdef __linux__
			double _Complex turned = -4;
			if ( sizeof sqrt ( turned ) != 16 || __imag__ sqrt ( turned ) != 2 || fabs ( turned ) != 4 || creal ( turned ) != -4 || cimag ( conj ( CMPLX ( 1, 2 ) ) ) != -2 ) return 3;
			#endif
			return 66;
		}
	)", LANGUAGE_C_17, 66, report );

}

void tests::c_mistakes_are_refused ( check& report ) {

	c_language_refuses ( "struct pair { int a; };\nstruct pair { int a; };\n", "this class is defined twice", 2, 8, report );
	c_language_refuses ( "int f ( int a );\nint g ( void ) { return f ( ); }\n", "f takes 1 argument but 0 were given", 2, 27, report );
	c_language_refuses ( "int f ( void ) {\n\treturn missing ( 1 );\n}\n", "missing is not declared", 2, 17, report );
	c_language_refuses ( "int f ( int );\nint* g = f;\n", "cannot convert int(int)* to int*", 2, 6, report );
	c_language_refuses ( "int f ( int n ) {\n\tstatic int held [ n ];\n\treturn held [ 0 ];\n}\n", "an array that outlives its function needs a constant size", 2, 13, report );
	c_language_refuses ( "int f ( void ) { return 1; }\nint x = f ( );\n", "the initializer calls f", 2, 5, report );
	c_language_warns ( "void f ( int* at );\nvoid g ( long long* at ) { f ( at ); }\n", "long long* becomes a pointer to another type without a cast: int*", 2, 30, report );
	c_language_warns ( "char* f ( const char* at ) { return at; }\n", "const char* loses its const when it becomes char*", 1, 37, report );

}

void tests::c_language_tests ( suite& into ) {

	into.add ( "c_initializers_fill_what_they_name", c_initializers_fill_what_they_name );
	into.add ( "c_tags_and_names_live_apart", c_tags_and_names_live_apart );
	into.add ( "c_functions_follow_old_and_new_declarations", c_functions_follow_old_and_new_declarations );
	into.add ( "c_arrays_take_lengths_at_run_time", c_arrays_take_lengths_at_run_time );
	into.add ( "c_statements_give_values_and_jump_by_address", c_statements_give_values_and_jump_by_address );
	into.add ( "c_values_convert_as_c_says", c_values_convert_as_c_says );
	into.add ( "c_atomic_values_change_in_one_step", c_atomic_values_change_in_one_step );
	into.add ( "c_programs_use_the_c_library", c_programs_use_the_c_library );
	into.add ( "c_23_has_its_own_words", c_23_has_its_own_words );
	into.add ( "c_literals_say_how_long_they_last", c_literals_say_how_long_they_last );
	into.add ( "c_23_headers_are_there_everywhere", c_23_headers_are_there_everywhere );
	into.add ( "c_math_follows_the_type_it_is_given", c_math_follows_the_type_it_is_given );
	into.add ( "c_mistakes_are_refused", c_mistakes_are_refused );

}