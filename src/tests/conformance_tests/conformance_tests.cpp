#include "tests/conformance_tests/conformance_tests.h"
#include "tests/compile_front_tests/compile_front_tests.h"
#include "tests/language_tests/language_tests.h"
#include "tests/system_layout_tests/system_layout_tests.h"
#include "code/compile/front/translate/translate.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"
#include "stock/strings/paths/paths.h"
#include "os/threading/threads/threads.h"
#include "os/files/folders/folders.h"
#include "os/process/library/library.h"
#include "tests/compile_link_tests/compile_link_tests.h"
#include "code/compile/link/linker/linker.h"
#include "code/compile/link/objects/objects.h"
#include "code/compile/link/system/system.h"
#include "code/compile/runtime/runtime.h"
#include "code/compile/start/start.h"
#include "os/process/spawn/spawn.h"

bool tests::conform_refused ( const char* letters, const char* message, int32_t line, int32_t column, check& report ) {

	code::translation* unit = stock::create < code::translation > ( );
	code::problems problems;
	code::unit_settings settings;
	bool translated = code::translate_text ( "test.cpp", letters, stock::length ( letters ), settings, *unit, problems );
	bool found = false;
	stock::writer seen;

	for ( const code::problem& one : problems.items ) {

		seen.add ( one.message ).letter ( ' ' ).number ( one.line ).letter ( ':' ).number ( one.column ).add ( "; " );
		found = found || ( one.level == code::problem_level::ERROR && one.message.find ( message ) >= 0 && one.line == line && one.column == column );

	}

	stock::destroy ( unit );

	stock::writer said;

	said.add ( "refused with \"" ).add ( message ).add ( "\" at " ).number ( line ).letter ( ':' ).number ( column ).add ( "; saw: " ).add ( seen.get ( ), seen.size ( ) );

	return report.expect ( !translated && found, said.get ( ) );

}

void tests::stmt_goto_jumps_forward_and_back ( check& report ) {

	const char* letters =
		"int count ( int n ) {\n"
		"\tint total = 0;\n"
		"\tint i = 0;\n"
		"again:\n"
		"\tif ( i >= n )\n"
		"\t\tgoto done;\n"
		"\ttotal += i;\n"
		"\ti++;\n"
		"\tgoto again;\n"
		"done:\n"
		"\treturn total;\n"
		"}\n"
		"int nested ( int n ) {\n"
		"\tfor ( int i = 0; i < 10; i++ )\n"
		"\t\tfor ( int j = 0; j < 10; j++ )\n"
		"\t\t\tif ( i * j == n )\n"
		"\t\t\t\tgoto found;\n"
		"\treturn -1;\n"
		"found:\n"
		"\treturn n;\n"
		"}\n"
		"int unused ( int n ) {\n"
		"\tgoto skip;\n"
		"\tn = n * 100;\n"
		"skip:\n"
		"\t;\n"
		"\treturn n;\n"
		"}\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		one_int count = reinterpret_cast < one_int > ( back_function ( program, "count(int)" ) );
		one_int nested = reinterpret_cast < one_int > ( back_function ( program, "nested(int)" ) );
		one_int unused = reinterpret_cast < one_int > ( back_function ( program, "unused(int)" ) );

		report.same ( count ( 10 ), 45, "[stmt.goto] a loop made of labels and goto, jumping forward and back" );
		report.same ( nested ( 42 ), 42, "goto leaves nested loops" );
		report.same ( nested ( 97 ), -1, "and is not taken when its condition is false" );
		report.same ( unused ( 3 ), 3, "the statements goto jumps over do not run" );

	}

	back_release ( program );

}

void tests::stmt_label_must_be_defined ( check& report ) {

	conform_refused ( "int f ( ) {\n\tgoto nowhere;\n\treturn 0;\n}\n", "label nowhere is used but never defined", 2, 7, report );
	conform_refused ( "int f ( ) {\nhere:\n\treturn 0;\nhere:\n\treturn 1;\n}\n", "label here is defined twice", 4, 1, report );

}

void tests::namespace_nameless_members_have_internal_linkage ( check& report ) {

	const char* letters =
		"namespace {\n"
		"\tint hidden ( int x ) { return x * 3; }\n"
		"\tint counter = 4;\n"
		"\tstruct box { int v = 2; int twice ( ) const { return v * 2; } };\n"
		"}\n"
		"namespace outer {\n"
		"\tnamespace {\n"
		"\t\tint more ( ) { return counter + 1; }\n"
		"\t}\n"
		"\tint call ( ) { return more ( ); }\n"
		"}\n"
		"namespace {\n"
		"\tint again ( ) { return hidden ( 1 ); }\n"
		"}\n"
		"int use ( int x ) { box b; return hidden ( x ) + outer::call ( ) + b.twice ( ) + again ( ); }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		one_int use = reinterpret_cast < one_int > ( back_function ( program, "use(int)" ) );
		bool hidden = true;
		bool seen = false;

		for ( const code::ir_symbol& one : program.unit->module.symbols ) {

			if ( one.name.find ( "hidden" ) < 0 && one.name.find ( "counter" ) < 0 && one.name.find ( "more" ) < 0 && one.name.find ( "twice" ) < 0 )
				continue;

			seen = true;
			hidden = hidden && one.local;

		}

		report.same ( use ( 2 ), 18, "[namespace.unnamed] members are found from the enclosing namespace, and two nameless namespaces in one scope are the same one" );
		report.expect ( seen && hidden, "their functions, variables and member functions have internal linkage" );

	}

	back_release ( program );

}

void tests::lex_hex_floats_round_correctly ( check& report ) {

	const char* wide [ 12 ] = { "0x1p0", "0x1.8p1", "0x1.fffffffffffffp1023", "0x1p-1074", "0x1p-1075", "0x1.8p-1075", "0x1.000000000000080p0", "0x1.000000000000081p0", "0x1.000000000000180p0", "0xA.Bp-3", "0x.4p2", "0x1'0p0" };
	const double hosts [ 12 ] = { 0x1p0, 0x1.8p1, 0x1.fffffffffffffp1023, 0x1p-1074, 0.0, 0x1p-1074, 0x1.000000000000080p0, 0x1.000000000000081p0, 0x1.000000000000180p0, 0xA.Bp-3, 0x.4p2, 0x10p0 };
	const char* narrow [ 6 ] = { "0x1.fffffep127f", "0x1p-149f", "0x1p-150f", "0x1.000001p0f", "0x1.0000011p0f", "0x1.7ffffep-126f" };
	const float narrow_hosts [ 6 ] = { 0x1.fffffep127f, 0x1p-149f, 0.0f, 0x1.000001p0f, 0x1.0000011p0f, 0x1.7ffffep-126f };
	stock::writer text;

	for ( int32_t i = 0; i < 12; i++ )
		text.add ( "double wide_" ).number ( i ).add ( " ( ) { return " ).add ( wide [ i ] ).add ( "; }\n" );

	for ( int32_t i = 0; i < 6; i++ )
		text.add ( "float narrow_" ).number ( i ).add ( " ( ) { return " ).add ( narrow [ i ] ).add ( "; }\n" );

	text.seal ( );

	back_program program;

	if ( back_build ( text.get ( ), program, report ) ) {

		using none_double = double ( * ) ( );
		using none_float = float ( * ) ( );

		for ( int32_t i = 0; i < 12; i++ ) {

			stock::writer name;

			name.add ( "wide_" ).number ( i ).add ( "()" ).seal ( );

			none_double made = reinterpret_cast < none_double > ( back_function ( program, name.get ( ) ) );
			double value = made ? made ( ) : -1.0;

			report.expect ( stock::bytes_equal ( &value, &hosts [ i ], 8 ), stock::writer ( ).add ( "[lex.fcon] " ).add ( wide [ i ] ).add ( " has the bits of the nearest double, ties to even" ).get ( ) );

		}

		for ( int32_t i = 0; i < 6; i++ ) {

			stock::writer name;

			name.add ( "narrow_" ).number ( i ).add ( "()" ).seal ( );

			none_float made = reinterpret_cast < none_float > ( back_function ( program, name.get ( ) ) );
			float value = made ? made ( ) : -1.0f;

			report.expect ( stock::bytes_equal ( &value, &narrow_hosts [ i ], 4 ), stock::writer ( ).add ( narrow [ i ] ).add ( " has the bits of the nearest float" ).get ( ) );

		}

	}

	back_release ( program );
	conform_refused ( "double f ( ) {\n\treturn 0x1p1024;\n}\n", "too large for its type", 2, 9, report );
	conform_refused ( "float f ( ) {\n\treturn 0x1p128f;\n}\n", "too large for its type", 2, 9, report );

}

void tests::lex_wide_and_unicode_strings_hold_their_units ( check& report ) {

	const char* letters =
		"const wchar_t* wide ( ) { return L\"h\\u00e9\\U0001F600\"; }\n"
		"const char16_t* sixteen ( ) { return u\"ab\" u\"\\u4e2d\"; }\n"
		"const char32_t* thirty_two ( ) { return U\"x\\U0001F600\"; }\n"
		"const char8_t* eight ( ) { return u8\"\\u00e9!\"; }\n"
		"const wchar_t* joined ( ) { return L\"a\" \"b\"; }\n"
		"const wchar_t* raw ( ) { return LR\"(x\\y)\"; }\n"
		"int sizes ( ) { return sizeof ( L\"abc\" ) * 100 + sizeof ( U\"abc\" ) * 10 + sizeof ( u8\"ab\" ); }\n"
		"wchar_t buffer [ 8 ] = L\"go\";\n"
		"int local ( ) { char16_t here [ ] = u\"\\u00e9t\\u00e9\"; return here [ 0 ] + here [ 1 ] + sizeof ( here ); }\n"
		"int units ( ) { return L'\\u00e9' + u'\\u4e2d' + U'\\U0001F600'; }\n"
		"const wchar_t* global ( ) { return buffer; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using wide_text = const wchar_t* ( * ) ( );
		using sixteen_text = const char16_t* ( * ) ( );
		using thirty_two_text = const char32_t* ( * ) ( );
		using eight_text = const char8_t* ( * ) ( );
		using number = int32_t ( * ) ( );

		const wchar_t* w = reinterpret_cast < wide_text > ( back_function ( program, "wide()" ) ) ( );
		const char16_t* s = reinterpret_cast < sixteen_text > ( back_function ( program, "sixteen()" ) ) ( );
		const char32_t* u = reinterpret_cast < thirty_two_text > ( back_function ( program, "thirty_two()" ) ) ( );
		const char8_t* e = reinterpret_cast < eight_text > ( back_function ( program, "eight()" ) ) ( );
		const wchar_t* j = reinterpret_cast < wide_text > ( back_function ( program, "joined()" ) ) ( );
		const wchar_t* r = reinterpret_cast < wide_text > ( back_function ( program, "raw()" ) ) ( );
		const wchar_t* g = reinterpret_cast < wide_text > ( back_function ( program, "global()" ) ) ( );
		const wchar_t* host_w = L"h\u00e9\U0001F600";
		const char16_t* host_s = u"ab\u4e2d";
		const char32_t* host_u = U"x\U0001F600";
		const char8_t* host_e = u8"\u00e9!";

		report.expect ( stock::bytes_equal ( w, host_w, sizeof ( L"h\u00e9\U0001F600" ) ), "[lex.string] L strings hold the units of the system: UTF-16 on Windows, UTF-32 on Linux" );
		report.expect ( stock::bytes_equal ( s, host_s, 8 ), "u strings join and hold UTF-16" );
		report.expect ( stock::bytes_equal ( u, host_u, 12 ), "U strings hold UTF-32" );
		report.expect ( stock::bytes_equal ( e, host_e, 4 ), "u8 strings hold UTF-8 as char8_t" );
		report.expect ( j [ 0 ] == L'a' && j [ 1 ] == L'b' && j [ 2 ] == 0, "a plain string joins a wide one and takes its prefix" );
		report.expect ( r [ 0 ] == L'x' && r [ 1 ] == L'\\' && r [ 2 ] == L'y' && r [ 3 ] == 0, "a raw wide string keeps its backslash" );
		report.same ( reinterpret_cast < number > ( back_function ( program, "sizes()" ) ) ( ), static_cast < int32_t > ( 4 * sizeof ( wchar_t ) ) * 100 + 16 * 10 + 3, "sizeof counts code units with the terminator" );
		report.expect ( g [ 0 ] == L'g' && g [ 1 ] == L'o' && g [ 2 ] == 0 && g [ 7 ] == 0, "a wide array is set from a wide string and the rest is zero" );
		report.same ( reinterpret_cast < number > ( back_function ( program, "local()" ) ) ( ), 0xE9 + 't' + 8, "a local char16_t array takes its length from the string" );
		report.same ( reinterpret_cast < number > ( back_function ( program, "units()" ) ) ( ), 0xE9 + 0x4E2D + 0x1F600, "wide and Unicode character literals" );

	}

	back_release ( program );
	conform_refused ( "const void* f ( ) {\n\treturn L\"a\" u\"b\";\n}\n", "different encoding prefixes", 2, 14, report );

}

void tests::stmt_for_conditions_end_every_time ( check& report ) {

	const char* letters =
		"int alive = 0; int ended = 0;\n"
		"struct held { int n; held ( int v ) : n ( v ) { alive++; } held ( const held& ) = delete; ~held ( ) { alive--; ended = ended * 10 + n; } explicit operator bool ( ) const { return n < 4; } };\n"
		"bool low ( const held& one, int top ) { return one.n < top; }\n"
		"int temporaries ( int top ) { ended = 0; for ( int i = 1; low ( held ( i ), top ); i++ ) if ( i == 7 ) break; return ended * 10 + alive; }\n"
		"int declared ( int from ) { ended = 0; int steps = 0; for ( int i = from; held one = held ( i ); i++, steps += one.n * 100000 ) if ( i == 2 ) continue; return steps + ended * 10 + alive; }\n"
		"int left ( int from ) { ended = 0; for ( held whole ( 9 ); held one { from }; from++ ) if ( from == 2 ) break; return ended * 10 + alive; }\n"
		"int counted ( int from ) { int sum = 0; for ( ; int n = from; from-- ) sum = sum * 10 + n; return sum; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "temporaries(int)" ) ) ( 4 ), 12340, "[class.temporary] a temporary in the condition of for ends with every test, the last one included" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "declared(int)" ) ) ( 1 ), 612340, "[stmt.for] a variable declared in the condition lives through the step and ends before the next test" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "left(int)" ) ) ( 1 ), 1290, "break ends it, and then the variable of the first part" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "counted(int)" ) ) ( 3 ), 321, "a number declared in the condition is the condition" );

	}

	back_release ( program );

}

void tests::stmt_ranges_find_begin_and_end_beside_the_class ( check& report ) {

	const char* letters =
		"namespace far { struct row { int held [ 3 ]; int begin; }; int* begin ( row& one ) { return one.held; } int* end ( row& one ) { return one.held + 3; } const int* begin ( const row& one ) { return one.held + 1; } const int* end ( const row& one ) { return one.held + 3; }\n"
		"template < class T > struct pair { T low, high; }; template < class T > struct step { T at; T operator* ( ) const { return at; } step& operator++ ( ) { ++at; return *this; } bool operator!= ( T end ) const { return at != end; } }; template < class T > step < T > begin ( pair < T > one ) { return { one.low }; } template < class T > T end ( pair < T > one ) { return one.high; } }\n"
		"struct both { int held [ 2 ] = { 7, 8 }; int* begin ( ) { return held; } int* end ( ) { return held + 2; } }; int* begin ( both& ) { return nullptr; } int* end ( both& ) { return nullptr; }\n"
		"int written ( ) { far::row one { { 1, 2, 3 }, 9 }; for ( int& v : one ) v *= 2; int sum = 0; for ( int v : one ) sum = sum * 10 + v; return sum; }\n"
		"int fixed ( ) { const far::row one { { 1, 2, 3 }, 9 }; int sum = 0; for ( int v : one ) sum = sum * 10 + v; return sum; }\n"
		"int counted ( ) { int sum = 0; for ( auto v : far::pair < int > { 3, 7 } ) sum = sum * 10 + v; return sum; }\n"
		"int members ( ) { both one; int sum = 0; for ( int v : one ) sum = sum * 10 + v; return sum; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using none_int = int32_t ( * ) ( );

		report.same ( reinterpret_cast < none_int > ( back_function ( program, "written()" ) ) ( ), 246, "[stmt.ranged] begin and end are looked for in the namespace of the class when it does not have both" );
		report.same ( reinterpret_cast < none_int > ( back_function ( program, "fixed()" ) ) ( ), 23, "a const range takes the functions for it" );
		report.same ( reinterpret_cast < none_int > ( back_function ( program, "counted()" ) ) ( ), 3456, "templates serve, and the end may have another type" );
		report.same ( reinterpret_cast < none_int > ( back_function ( program, "members()" ) ) ( ), 78, "members come first" );

	}

	back_release ( program );
	conform_refused ( "struct bare { int a; }; int* begin ( int ); int* end ( int ); void f ( bare one ) { for ( int v : one ) { } }", "no begin takes these arguments: (bare)", 1, 97, report );
	conform_refused ( "struct bare { int* begin ( ); }; void f ( bare one ) { for ( int v : one ) { } }", "a range for needs begin and end, both in this class or both as functions beside it", 1, 68, report );

}

void tests::except_spec_follows_members_and_bases ( check& report ) {

	const char* letters =
		"struct loud { ~loud ( ) noexcept ( false ) { } }; struct quiet { ~quiet ( ) { } };\n"
		"template < class M > struct holds { M one [ 2 ]; }; template < class M > struct from : virtual M { }; template < class M > struct asked { M one; ~asked ( ) = default; }; template < class M > struct ended { M one; ~ended ( ) { } }; struct sure { loud one; ~sure ( ) noexcept { } };\n"
		"template < class T > T& make ( ) noexcept; template < class T > constexpr bool ends = noexcept ( make < T > ( ).~T ( ) );\n"
		"static_assert ( ends < quiet > && ends < holds < quiet > > && ends < from < quiet > > && ends < asked < quiet > > && ends < ended < quiet > > && ends < sure > );\n"
		"static_assert ( !ends < loud > && !ends < holds < loud > > && !ends < from < loud > > && !ends < asked < loud > > && !ends < ended < loud > > );\n"
		"static_assert ( !noexcept ( holds < loud > ( ) ) && noexcept ( holds < quiet > ( ) ) && noexcept ( sure ( ) ) );\n"
		"static_assert ( !noexcept ( delete &make < holds < loud > > ( ) ) && noexcept ( delete &make < quiet > ( ) ) );\n"
		"int give ( ); int sure_give ( ) noexcept; struct started { int n = give ( ); }; struct calm { int n = sure_give ( ); int m { 4 }; };\n"
		"static_assert ( !__is_nothrow_constructible ( started ) && __is_nothrow_constructible ( calm ) && !noexcept ( started ( ) ) && noexcept ( calm ( ) ) );\n"
		"extern \"C\" int fine ( ) { return 1; }\n";
	back_program program;

	report.expect ( back_build ( letters, program, report ), "[except.spec] a destructor may throw when that of a member or base may, and a constructor when an initializer may" );
	back_release ( program );

}

void tests::stmt_values_are_told_from_declarations ( check& report ) {

	const char* letters =
		"struct at { int* place; }; struct reader { int v; reader ( int a, int b = 0 ) : v ( a + b ) { } int get ( ) { return v; } explicit operator bool ( ) const { return v > 5; } };\n"
		"int run ( int x ) {\n"
		"	at one = { &x }; int* p = &x; int held = 0;\n"
		"	if ( reader ( *one.place, 1 ).get ( ) == x + 1 ) held += 1;\n"
		"	if ( reader ( *p ).get ( ) == x ) held += 2;\n"
		"	if ( reader ( *p ) ) held += 4;\n"
		"	reader ( *p, 2 ).get ( );\n"
		"	reader ( *q ) = nullptr; reader made ( 7 ); reader ( &r ) = made;\n"
		"	return held * 100 + r.v + ( q == nullptr );\n"
		"}\n";
	back_program program;

	if ( back_build ( letters, program, report ) )
		report.same ( reinterpret_cast < int32_t ( * ) ( int32_t ) > ( back_function ( program, "run(int)" ) ) ( 9 ), 708, "[stmt.ambig] a type before ( * ) starts a declaration only when a declarator follows" );

	back_release ( program );

}

void tests::stmt_conditions_declare_and_start ( check& report ) {

	const char* letters =
		"int find ( int x ) { if ( int half = x / 2; half > 3 ) return half; else return -half; }\n"
		"int pick ( int x ) { if ( int y = x - 5 ) return y * 2; return 100; }\n"
		"int loop ( int n ) { int total = 0; int i = 0; while ( int left = n - i ) { total += left; i++; } return total; }\n"
		"int choose ( int x ) { switch ( int k = x * 2; k ) { case 4: return 1; case 6: return 2; default: return k; } }\n"
		"int deduce ( int x ) { if ( auto y = x + 1 ) { return y; } return 0; }\n"
		"int shadow ( int x ) { int y = 50; if ( int y = x; y > 0 ) x = y; return x + y; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		one_int find = reinterpret_cast < one_int > ( back_function ( program, "find(int)" ) );
		one_int pick = reinterpret_cast < one_int > ( back_function ( program, "pick(int)" ) );
		one_int loop = reinterpret_cast < one_int > ( back_function ( program, "loop(int)" ) );
		one_int choose = reinterpret_cast < one_int > ( back_function ( program, "choose(int)" ) );
		one_int deduce = reinterpret_cast < one_int > ( back_function ( program, "deduce(int)" ) );
		one_int shadow = reinterpret_cast < one_int > ( back_function ( program, "shadow(int)" ) );

		report.expect ( find ( 10 ) == 5 && find ( 4 ) == -2, "[stmt.if] an init statement before the condition, seen in both branches" );
		report.expect ( pick ( 5 ) == 100 && pick ( 7 ) == 4, "[stmt.pre] a declaration as the condition, tested by its value" );
		report.same ( loop ( 4 ), 10, "[stmt.while] a while condition declares again on every pass" );
		report.expect ( choose ( 2 ) == 1 && choose ( 3 ) == 2 && choose ( 5 ) == 10, "[stmt.switch] switch with an init statement" );
		report.same ( deduce ( 6 ), 7, "auto in a condition" );
		report.same ( shadow ( 3 ), 53, "the condition's name hides an outer one only inside the statement" );

	}

	back_release ( program );

}

void tests::over_postfix_increment_takes_an_int ( check& report ) {

	const char* letters =
		"struct counter {\n"
		"\tint n = 0;\n"
		"\tcounter& operator++ ( ) { n++; return *this; }\n"
		"\tcounter operator++ ( int ) { counter before = *this; n += 10; return before; }\n"
		"\tcounter operator-- ( int ) { counter before = *this; n -= 100; return before; }\n"
		"};\n"
		"int post ( ) { counter c; counter old = c++; ++c; c++; counter last = c--; return old.n * 1000 + last.n * 10 + c.n; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using none = int32_t ( * ) ( );

		report.same ( reinterpret_cast < none > ( back_function ( program, "post()" ) ) ( ), 0 * 1000 + 21 * 10 - 79, "[over.inc] x++ calls operator++ ( int ) and keeps the value from before" );

	}

	back_release ( program );
	conform_refused ( "struct only { only& operator++ ( ) { return *this; } };\nvoid f ( ) {\n\tonly a;\n\ta++;\n}\n", "add operator++ ( int ) or write ++x", 4, 3, report );

}

void tests::class_ctor_builds_objects ( check& report ) {

	const char* letters =
		"struct point {\n"
		"\tint x;\n"
		"\tint y;\n"
		"\tpoint ( ) : x ( 1 ), y ( 2 ) { }\n"
		"\tpoint ( int both ) : x ( both ), y ( both ) { }\n"
		"\tpoint ( int a, int b ) : x { a }, y ( b * 10 ) { }\n"
		"\texplicit point ( double d ) : x ( static_cast < int > ( d ) ), y ( -1 ) { }\n"
		"\tint sum ( ) const { return x + y; }\n"
		"};\n"
		"struct holder {\n"
		"\tpoint p;\n"
		"\tpoint q { 3, 4 };\n"
		"\tint n = 7;\n"
		"\tholder ( ) : n ( 9 ) { }\n"
		"\tholder ( int k ) : p ( k ), n ( k * 2 ) { }\n"
		"};\n"
		"struct handing { int v; handing ( int a ) : v ( a ) { v += 1; } handing ( ) : handing ( 41 ) { } };\n"
		"struct later { int v; later ( int a ); int get ( ) const; };\n"
		"later::later ( int a ) : v ( a * 3 ) { }\n"
		"int later::get ( ) const { return v; }\n"
		"struct plain { int a = 4; int b = 5; plain ( ) = default; };\n"
		"int take ( point p ) { return p.sum ( ); }\n"
		"int take_ref ( const point& p ) { return p.sum ( ) * 2; }\n"
		"int locals ( ) { point a; point b ( 5 ); point c { 2, 3 }; point d = 6; point e = { 7, 8 }; point f ( 2.5 ); point g = 2.5; return a.sum ( ) + b.sum ( ) + c.sum ( ) + d.sum ( ) + e.sum ( ) + f.sum ( ) + g.sum ( ) * 1000; }\n"
		"int members ( ) { holder h; holder k ( 4 ); return h.p.sum ( ) + h.q.sum ( ) * 10 + h.n * 100 + k.p.sum ( ) * 1000 + k.n * 10000; }\n"
		"int conversions ( ) { return take ( 5 ) + take_ref ( 3 ) + take ( point ( 1, 1 ) ) + point ( 4 ).sum ( ) + point { }.sum ( ); }\n"
		"int handed ( ) { handing d; later l ( 5 ); plain p; return d.v * 100 + l.get ( ) + p.a * 1000 + p.b * 10000; }\n"
		"int arrays ( ) { point many [ 3 ]; return many [ 0 ].sum ( ) + many [ 2 ].sum ( ); }\n"
		"point made ( int k ) { if ( k > 0 ) return k; return { 2, 2 }; }\n"
		"int returned ( ) { return made ( 3 ).sum ( ) + made ( 0 ).sum ( ) * 100; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using none = int32_t ( * ) ( );

		report.same ( reinterpret_cast < none > ( back_function ( program, "locals()" ) ) ( ), 145 + 4000, "[class.ctor] locals built by default, ( ), { }, = value and = { } pick their constructors; = with a double skips the explicit one" );
		report.same ( reinterpret_cast < none > ( back_function ( program, "members()" ) ) ( ), 89333, "[class.base.init] members are built from the initializer list, their default member initializers or their default constructors, in order" );
		report.same ( reinterpret_cast < none > ( back_function ( program, "conversions()" ) ) ( ), 44, "[over.ics.user] a converting constructor turns a value into an argument, and T ( ) and T { } make temporaries" );
		report.same ( reinterpret_cast < none > ( back_function ( program, "handed()" ) ) ( ), 4215 + 4000 + 50000, "a constructor hands its work to another, one is defined outside its class, and = default keeps default member initializers" );
		report.same ( reinterpret_cast < none > ( back_function ( program, "arrays()" ) ) ( ), 6, "every element of an array is built" );
		report.same ( reinterpret_cast < none > ( back_function ( program, "returned()" ) ) ( ), 6 + 2200, "return converts through a constructor, and return { } calls one" );

	}

	back_release ( program );
	conform_refused ( "struct needs { needs ( int ) { } };\nvoid f ( ) {\n\tneeds x;\n}\n", "no constructor of needs takes these arguments", 3, 8, report );
	conform_refused ( "struct p { int x; p ( ) : x ( 1 ), z ( 2 ) { } };\nvoid g ( ) {\n\tp one;\n}\n", "z is not a member of p", 1, 36, report );
	conform_refused ( "struct only { explicit only ( int ) { } };\nvoid f ( ) {\n\tonly o = 3;\n}\n", "is explicit, so = does not use it", 3, 7, report );

}

bool tests::conform_sequence ( const back_program& program, const char* function, int32_t argument, const int32_t* wanted, int32_t count, const char* what, check& report ) {

	using one_int = int32_t ( * ) ( int32_t );
	using none = int32_t ( * ) ( );

	one_int run = reinterpret_cast < one_int > ( back_function ( program, function ) );
	none reset = reinterpret_cast < none > ( back_function ( program, "reset()" ) );
	none length = reinterpret_cast < none > ( back_function ( program, "length()" ) );
	one_int at = reinterpret_cast < one_int > ( back_function ( program, "at(int)" ) );

	if ( !run || !reset || !length || !at )
		return report.expect ( false, "the test functions are found" );

	reset ( );
	run ( argument );

	stock::writer seen;
	bool same = length ( ) == count;

	for ( int32_t i = 0; i < length ( ); i++ ) {

		seen.number ( at ( i ) ).letter ( ' ' );
		same = same && i < count && at ( i ) == wanted [ i ];

	}

	return report.expect ( same, stock::writer ( ).add ( what ).add ( "; the order was " ).add ( seen.get ( ), seen.size ( ) ).get ( ) );

}

void tests::class_dtor_runs_in_reverse_order ( check& report ) {

	const char* letters =
		"int log [ 32 ];\n"
		"int count = 0;\n"
		"void note ( int v ) { log [ count++ ] = v; }\n"
		"int reset ( ) { count = 0; return 0; }\n"
		"int length ( ) { return count; }\n"
		"int at ( int i ) { return log [ i ]; }\n"
		"struct tracer { int id; tracer ( int i ) : id ( i ) { note ( i ); } ~tracer ( ) { note ( -id ); } };\n"
		"struct pair_of { tracer a; tracer b; pair_of ( ) : a ( 10 ), b ( 20 ) { } };\n"
		"struct outer { tracer inner { 30 }; ~outer ( ) { note ( 31 ); } };\n"
		"int scopes ( int k ) { { tracer a ( 1 ); tracer b ( 2 ); } { tracer c ( 3 ); } return k; }\n"
		"int returns ( int k ) { tracer a ( 1 ); if ( k > 0 ) { tracer b ( 2 ); return 5; } tracer c ( 3 ); return 7; }\n"
		"int loops ( int k ) { for ( int i = 0; i < 3; i++ ) { tracer t ( i + 1 ); if ( i == 1 ) continue; if ( i == 2 ) break; } return k; }\n"
		"int members ( int k ) { { pair_of p; } { outer o; } return k; }\n"
		"int temps ( int k ) { int v = tracer ( 5 ).id + k; note ( v ); return v; }\n"
		"tracer make ( int i ) { return tracer ( i ); }\n"
		"int returned ( int k ) { { tracer x = make ( 8 ); note ( 100 ); } return k; }\n"
		"int gotos ( int k ) { int n = 0; again: { tracer a ( 9 ); n++; if ( n < 2 ) goto again; } return k; }\n"
		"int arrays ( int k ) { { tracer many [ 2 ] = { 1, 2 }; } return k; }\n"
		"int explicit_call ( int k ) { tracer a ( 6 ); a.~tracer ( ); note ( 0 ); return k; }\n"
		"void take ( tracer t ) { note ( t.id * 10 ); }\n"
		"int passed ( int k ) { take ( tracer ( 4 ) ); note ( 1 ); return k; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		const int32_t scopes [ 6 ] = { 1, 2, -2, -1, 3, -3 };
		const int32_t returns_early [ 4 ] = { 1, 2, -2, -1 };
		const int32_t returns_late [ 4 ] = { 1, 3, -3, -1 };
		const int32_t loops [ 6 ] = { 1, -1, 2, -2, 3, -3 };
		const int32_t members [ 7 ] = { 10, 20, -20, -10, 30, 31, -30 };
		const int32_t temps [ 3 ] = { 5, -5, 7 };
		const int32_t returned [ 3 ] = { 8, 100, -8 };
		const int32_t gotos [ 4 ] = { 9, -9, 9, -9 };
		const int32_t arrays [ 4 ] = { 1, 2, -2, -1 };
		const int32_t explicit_call [ 4 ] = { 6, -6, 0, -6 };
		const int32_t passed [ 4 ] = { 4, 40, -4, 1 };

		conform_sequence ( program, "scopes(int)", 0, scopes, 6, "[class.dtor] objects are destroyed at the end of their block, last built first", report );
		conform_sequence ( program, "returns(int)", 1, returns_early, 4, "[stmt.jump] return destroys every object built so far", report );
		conform_sequence ( program, "returns(int)", 0, returns_late, 4, "and only those", report );
		conform_sequence ( program, "loops(int)", 0, loops, 6, "continue and break destroy the loop body's objects", report );
		conform_sequence ( program, "members(int)", 0, members, 7, "members are destroyed after the destructor's body, in reverse order", report );
		conform_sequence ( program, "temps(int)", 2, temps, 3, "[class.temporary] a temporary lives to the end of its full expression", report );
		conform_sequence ( program, "returned(int)", 0, returned, 3, "a returned object is not destroyed twice", report );
		conform_sequence ( program, "gotos(int)", 0, gotos, 4, "goto out of a block destroys what it leaves", report );
		conform_sequence ( program, "arrays(int)", 0, arrays, 4, "array elements are destroyed last first", report );
		conform_sequence ( program, "explicit_call(int)", 0, explicit_call, 4, "a destructor can be called by name", report );
		conform_sequence ( program, "passed(int)", 0, passed, 4, "a parameter is destroyed by the function that takes it, as on Windows", report );

	}

	back_release ( program );

}

void tests::class_copy_and_move_run_their_constructors ( check& report ) {

	const char* letters =
		"int log [ 32 ];\n"
		"int count = 0;\n"
		"void note ( int v ) { log [ count++ ] = v; }\n"
		"int reset ( ) { count = 0; return 0; }\n"
		"int length ( ) { return count; }\n"
		"int at ( int i ) { return log [ i ]; }\n"
		"struct counted {\n"
		"\tint id;\n"
		"\tcounted ( int i ) : id ( i ) { note ( i ); }\n"
		"\tcounted ( const counted& other ) : id ( other.id + 100 ) { note ( id ); }\n"
		"\tcounted ( counted&& other ) : id ( other.id + 200 ) { note ( id ); other.id = 0; }\n"
		"\tcounted& operator= ( const counted& other ) { id = other.id + 1000; note ( id ); return *this; }\n"
		"\t~counted ( ) { note ( -id ); }\n"
		"};\n"
		"struct box { counted c; int n = 1; };\n"
		"counted&& move_it ( counted& x ) { return static_cast < counted&& > ( x ); }\n"
		"void take ( counted c ) { note ( c.id * 10 ); }\n"
		"counted pass_back ( const counted& c ) { return c; }\n"
		"int copies ( int k ) { counted a ( 1 ); counted b ( a ); counted c = a; return k; }\n"
		"int moves ( int k ) { counted a ( 2 ); counted b ( move_it ( a ) ); return k; }\n"
		"int assigns ( int k ) { counted a ( 3 ); counted b ( 4 ); b = a; return k; }\n"
		"int boxes ( int k ) { box a { counted ( 5 ) }; box b = a; b = a; return k; }\n"
		"int passes ( int k ) { counted a ( 6 ); take ( a ); return k; }\n"
		"int returns ( int k ) { counted a ( 7 ); counted b = pass_back ( a ); return k; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		const int32_t copies [ 6 ] = { 1, 101, 101, -101, -101, -1 };
		const int32_t moves [ 4 ] = { 2, 202, -202, 0 };
		const int32_t assigns [ 5 ] = { 3, 4, 1003, -1003, -3 };
		const int32_t boxes [ 5 ] = { 5, 105, 1005, -1005, -5 };
		const int32_t passes [ 5 ] = { 6, 106, 1060, -106, -6 };
		const int32_t returns [ 4 ] = { 7, 107, -107, -7 };

		conform_sequence ( program, "copies(int)", 0, copies, 6, "[class.copy.ctor] T b ( a ) and T c = a run the copy constructor", report );
		conform_sequence ( program, "moves(int)", 0, moves, 4, "an rvalue reference picks the move constructor over the copy constructor", report );
		conform_sequence ( program, "assigns(int)", 0, assigns, 5, "[class.copy.assign] b = a runs operator=", report );
		conform_sequence ( program, "boxes(int)", 0, boxes, 5, "a class without its own copy and assignment copies and assigns member by member; a temporary member is built in place", report );
		conform_sequence ( program, "passes(int)", 0, passes, 5, "a value argument is a copy, destroyed by the callee", report );
		conform_sequence ( program, "returns(int)", 0, returns, 4, "returning through a reference copies once", report );

	}

	back_release ( program );

}

void tests::class_derived_holds_its_bases ( check& report ) {

	const char* letters =
		"int log [ 32 ];\n"
		"int count = 0;\n"
		"void note ( int v ) { log [ count++ ] = v; }\n"
		"int reset ( ) { count = 0; return 0; }\n"
		"int length ( ) { return count; }\n"
		"int at ( int i ) { return log [ i ]; }\n"
		"struct base { int a = 1; int get ( ) const { return a * 10; } int twice ( ) const { return get ( ) * 2; } };\n"
		"struct other { int b = 2; int more ( ) const { return b + 100; } };\n"
		"struct both : base, other { int c = 3; int sum ( ) const { return a + b + c + get ( ) + more ( ); } };\n"
		"int take_base ( const base& x ) { return x.a; }\n"
		"int take_other ( const other* p ) { return p ? p->b : -1; }\n"
		"int value_slice ( base x ) { return x.a * 1000; }\n"
		"int inherits ( int k ) { both v; v.a = 4; v.b = 5; return v.sum ( ) + take_base ( v ) * 1000 + take_other ( &v ) * 10000 + v.twice ( ) * 100000; }\n"
		"int null_other ( int k ) { both* p = nullptr; return take_other ( p ); }\n"
		"int slices ( int k ) { both v; v.a = 7; base b = v; return b.a + value_slice ( v ); }\n"
		"int down ( int k ) { both v; v.c = 9; other* p = &v; return static_cast < both* > ( p )->c; }\n"
		"struct tracer { int id; tracer ( int i ) : id ( i ) { note ( i ); } ~tracer ( ) { note ( -id ); } };\n"
		"struct parent { tracer p; parent ( ) : p ( 1 ) { note ( 2 ); } ~parent ( ) { note ( -2 ); } };\n"
		"struct child : parent { tracer c; child ( ) : parent ( ), c ( 3 ) { note ( 4 ); } ~child ( ) { note ( -4 ); } };\n"
		"struct implicit_child : parent { tracer d { 5 }; };\n"
		"int order ( int k ) { { child x; } return k; }\n"
		"int implicit_order ( int k ) { { implicit_child y; } return k; }\n"
		"struct empty_base { int f ( ) const { return 9; } };\n"
		"struct with_empty : empty_base { int x = 1; };\n"
		"struct other_empty { };\n"
		"struct two_empty : empty_base, other_empty { int x = 2; };\n"
		"struct empty_last : base, empty_base { };\n"
		"int sizes ( int k ) { return sizeof ( both ) * 100 + sizeof ( with_empty ) * 10 + with_empty ( ).f ( ); }\n"
		"int empties ( int k ) { two_empty v; empty_last w; char* start = reinterpret_cast < char* > ( &v ); char* last = reinterpret_cast < char* > ( &w ); return sizeof ( two_empty ) * 1000 + static_cast < int > ( reinterpret_cast < char* > ( static_cast < other_empty* > ( &v ) ) - start ) * 100 + static_cast < int > ( reinterpret_cast < char* > ( static_cast < empty_base* > ( &w ) ) - last ) * 10 + sizeof ( empty_last ); }\n";
	bool windows = os::system_now ( ) == os::system_kind::WINDOWS;
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "inherits(int)" ) ) ( 0 ), 8054157, "[class.derived] members of both bases are found and called through the derived class, which converts to either base" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "null_other(int)" ) ) ( 0 ), -1, "[conv.ptr] a null pointer stays null when it converts to a base that is not first" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "slices(int)" ) ) ( 0 ), 7007, "a base is copied out of a derived object" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "down(int)" ) ) ( 0 ), 9, "[expr.static.cast] static_cast goes back down to the derived class" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "sizes(int)" ) ) ( 0 ), 1249, "bases are laid out first and an empty base takes no room, as clang and MSVC do" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "empties(int)" ) ) ( 0 ), windows ? 8144 : 4004, "an empty base sits where the bases before it end, or at the start on Linux, where one of another class shares its place" );

		const int32_t order [ 8 ] = { 1, 2, 3, 4, -4, -3, -2, -1 };
		const int32_t implicit_order [ 6 ] = { 1, 2, 5, -5, -2, -1 };

		conform_sequence ( program, "order(int)", 0, order, 8, "[class.base.init] bases are built before members and destroyed after them", report );
		conform_sequence ( program, "implicit_order(int)", 0, implicit_order, 6, "and so are they by a class without constructors of its own", report );

	}

	back_release ( program );

}

void tests::class_virtual_bases_are_shared ( check& report ) {

	const char* letters =
		"int log [ 32 ];\n"
		"int count = 0;\n"
		"void note ( int v ) { log [ count++ ] = v; }\n"
		"int reset ( ) { count = 0; return 0; }\n"
		"int length ( ) { return count; }\n"
		"int at ( int i ) { return log [ i ]; }\n"
		"char heap [ 512 ];\n"
		"int frees = 0;\n"
		"void* operator new ( decltype ( sizeof ( 0 ) ) size ) { return heap; }\n"
		"void operator delete ( void* p ) noexcept { frees += p == heap ? 1 : 100; }\n"
		"struct top { int v = 1; top ( ) { note ( 1 ); } top ( int k ) : v ( k ) { note ( k ); } ~top ( ) { note ( -1 ); } int twice ( ) const { return v * 2; } };\n"
		"struct left : virtual top { int l = 2; left ( ) : top ( 50 ) { note ( 2 ); } ~left ( ) { note ( -2 ); } };\n"
		"struct right : virtual top { int r = 3; right ( ) { note ( 3 ); } ~right ( ) { note ( -3 ); } };\n"
		"struct bottom : left, right { int b = 4; bottom ( ) : top ( 7 ) { note ( 4 ); } ~bottom ( ) { note ( -4 ); } };\n"
		"int order ( int k ) { { bottom b; } return k; }\n"
		"int shared ( int k ) { bottom b; left& l = b; right& r = b; l.v = 9; top* a = &l; top* c = &r; return r.v * 100 + b.v * 10 + ( a == c ); }\n"
		"int alone ( int k ) { left x; return x.v + x.twice ( ) * 100; }\n"
		"int null_up ( int k ) { left* p = nullptr; top* q = p; return q == nullptr ? 1 : 0; }\n"
		"int sizes ( int k ) { return sizeof ( left ) * 100 + sizeof ( bottom ); }\n"
		"struct shape { virtual int area ( ) const { return 1; } virtual ~shape ( ) { note ( -10 ); } };\n"
		"struct square : virtual shape { int s = 3; int area ( ) const override { return s * s; } };\n"
		"struct named : virtual shape { int id ( ) const { return 5; } };\n"
		"struct both : square, named { int extra = 2; };\n"
		"struct counter : virtual shape { int area ( ) const override { return 42; } };\n"
		"int through ( const shape& x ) { return x.area ( ); }\n"
		"int calls ( int k ) { both v; named& n = v; shape& s = n; counter c; shape* p = &c; return v.area ( ) * 10000 + through ( v ) * 1000 + s.area ( ) * 100 + v.id ( ) * 10 + ( p->area ( ) == 42 ); }\n"
		"int deletes ( int k ) { frees = 0; shape* p = new both; int a = p->area ( ); delete p; return a * 10 + frees; }\n"
		"int shape_sizes ( int k ) { return sizeof ( square ) * 100 + sizeof ( both ); }\n"
		"struct base_value { int x = 5; };\n"
		"struct mid : virtual base_value { int m = 6; };\n"
		"struct low : mid { int z = 7; };\n"
		"low global_low;\n"
		"int global_read ( int k ) { base_value& b = global_low; mid& m = global_low; return b.x * 100 + m.m * 10 + global_low.z + k; }\n"
		"int copies ( int k ) { low a; a.x = 8; a.m = 9; low c = a; base_value& b = c; return b.x * 10 + c.m; }\n"
		"int sliced ( int k ) { low a; a.x = 3; mid m2 = a; base_value& b = m2; return b.x * 100 + static_cast < int > ( sizeof ( m2 ) ); }\n"
		"int assigned ( int k ) { low a; low c; a.x = 4; a.z = 2; c = a; return c.x * 10 + c.z; }\n";
	bool windows = os::system_now ( ) == os::system_kind::WINDOWS;
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		const int32_t order [ 8 ] = { 7, 2, 3, 4, -4, -3, -2, -1 };

		conform_sequence ( program, "order(int)", 0, order, 8, "[class.base.init] the most derived class builds its virtual base once, first, with its own initializer, and destroys it last", report );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "shared(int)" ) ) ( 0 ), 991, "[class.mi] both paths reach the one virtual base" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "alone(int)" ) ) ( 0 ), 10050, "a class built on its own uses its own initializer for the virtual base, and its member functions work" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "null_up(int)" ) ) ( 0 ), 1, "[conv.ptr] a null pointer stays null on its way to a virtual base" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "sizes(int)" ) ) ( 0 ), windows ? 2448 : 1640, "a class with virtual bases holds a pointer to its offset table and the virtual bases at its end, which start in its padding on Linux" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "calls(int)" ) ) ( 0 ), 99951, "[class.virtual] calls through a virtual base reach the overrider in another base or in the class" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "deletes(int)" ) ) ( 0 ), 91, "[expr.delete] deleting through a virtual base frees the whole object once" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "shape_sizes(int)" ) ) ( 0 ), windows ? 2440 : 1632, "a virtual base with virtual functions keeps its table pointer inside it, and on Linux shares the one of the class" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "global_read(int)" ) ) ( 1 ), 568, "a global with a virtual base gets its offset table and its values without code at load" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "copies(int)" ) ) ( 0 ), 89, "a copy copies the virtual base once and keeps its own offset table" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "sliced(int)" ) ) ( 0 ), windows ? 324 : 316, "a copy out of a more derived object finds the virtual base through that object's table" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "assigned(int)" ) ) ( 0 ), 42, "assignment reaches the virtual base too" );

	}

	back_release ( program );
	conform_refused ( "struct v { virtual int f ( ) { return 1; } };\nstruct d : virtual v { d ( ) { } int f ( ) override { return 2; } };\n", "a class with its own constructor or destructor cannot override a function of a virtual base yet", 2, 38, report );
	conform_refused ( "struct a { int x; };\nstruct b : virtual a { };\nb* g ( a* p ) { return static_cast < b* > ( p ); }\n", "a cast cannot go down from a virtual base", 3, 24, report );

}

void tests::expr_conditional_reads_only_its_branch ( check& report ) {

	const char* letters =
		"struct holder { int value = 5; };\n"
		"int field ( const holder* p ) { return p ? p->value : -1; }\n"
		"int deref ( const int* p ) { return p ? *p : -2; }\n"
		"int other_side ( const int* p ) { return !p ? -3 : *p + 1; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using from_holder = int32_t ( * ) ( const void* );
		using from_int = int32_t ( * ) ( const int32_t* );
		int32_t seven = 7;
		int32_t box = 5;

		report.same ( reinterpret_cast < from_holder > ( back_function ( program, "field(const holder*)" ) ) ( nullptr ), -1, "[expr.cond] p ? p->value : -1 does not read through a null p" );
		report.same ( reinterpret_cast < from_holder > ( back_function ( program, "field(const holder*)" ) ) ( &box ), 5, "and reads it when p is set" );
		report.same ( reinterpret_cast < from_int > ( back_function ( program, "deref(const int*)" ) ) ( nullptr ), -2, "the same for *p" );
		report.same ( reinterpret_cast < from_int > ( back_function ( program, "other_side(const int*)" ) ) ( &seven ), 8, "and for a load in the second branch" );

	}

	back_release ( program );

}

void tests::expr_conditional_joins_pointer_qualifiers ( check& report ) {

	const char* letters =
		"template < class a, class b > constexpr bool same = false;\n"
		"template < class a > constexpr bool same < a, a > = true;\n"
		"template < class wanted, class given > int is ( given ) { return same < given, wanted > ? 1 : 0; }\n"
		"int joins ( int first ) {\n\tint x = 7;\n\tint* p = &x;\n\tconst int* q = &x;\n\tvolatile int* w = &x;\n\tint** d = &p;\n\tconst int** e = &q;\n\tvolatile int** f = &w;\n\tint*** g = &d;\n\tint* const* a = &p;\n\tconst int* const* b = &q;\n\tconst int* const* const* h = &b;\n"
		"\tint right = is < const int* > ( first ? p : q );\n"
		"\tright += is < const int* const* > ( first ? a : b ) * 2;\n"
		"\tright += is < const int* const* > ( first ? d : e ) * 4;\n"
		"\tright += is < const volatile int* const* > ( first ? e : f ) * 8;\n"
		"\tright += is < const int* const* const* > ( first ? g : h ) * 16;\n"
		"\treturn right + **( first ? a : b );\n}\n";
	back_program program;

	if ( back_build ( letters, program, report ) )
		report.same ( reinterpret_cast < int32_t ( * ) ( int32_t ) > ( back_function ( program, "joins(int)" ) ) ( 1 ), 38, "[conv.qual] a level that gains const makes every pointer above it const" );

	back_release ( program );

}
void tests::class_virtual_calls_reach_the_final_overrider ( check& report ) {

	const char* letters =
		"int log [ 32 ];\n"
		"int count = 0;\n"
		"void note ( int v ) { log [ count++ ] = v; }\n"
		"int reset ( ) { count = 0; return 0; }\n"
		"int length ( ) { return count; }\n"
		"int at ( int i ) { return log [ i ]; }\n"
		"struct shape { virtual ~shape ( ) { note ( -1 ); } virtual int area ( ) const { return 0; } virtual int sides ( ) const = 0; int describe ( ) const { return area ( ) * 10 + sides ( ); } };\n"
		"struct square : shape { int s; square ( int k ) : s ( k ) { } ~square ( ) { note ( -2 ); } int area ( ) const override { return s * s; } int sides ( ) const override { return 4; } };\n"
		"struct tri : shape { int sides ( ) const { return 3; } };\n"
		"struct big_square : square { big_square ( ) : square ( 10 ) { } int area ( ) const override { return square::area ( ) + 1; } };\n"
		"int through ( const shape& s ) { return s.describe ( ); }\n"
		"int via_pointer ( shape* p ) { return p->area ( ); }\n"
		"int virtuals ( int k ) { square a ( 3 ); tri b; big_square c; return through ( a ) * 10000 + through ( b ) * 100 + via_pointer ( &c ); }\n"
		"int dtors ( int k ) { { square a ( 2 ); } return k; }\n"
		"int sizes ( int k ) { return sizeof ( shape ) * 100 + sizeof ( square ); }\n"
		"struct counter_base { virtual int get ( ) const { return 1; } };\n"
		"counter_base global_one;\n"
		"int global_call ( int k ) { return global_one.get ( ) + k; }\n"
		"int copied ( int k ) { square a ( 5 ); shape& r = a; square b = a; return b.area ( ) + r.area ( ); }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "virtuals(int)" ) ) ( 0 ), 940401, "[class.virtual] calls through a base reach the final overrider, also without the virtual keyword, and Base::f ( ) calls that one" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "sizes(int)" ) ) ( 0 ), 816, "a class with virtual functions holds a table pointer first, as MSVC lays it out" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "global_call(int)" ) ) ( 5 ), 6, "a global object with virtual functions gets its table without code at load" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "copied(int)" ) ) ( 0 ), 50, "a copy keeps working virtual calls" );

		const int32_t dtors [ 2 ] = { -2, -1 };

		conform_sequence ( program, "dtors(int)", 0, dtors, 2, "a virtual destructor runs the derived destructor, then the base one", report );

		int32_t freed = code::ir_symbol_find_shown ( program.unit->module, "operator delete(void*)", 22 );

		report.expect ( freed >= 0 && !program.unit->module.symbols [ freed ].firm && program.unit->module.symbols [ freed ].fallback >= 0, "the deleting destructor names operator delete weakly, so a module that never deletes links without one" );

	}

	back_release ( program );

}

void tests::class_overriders_may_return_a_derived_class ( check& report ) {

	language_runs ( R"(
		struct first { int f = 1; virtual first* self ( ) { return this; } virtual int last ( ) { return 5; } };
		struct other { int o = 2; virtual int kind ( ) { return 6; } };
		struct near : first { int n = 3; near* self ( ) override { return this; } };
		struct far : other, first { int z = 4; far* self ( ) override { return z == 0 ? nullptr : this; } int last ( ) override { return 7; } };
		struct farther : far { int m = 8; farther* self ( ) override { return z == 0 ? nullptr : this; } };
		struct again : far { far* self ( ) override { return this; } };
		struct maker { int u = 9; virtual other* make ( ) { return nullptr; } virtual int last ( ) { return 10; } };
		struct both : maker, other { int k = 11; both* make ( ) override { return this; } int last ( ) override { return 12; } };
		struct shared : virtual other { int s = 13; };
		struct giver { virtual other& give ( ) = 0; };
		struct holder : giver { shared held; shared& give ( ) override { return held; } };

		int failed ( ) {

			near a; far b; farther c; again d; both e; holder f;
			first* starts [ ] = { &a, &b, &c, &d };
			maker* made = &e;
			giver* gives = &f;
			far* middle = &c;

			for ( first* one : starts )
				if ( one->self ( ) != one || one->self ( )->f != 1 )
					return 1;

			if ( a.self ( )->n != 3 || b.self ( )->z != 4 || c.self ( )->m != 8 || middle->self ( ) != middle || d.self ( )->z != 4 )
				return 2;

			if ( starts [ 1 ]->last ( ) != 7 || made->last ( ) != 12 || made->make ( ) != static_cast < other* > ( &e ) || made->make ( )->o != 2 || e.make ( )->k != 11 )
				return 3;

			if ( gives->give ( ).o != 2 || gives->give ( ).kind ( ) != 6 || f.give ( ).s != 13 )
				return 4;

			b.z = 0;
			c.z = 0;

			return starts [ 1 ]->self ( ) == nullptr && starts [ 2 ]->self ( ) == nullptr && middle->self ( ) == nullptr ? 0 : 5;

		}
	)", "[class.virtual] a result of a derived class is moved to the base the caller knows, and a null pointer stays null", report );

	conform_refused ( "struct a { virtual int f ( ); };\nstruct b : a { long f ( ); };\n", "this function overrides one of a base and returns something the base's result cannot be made from", 2, 21, report );

}

void tests::class_defaulted_copies_do_not_move ( check& report ) {

	language_runs ( R"(
		struct part {
			int copies = 0;
			int moves = 0;
			part ( ) = default;
			part ( const part& o ) : copies ( o.copies + 1 ), moves ( o.moves ) { }
			part ( part&& o ) : copies ( o.copies ), moves ( o.moves + 1 ) { o.copies = -1; }
			part& operator = ( const part& o ) { copies = o.copies + 1; moves = o.moves; return *this; }
			part& operator = ( part&& o ) { copies = o.copies; moves = o.moves + 1; o.copies = -1; return *this; }
			bool is ( int c, int m ) const { return copies == c && moves == m; }
		};
		struct only { part p; only ( ) = default; only ( const only& ) = default; only& operator = ( const only& ) = default; };
		struct ends { part p; ends ( ) = default; ~ends ( ) { } };
		struct sticky { sticky ( ) = default; sticky ( const sticky& ) { } sticky ( sticky&& ) = delete; };
		struct mixed { part p; sticky s; };
		struct plain { part p; };
		struct said { part p; said ( ) = default; said ( said&& ) = default; said& operator = ( said&& ) = default; };
		struct deep : said { said t [ 2 ]; };
		template < class T > T&& moved ( T& a ) { return static_cast < T&& > ( a ); }

		int failed ( ) {

			only a, b ( moved ( a ) );
			ends c, d ( moved ( c ) );
			mixed e, f ( moved ( e ) );
			plain g, h ( moved ( g ) );
			said i, j ( moved ( i ) );
			deep k, l ( moved ( k ) );

			if ( !b.p.is ( 1, 0 ) || !d.p.is ( 1, 0 ) || !f.p.is ( 1, 0 ) )
				return 1;

			if ( !a.p.is ( 0, 0 ) || !c.p.is ( 0, 0 ) || !e.p.is ( 0, 0 ) || !g.p.is ( -1, 0 ) || !i.p.is ( -1, 0 ) )
				return 5;

			if ( !h.p.is ( 0, 1 ) || !j.p.is ( 0, 1 ) || !l.p.is ( 0, 1 ) || !l.t [ 1 ].p.is ( 0, 1 ) )
				return 2;

			g.p.copies = 0;
			i.p.copies = 0;
			k.p.copies = 0;
			k.t [ 1 ].p.copies = 0;

			b = moved ( a );
			d = moved ( c );
			h = moved ( g );
			j = moved ( i );
			l = moved ( k );

			if ( !b.p.is ( 1, 0 ) || !d.p.is ( 1, 0 ) || !a.p.is ( 0, 0 ) || !c.p.is ( 0, 0 ) )
				return 3;

			return h.p.is ( 0, 1 ) && j.p.is ( 0, 1 ) && l.p.is ( 0, 1 ) && l.t [ 1 ].p.is ( 0, 1 ) ? 0 : 4;

		}
	)", "[class.copy.ctor] a defaulted copy copies the members of a value that could be moved, and so does a class whose own move is missing or deleted", report );

}

void tests::class_a_declared_move_takes_the_copies_away ( check& report ) {

	language_runs ( R"(
		template < class T > concept copied_to = requires ( T& a, const T& b ) { a = b; };
		template < class T > concept moved_to = requires ( T& a, T&& b ) { a = static_cast < T&& > ( b ); };
		struct assigns { assigns& operator = ( assigns&& ); };
		struct builds { builds ( builds&& ); };
		struct holds { assigns m; };
		struct below : builds { };
		struct refers { int&& r; };
		union either { int a; builds b; };

		static_assert ( !copied_to < assigns > && moved_to < assigns > && !copied_to < holds > && moved_to < holds > );
		static_assert ( !copied_to < builds > && !moved_to < builds > && !copied_to < below > && !moved_to < below > && !copied_to < either > );
		static_assert ( !__is_constructible ( assigns, const assigns& ) && !__is_constructible ( refers, const refers& ) && __is_constructible ( refers, refers&& ) );

		int failed ( ) { return 0; }
	)", "[class.copy.assign] concepts see that a declared move removes the copies", report );

	conform_refused ( "struct a { a& operator = ( a&& ); };\nvoid f ( a& x, a& y ) {\n\tx = y;\n}\n", "a cannot be assigned from this: it declares only a move assignment, so it has no copy assignment", 3, 4, report );
	conform_refused ( "struct a { a ( a&& ); };\nvoid f ( a& x, a& y ) {\n\tx = y;\n}\n", "a cannot be assigned: it declares a move constructor, so it has no assignment of its own", 3, 4, report );
	conform_refused ( "struct a { a ( a&& ); };\nstruct b { a m; };\nvoid f ( b& x, b& y ) {\n\tx = y;\n}\n", "b cannot be assigned: one of its bases or members cannot be", 4, 4, report );

}

void tests::class_windows_tables_hold_what_cl_puts_there ( check& report ) {

	const char* letters = R"(
		struct a { int x; virtual void first ( ); virtual a* self ( ); virtual void last ( ); };
		struct p { int w; virtual void q ( ); };
		struct c : p, a { int z; c* self ( ) override; };
		struct e : c { int m; e* self ( ) override; };
		struct g : c { int o; c* self ( ) override; };
		struct z { int v; virtual ~z ( ); };
		struct h : p, z { int k; };
		c cc; e ee; g gg; h hh;
	)";
	const char* const tables [ ] [ 2 ] = {
		{ "??_7c@@6Ba@@@", "?first@a@@UEAAXXZ ?self@c@@QEAAPEAUa@@XZ ?last@a@@UEAAXXZ ?self@c@@UEAAPEAU1@XZ" },
		{ "??_7e@@6Ba@@@", "?first@a@@UEAAXXZ ?self@e@@QEAAPEAUa@@XZ ?last@a@@UEAAXXZ ?self@e@@QEAAPEAUc@@XZ ?self@e@@UEAAPEAU1@XZ" },
		{ "??_7g@@6Ba@@@", "?first@a@@UEAAXXZ ?self@g@@QEAAPEAUa@@XZ ?last@a@@UEAAXXZ ?self@g@@UEAAPEAUc@@XZ" },
		{ "??_7h@@6Bz@@@", "??_Eh@@WBA@EAAPEAXI@Z" }
	};
	code::coff_object made;

	if ( !link_compile ( letters, "tables.cpp", made, report ) )
		return;

	for ( const auto& table : tables ) {

		stock::writer got;

		system_layout_table ( made, table [ 0 ], got );
		report.expect ( stock::equal ( got.get ( ), table [ 1 ] ), stock::writer ( ).add ( table [ 0 ] ).add ( " is " ).add ( got.get ( ) ).get ( ) );

	}

}

void tests::class_virtual_calls_reach_every_base ( check& report ) {

	const char* letters =
		"int log [ 32 ];\n"
		"int count = 0;\n"
		"void note ( int v ) { log [ count++ ] = v; }\n"
		"int reset ( ) { count = 0; return 0; }\n"
		"int length ( ) { return count; }\n"
		"int at ( int i ) { return log [ i ]; }\n"
		"char heap [ 256 ];\n"
		"int frees = 0;\n"
		"void* operator new ( decltype ( sizeof ( 0 ) ) size ) { return heap; }\n"
		"void operator delete ( void* p ) noexcept { frees += p == heap ? 1 : 100; }\n"
		"struct left { int l = 1; virtual ~left ( ) { note ( -1 ); } virtual int name ( ) const { return 1; } };\n"
		"struct right { int r = 2; virtual ~right ( ) { note ( -2 ); } virtual int size ( ) const { return r; } virtual int other ( ) const { return 7; } };\n"
		"struct both : left, right { int b = 3; ~both ( ) { note ( -3 ); } int name ( ) const override { return 10 + b; } int size ( ) const override { return r * 100 + b; } };\n"
		"struct more : both { int size ( ) const override { return 5000 + b; } };\n"
		"struct plain { int p = 9; };\n"
		"struct late : plain, right { int size ( ) const override { return 40 + p; } };\n"
		"int via_right ( const right& x ) { return x.size ( ); }\n"
		"int via_left ( const left* p ) { return p->name ( ); }\n"
		"int dispatch ( int k ) { both v; v.b = k; return via_right ( v ) * 10000 + via_left ( &v ) * 100 + v.other ( ); }\n"
		"int deeper ( int k ) { more m; right* p = &m; both* q = &m; return p->size ( ) * 10 + ( q->size ( ) == 5003 ); }\n"
		"int first_plain ( int k ) { late x; right* p = &x; return p->size ( ) + x.size ( ) * 100; }\n"
		"int late_order ( int k ) { late x; char* start = reinterpret_cast < char* > ( &x ); return static_cast < int > ( reinterpret_cast < char* > ( static_cast < plain* > ( &x ) ) - start ) * 100 + static_cast < int > ( reinterpret_cast < char* > ( static_cast < right* > ( &x ) ) - start ); }\n"
		"int deletes ( int k ) { frees = 0; right* p = new both; int s = p->size ( ); delete p; return s * 10 + frees; }\n"
		"int stack ( int k ) { { both v; } return k; }\n"
		"int sizes ( int k ) { return sizeof ( both ) * 10000 + sizeof ( more ) * 100 + sizeof ( late ); }\n"
		"both global_both;\n"
		"int global_call ( int k ) { right& r = global_both; return r.size ( ) + k; }\n"
		"int copied ( int k ) { both a; a.b = 8; both c = a; right& r = c; return r.size ( ); }\n";
	bool windows = os::system_now ( ) == os::system_kind::WINDOWS;
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "dispatch(int)" ) ) ( 4 ), 2041407, "[class.virtual] a function a second base declares reaches the derived overrider through that base, and its own functions still work" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "deeper(int)" ) ) ( 0 ), 50031, "a class further down overrides it again, through either base" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "first_plain(int)" ) ) ( 0 ), 4949, "a first base without virtual functions leaves the table to the second" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "late_order(int)" ) ) ( 0 ), windows ? 1600 : 1200, "which moves to the front and shares its table pointer with the class, with the first one after it" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "deletes(int)" ) ) ( 0 ), 2031, "[expr.delete] deleting through the second base frees the start of the whole object once" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "sizes(int)" ) ) ( 0 ), windows ? 404024 : 323216, "each base with virtual functions keeps its own table pointer" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "global_call(int)" ) ) ( 5 ), 208, "a global object gets both tables without code at load" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "copied(int)" ) ) ( 0 ), 208, "a copy keeps the second table" );

		const int32_t destroyed [ 3 ] = { -3, -2, -1 };

		conform_sequence ( program, "deletes(int)", 0, destroyed, 3, "and runs every destructor, derived first", report );
		conform_sequence ( program, "stack(int)", 0, destroyed, 3, "an object on the stack runs them in the same order", report );

	}

	back_release ( program );
	conform_refused ( "struct a { int x; };\nstruct s { virtual int f ( ) = 0; };\nstruct d : a, s { };\nvoid g ( ) { d* p = new d; }\n", "new cannot make a d: it has pure virtual functions", 4, 25, report );

}

void tests::expr_new_and_delete_build_and_free_objects ( check& report ) {

	const char* letters =
		"char heap [ 8192 ];\n"
		"unsigned long long used = 0;\n"
		"unsigned long long last_size = 0;\n"
		"int frees = 0;\n"
		"int log [ 64 ];\n"
		"int count = 0;\n"
		"void note ( int v ) { if ( count < 64 ) log [ count++ ] = v; }\n"
		"int reset ( ) { count = 0; return 0; }\n"
		"int length ( ) { return count; }\n"
		"int at ( int i ) { return log [ i ]; }\n"
		"void* take ( unsigned long long size ) { void* p = heap + used; used += ( size + 15 ) / 16 * 16; last_size = size; return p; }\n"
		"void* operator new ( decltype ( sizeof ( 0 ) ) size ) { return take ( size ); }\n"
		"void* operator new[] ( decltype ( sizeof ( 0 ) ) size ) { return take ( size ); }\n"
		"void operator delete ( void* p ) noexcept { frees++; }\n"
		"void operator delete[] ( void* p ) noexcept { frees += 10; }\n"
		"inline void* operator new ( decltype ( sizeof ( 0 ) ), void* where ) noexcept { return where; }\n"
		"struct item { int v; item ( ) : v ( 7 ) { note ( 1 ); } item ( int k ) : v ( k ) { note ( k ); } ~item ( ) { note ( -v ); } };\n"
		"struct base { virtual ~base ( ) { note ( -100 ); } virtual int get ( ) const { return 1; } };\n"
		"struct derived : base { item inner; derived ( ) : inner ( 50 ) { } ~derived ( ) { note ( -200 ); } int get ( ) const override { return 2; } };\n"
		"struct pooled { int a; static void* operator new ( decltype ( sizeof ( 0 ) ) size ) { note ( 900 ); return heap + 4096; } void operator delete ( void* p ) { note ( 901 ); } };\n"
		"struct refusing { int a; void* operator new ( decltype ( sizeof ( 0 ) ) size ) noexcept { return nullptr; } refusing ( ) : a ( 1 ) { note ( 77 ); } };\n"
		"int scalars ( int k ) { int f = frees; int* p = new int ( k ); int* q = new int ( ); int r = *p * 10 + *q; delete p; delete q; return r * 100 + frees - f; }\n"
		"int objects ( int k ) { item* a = new item ( k ); item* b = new item; int sum = a->v + b->v; delete a; delete b; return sum; }\n"
		"int arrays ( int k ) { int f = frees; item* many = new item [ 3 ]; int size = static_cast < int > ( last_size ); int stored = static_cast < int > ( reinterpret_cast < unsigned long long* > ( many ) [ -1 ] ); delete [ ] many; return size * 100 + stored * 10 + ( frees - f ) / 10; }\n"
		"int numbers ( int k ) { int f = frees; int* zeros = new int [ k ] ( ); int size = static_cast < int > ( last_size ); int* listed = new int [ k ] { 4, 5 }; int sum = 0; for ( int i = 0; i < k; i++ ) sum += zeros [ i ] + listed [ i ]; delete [ ] zeros; delete [ ] listed; return sum * 1000 + size * 10 + ( frees - f ) / 10; }\n"
		"int built ( int k ) { item* row = new item [ k ]; int sum = 0; for ( int i = 0; i < k; i++ ) sum += row [ i ].v; delete [ ] row; return sum; }\n"
		"int virtuals ( int k ) { int f = frees; base* p = new derived; int g = p->get ( ); delete p; return g * 10 + frees - f; }\n"
		"int pools ( int k ) { int f = frees; pooled* x = new pooled; int at_pool = reinterpret_cast < char* > ( x ) == heap + 4096; delete x; pooled* y = ::new pooled; ::delete y; return at_pool * 10 + frees - f; }\n"
		"int refused ( int k ) { refusing* r = new refusing; return r == nullptr ? 1 : 0; }\n"
		"int placed ( int k ) { int f = frees; char buffer [ 64 ]; item* i = new ( buffer ) item ( 9 ); int same = reinterpret_cast < char* > ( i ) == buffer; i->~item ( ); base* b = new ( buffer ) derived; b->~base ( ); return same + ( frees - f ) * 10; }\n"
		"int deduced ( int k ) { auto p = new auto ( 2.5 ); int r = static_cast < int > ( *p * 2.0 ); delete p; return r; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "scalars(int)" ) ) ( 6 ), 6002, "[expr.new] new int ( k ) sets the value, new int ( ) sets zero, and delete calls operator delete for each" );

		const int32_t objects [ 4 ] = { 5, 1, -5, -7 };
		const int32_t arrays [ 6 ] = { 1, 1, 1, -7, -7, -7 };
		const int32_t virtuals [ 4 ] = { 50, -200, -50, -100 };
		const int32_t pools [ 2 ] = { 900, 901 };
		const int32_t placed [ 6 ] = { 9, -9, 50, -200, -50, -100 };

		conform_sequence ( program, "objects(int)", 5, objects, 4, "new runs the constructor the initializer picks and delete runs the destructor", report );
		conform_sequence ( program, "arrays(int)", 0, arrays, 6, "new [ ] builds each element in order and delete [ ] destroys them last first", report );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "arrays(int)" ) ) ( 0 ), 2031, "an array of a class with a destructor carries its length in 8 bytes before the first element, and delete [ ] uses operator delete [ ]" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "numbers(int)" ) ) ( 4 ), 9162, "new int [ n ] ( ) zeroes n values, { 4, 5 } sets the first two and zeroes the rest, with no length stored" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "built(int)" ) ) ( 5 ), 35, "a length known only at run time builds every element" );
		conform_sequence ( program, "virtuals(int)", 0, virtuals, 4, "[expr.delete] deleting through a base with a virtual destructor destroys the whole derived object", report );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "virtuals(int)" ) ) ( 0 ), 21, "and frees it once through the deleting destructor in the table" );
		conform_sequence ( program, "pools(int)", 0, pools, 2, "[class.free] a class's own operator new and delete are used, and ::new and ::delete skip them", report );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "pools(int)" ) ) ( 0 ), 11, "the class's operator new chose the address" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "refused(int)" ) ) ( 0 ), 1, "a noexcept operator new that returns null skips the constructor and new gives null" );
		conform_sequence ( program, "refused(int)", 0, nullptr, 0, "the constructor does not run", report );
		conform_sequence ( program, "placed(int)", 0, placed, 6, "placement new builds in the given storage and an explicit virtual destructor call destroys without freeing", report );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "placed(int)" ) ) ( 0 ), 1, "placement new returns the storage it was given" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "deduced(int)" ) ) ( 0 ), 5, "new auto ( 2.5 ) makes a double" );

	}

	back_release ( program );

	conform_refused ( "int* global = new int;\n", "no code runs when a module loads: the initializer leaves an object from new that nothing deletes", 1, 6, report );
	conform_refused ( "struct shape { virtual int area ( ) = 0; };\nvoid g ( ) { shape* p = new shape; }\n", "new cannot make a shape: it has pure virtual functions", 2, 29, report );
	conform_refused ( "void g ( void* p ) { delete p; }\n", "delete cannot run a destructor through void*", 1, 29, report );
	conform_refused ( "void g ( ) { int* p = new int [ -1 ]; }\n", "the length of an array made by new is negative", 1, 27, report );
	conform_refused ( "void g ( int k ) { delete k; }\n", "delete needs a pointer", 1, 27, report );

}

void tests::class_static_members_live_once ( check& report ) {

	const char* letters =
		"struct counter { static int made; static const int limit = 5; static constexpr int table [ 3 ] = { 2, 4, 6 }; inline static int seen = 7; int id; counter ( ) : id ( made ) { made++; } static int total ( ) { return made + seen; } };\n"
		"int counter::made = 10;\n"
		"struct late { static const int value; }; inline const int late::value = 3;\n"
		"const int counter::limit;\n"
		"namespace outer { struct holder { static constexpr auto scale = 2.5; static constexpr const char* name = \"holder\"; }; }\n"
		"constexpr auto doubled = counter::limit * 2;\n"
		"int statics ( int k ) { counter a; counter b; return counter::made * 100 + b.id; }\n"
		"int constants ( int k ) { int sized [ counter::limit ]; return static_cast < int > ( sizeof ( sized ) / sizeof ( int ) ) * 100 + counter::table [ k ] * 10 + doubled; }\n"
		"int through ( int k ) { counter c; return c.seen * 1000 + c.total ( ) - counter::made; }\n"
		"double scaled ( double x ) { return x * outer::holder::scale; }\n"
		"int first ( int k ) { return outer::holder::name [ k ]; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );
		using one_double = double ( * ) ( double );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "statics(int)" ) ) ( 0 ), 1211, "[class.static.data] a static data member defined outside its class is one object every instance shares" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "constants(int)" ) ) ( 1 ), 550, "a static const member set in the class is a constant, and constexpr arrays and auto globals take their values" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "through(int)" ) ) ( 0 ), 7007, "static members are found through objects and from static member functions" );
		report.expect ( reinterpret_cast < one_double > ( back_function ( program, "scaled(double)" ) ) ( 2.0 ) == 5.0, "a static constexpr auto member takes the type of its value" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "first(int)" ) ) ( 0 ), 104, "a static member of a class in a namespace holds a string" );

		int32_t seen = code::ir_symbol_find_shown ( program.unit->module, "counter::seen", 13 );
		int32_t made = code::ir_symbol_find_shown ( program.unit->module, "counter::made", 13 );
		int32_t late = code::ir_symbol_find_shown ( program.unit->module, "late::value", 11 );

		report.expect ( seen >= 0 && program.unit->module.symbols [ seen ].shared && made >= 0 && !program.unit->module.symbols [ made ].shared && !program.unit->module.symbols [ made ].local, "an inline static member is shared across units, and a static member defined outside its class has one external definition" );
		report.expect ( late >= 0 && program.unit->module.symbols [ late ].shared, "[dcl.inline] a static member defined inline outside its class is shared too" );

	}

	back_release ( program );

	conform_refused ( "struct a { static int n; };\nint a::n = 1;\nint a::n = 2;\n", "n is defined twice", 3, 8, report );

}

void tests::class_conv_functions_convert_objects ( check& report ) {

	const char* letters =
		"struct meters { int v; meters ( int k ) : v ( k ) { } operator int ( ) const { return v; } explicit operator bool ( ) const { return v != 0; } };\n"
		"struct handle { int* p; operator int* ( ) const { return p; } };\n"
		"struct wrapper { double d; operator double ( ) const; };\n"
		"wrapper::operator double ( ) const { return d * 2.0; }\n"
		"struct derived_meters : meters { derived_meters ( ) : meters ( 9 ) { } };\n"
		"int take ( int x ) { return x + 1; }\n"
		"int implicit ( int k ) { meters m ( k ); int a = m; return a + take ( m ) * 10; }\n"
		"int conditions ( int k ) { meters m ( k ); if ( m ) return 1; return m ? 2 : 3; }\n"
		"int casts ( int k ) { meters m ( k ); bool b = static_cast < bool > ( m ); return b ? m.operator int ( ) * 2 : -1; }\n"
		"int pointers ( int k ) { int value = k; handle h; h.p = &value; int* q = h; return *q; }\n"
		"double outside ( double x ) { wrapper w; w.d = x; double y = w; return y; }\n"
		"int inherited ( int k ) { derived_meters d; int a = d; return a; }\n"
		"int logic ( int k ) { meters m ( k ); return !m ? 10 : ( m && k > 2 ) ? 20 : 30; }\n"
		"int arithmetic ( int k ) { meters m ( k ); return m * 2 + ( m < 3 ? 100 : 0 ) - -m; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );
		using one_double = double ( * ) ( double );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "implicit(int)" ) ) ( 4 ), 54, "[class.conv.fct] a conversion function converts an object where its type is needed, in initialization and in calls" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "conditions(int)" ) ) ( 5 ), 1, "an explicit operator bool works in if" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "conditions(int)" ) ) ( 0 ), 3, "and in ?:" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "casts(int)" ) ) ( 6 ), 12, "static_cast uses an explicit conversion, and x.operator int ( ) calls one by name" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "pointers(int)" ) ) ( 7 ), 7, "a conversion to a pointer" );
		report.expect ( reinterpret_cast < one_double > ( back_function ( program, "outside(double)" ) ) ( 1.5 ) == 3.0, "a conversion function defined outside its class" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "inherited(int)" ) ) ( 0 ), 9, "a base's conversion function converts a derived object" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "logic(int)" ) ) ( 0 ), 10, "! and && convert by the explicit operator bool" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "logic(int)" ) ) ( 4 ), 20, "both ways" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "arithmetic(int)" ) ) ( 2 ), 106, "[over.built] built-in operators reach the value through an implicit conversion function" );

	}

	back_release ( program );

	conform_refused ( "struct e { explicit operator int ( ) const { return 1; } };\nint f ( ) { e x; int a = x; return a; }\n", "cannot convert e to int", 2, 22, report );

}

bool tests::conform_dll ( const char* letters, conform_library& out, check& report ) {

	if ( !link_windows ( report ) )
		return false;

	stock::list < code::coff_object > objects;

	if ( !link_compile ( letters, "unit.cpp", objects.emplace ( ), report ) )
		return false;

	code::link_options options;
	code::problems problems;
	stock::list < uint8_t > image;

	code::coff_object start;

	options.output = stock::text ( "conform.dll" );

	if ( !report.expect ( code::start_make ( options, start, problems ), link_problems_text ( problems ).get ( ) ) || !report.expect ( code::link_image ( objects, options, image, problems ), link_problems_text ( problems ).get ( ) ) )
		return false;

	if ( !report.expect ( os::folder_temp_make ( "lathe-conform", out.root ) == os::file_error::NONE, "a temporary folder" ) )
		return false;

	stock::text path = stock::path_join ( out.root, "conform.dll" );

	if ( !report.expect ( link_write ( path, image ), "the DLL is written" ) )
		return false;

	out.library = os::library_open ( path.get ( ) );

	return report.expect ( out.library != nullptr, "the system loads the DLL" );

}

bool tests::conform_program ( const char* letters, int32_t& exit_code, check& report ) {

	stock::list < code::coff_object > objects;

	if ( !link_compile ( letters, "main.cpp", objects.emplace ( ), report, os::system_now ( ) ) )
		return false;

	code::link_options options;
	code::problems problems;
	code::coff_object start;
	code::coff_object runtime;
	stock::list < uint8_t > image;
	code::link_known_import used;

	options.system = os::system_now ( );
	options.kind = code::link_kind::EXECUTABLE;
	options.output = stock::text ( "conform.exe" );
	code::system_library_folders ( options.library_folders );
	used.dll = stock::text ( START_DLL );
	used.name = stock::text ( "CreateThread" );
	options.known.push ( used );
	used.name = stock::text ( "WaitForSingleObject" );
	options.known.push ( used );

	if ( !report.expect ( code::start_make ( options, start, problems ) && code::runtime_make ( options, runtime, problems ), link_problems_text ( problems ).get ( ) ) || !report.expect ( code::link_image ( objects, options, image, problems ), link_problems_text ( problems ).get ( ) ) )
		return false;

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-conform", root ) == os::file_error::NONE, "a temporary folder" ) )
		return false;

	stock::text path = stock::path_join ( root, "conform.exe" );
	bool ran = false;

	if ( report.expect ( link_write ( path, image ) && os::file_make_runnable ( path ) == os::file_error::NONE, "the program is written" ) ) {

		os::process child;
		os::spawn_settings settings;

		settings.program = path;
		ran = report.expect ( child.start ( settings ) && child.wait ( SUITE_PATIENCE ), "the program runs and ends" );
		exit_code = ran ? child.exit_code ( ) : -1;

	}

	os::folder_remove_tree ( root );

	return ran;

}

void tests::conform_dll_release ( conform_library& one ) {

	if ( one.library )
		os::library_close ( one.library );

	if ( !one.root.empty ( ) )
		os::folder_remove_tree ( one.root );

	one.library = nullptr;

}

void* tests::conform_dll_find ( const conform_library& one, const char* name ) {

	return one.library ? os::library_find ( one.library, name ) : nullptr;

}

void tests::conform_race_entry ( void* given ) {

	conform_race* race = static_cast < conform_race* > ( given );

	race->result = race->run ( race->argument );

}

void tests::stmt_static_locals_start_once ( check& report ) {

	const char* letters =
		"int log [ 32 ];\n"
		"int count = 0;\n"
		"void note ( int v ) { if ( count < 32 ) log [ count++ ] = v; }\n"
		"int reset ( ) { count = 0; return 0; }\n"
		"int length ( ) { return count; }\n"
		"int at ( int i ) { return log [ i ]; }\n"
		"int seed ( int v ) { note ( v ); return v * 2; }\n"
		"struct tracked { int v; tracked ( int k ) : v ( k ) { note ( 100 + k ); } ~tracked ( ) { note ( -v ); } };\n"
		"int counter ( int k ) { static int calls = 0; calls += k; return calls; }\n"
		"int dynamic ( int k ) { static int first = seed ( k ); return first; }\n"
		"int object ( int k ) { static tracked one ( k ); return one.v; }\n"
		"int table ( int k ) { static const int values [ 4 ] = { 3, 5, 7, 9 }; static constexpr int size = 4; int sized [ size ]; return values [ k ] + static_cast < int > ( sizeof ( sized ) ); }\n"
		"inline int shared ( ) { static int n = 40; return ++n; }\n"
		"int use_shared ( int k ) { return shared ( ); }\n"
		"int many ( int k ) { int sum = 0; for ( int i = 0; i < 3; i++ ) { static int once = seed ( 50 ); sum += once; } { static int once = 7; sum += once; } return sum; }\n"
		"int slow_seed ( int v ) { int total = 0; for ( int i = 0; i < 3000000; i++ ) total += i & 1; note ( v ); return total + v; }\n"
		"int raced ( int k ) { static int value = slow_seed ( k ); return value; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );
		using none = void ( * ) ( );

		one_int counter = reinterpret_cast < one_int > ( back_function ( program, "counter(int)" ) );
		one_int dynamic = reinterpret_cast < one_int > ( back_function ( program, "dynamic(int)" ) );
		one_int object = reinterpret_cast < one_int > ( back_function ( program, "object(int)" ) );
		one_int shared = reinterpret_cast < one_int > ( back_function ( program, "use_shared(int)" ) );
		const int32_t built [ 1 ] = { 103 };
		const int32_t first [ 1 ] = { 4 };
		const int32_t seeded [ 1 ] = { 50 };
		const int32_t destroyed [ 1 ] = { -3 };

		counter ( 2 );
		report.same ( counter ( 3 ), 5, "[stmt.dcl] a static local keeps its value between calls" );
		conform_sequence ( program, "dynamic(int)", 4, first, 1, "the first call runs the initializer", report );
		report.same ( dynamic ( 9 ), 8, "a static local set by a call is set the first time control passes and never again" );
		conform_sequence ( program, "dynamic(int)", 9, nullptr, 0, "its initializer does not run a second time", report );
		conform_sequence ( program, "object(int)", 3, built, 1, "a static local object is constructed the first time", report );
		conform_sequence ( program, "object(int)", 8, nullptr, 0, "and only then", report );
		report.same ( object ( 0 ), 3, "and keeps the first value" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "table(int)" ) ) ( 2 ), 23, "static const arrays and static constexpr sizes are constants" );
		report.same ( shared ( 0 ) * 100 + shared ( 0 ), 4142, "a static local in an inline function counts on" );
		conform_sequence ( program, "many(int)", 0, seeded, 1, "a static local in a loop starts once, and two in sibling blocks are separate objects", report );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "many(int)" ) ) ( 0 ), 307, "with their own values" );

		int32_t exits = code::ir_symbol_find ( program.unit->module, "atexit", 6 );
		bool shared_data = false;
		bool guarded = false;
		none destroyer = nullptr;

		for ( int32_t s = 0; s < program.unit->module.symbols.count ( ); s++ ) {

			const code::ir_symbol& one = program.unit->module.symbols [ s ];

			shared_data = shared_data || ( one.shown.find ( "shared()::n#" ) == 0 && one.shared );
			guarded = guarded || ( one.shown.find ( "object(int)::one#" ) == 0 && one.shown.find ( "@guard" ) > 0 );

			if ( one.shown.find ( "(destroy static)" ) == 0 )
				destroyer = reinterpret_cast < none > ( program.image.addresses [ s ] );

		}

		report.expect ( shared_data, "the static local of an inline function is one object shared across units" );
		report.expect ( guarded, "a static local set at run time has a guard that starts it once across threads" );
		report.expect ( exits >= 0 && !program.unit->module.symbols [ exits ].firm && program.unit->module.symbols [ exits ].fallback >= 0, "its destructor is registered with atexit, named weakly so a module without a C runtime links" );

		if ( report.expect ( destroyer != nullptr, "the destructor function is made" ) ) {

			reinterpret_cast < one_int > ( back_function ( program, "reset()" ) ) ( 0 );
			destroyer ( );
			report.same ( reinterpret_cast < one_int > ( back_function ( program, "at(int)" ) ) ( 0 ), destroyed [ 0 ], "and it destroys the static object" );

		}

		conform_race races [ 4 ];
		os::thread threads [ 4 ];
		bool started = true;

		reinterpret_cast < one_int > ( back_function ( program, "reset()" ) ) ( 0 );

		for ( int32_t i = 0; i < 4; i++ ) {

			races [ i ].run = reinterpret_cast < one_int > ( back_function ( program, "raced(int)" ) );
			races [ i ].argument = i + 1;
			started = threads [ i ].start ( conform_race_entry, &races [ i ] ) && started;

		}

		for ( int32_t i = 0; i < 4; i++ )
			threads [ i ].join ( );

		bool same = started;

		for ( int32_t i = 1; i < 4; i++ )
			same = same && races [ i ].result == races [ 0 ].result;

		report.expect ( same && reinterpret_cast < one_int > ( back_function ( program, "length()" ) ) ( 0 ) == 1, "four threads racing into a slow static initializer run it once and all see its value" );

	}

	back_release ( program );

}

void tests::temp_variadic_packs_expand_and_fold ( check& report ) {

	const char* letters =
		"template < class... Ts > int count ( Ts... values ) { return sizeof... ( values ); }\n"
		"template < class... Ts > int sum ( Ts... values ) { return ( values + ... + 0 ); }\n"
		"template < class... Ts > int product ( Ts... values ) { return ( ... * values ); }\n"
		"template < class... Ts > bool all ( Ts... values ) { return ( values && ... ); }\n"
		"template < class... Ts > bool any ( Ts... values ) { return ( ... || values ); }\n"
		"int log [ 16 ];\n"
		"int count_log = 0;\n"
		"int note ( int v ) { log [ count_log++ ] = v; return v; }\n"
		"template < class... Ts > void each ( Ts... values ) { ( note ( values ), ... ); }\n"
		"int add3 ( int a, int b, int c ) { return a * 100 + b * 10 + c; }\n"
		"template < class... Ts > int forward_all ( Ts... values ) { return add3 ( values... ); }\n"
		"template < class... Ts > int doubled ( Ts... values ) { return add3 ( ( values * 2 )... ); }\n"
		"template < class T, class... Rest > int first_and ( T head, Rest... rest ) { return head * 1000 + count ( rest... ); }\n"
		"template < class... Ts > int by_reference ( Ts&... values ) { ( ( values += 1 ), ... ); return 0; }\n"
		"struct point { int x; int y; point ( int a, int b ) : x ( a ), y ( b ) { } };\n"
		"template < class... Ts > int make ( Ts... values ) { point p { values... }; return p.x * 10 + p.y; }\n"
		"template < int... Ns > int sum_constants ( ) { return ( Ns + ... ); }\n"
		"int counts ( int k ) { return count ( ) * 100 + count ( 1, 2.0, 'c' ) * 10 + count ( k ); }\n"
		"int sums ( int k ) { return sum ( 1, 2, 3, k ) + sum ( ); }\n"
		"int products ( int k ) { return product ( 2, 3, k ); }\n"
		"int logic ( int k ) { return all ( true, k > 0, 1 ) * 10 + any ( false, k > 10 ) + all ( ) * 100 + any ( ) * 1000; }\n"
		"int order ( int k ) { count_log = 0; each ( 3, 1, 2 ); return log [ 0 ] * 100 + log [ 1 ] * 10 + log [ 2 ]; }\n"
		"int expand ( int k ) { return forward_all ( 1, 2, k ) * 1000 + doubled ( 1, 2, 3 ); }\n"
		"int heads ( int k ) { return first_and ( 7, 1, 2 ); }\n"
		"int refs ( int k ) { int a = 1; int b = 2; by_reference ( a, b ); return a * 10 + b; }\n"
		"int braces ( int k ) { return make ( 4, 5 ); }\n"
		"int constants ( int k ) { return sum_constants < 1, 2, 3 > ( ); }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "counts(int)" ) ) ( 9 ), 31, "[temp.variadic] a function parameter pack takes any number of arguments, none included, and sizeof... counts them" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "sums(int)" ) ) ( 4 ), 10, "[expr.prim.fold] a binary right fold with a value, also over an empty pack" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "products(int)" ) ) ( 5 ), 30, "a unary left fold" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "logic(int)" ) ) ( 1 ), 110, "&& and || folds short-circuit and give true and false over an empty pack" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "order(int)" ) ) ( 0 ), 312, "a comma fold runs its operands left to right" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "expand(int)" ) ) ( 3 ), 123246, "a pack expands into a call's arguments, as a pattern too" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "heads(int)" ) ) ( 0 ), 7002, "a pack after ordinary parameters takes the rest of the arguments" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "refs(int)" ) ) ( 0 ), 23, "a pack of references changes the caller's variables" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "braces(int)" ) ) ( 0 ), 45, "a pack expands into braces" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "constants(int)" ) ) ( 0 ), 6, "a fold over a pack of constants" );

	}

	back_release ( program );

	conform_refused ( "template < class... Ts > int bad ( Ts... values ) { return values; }\nint use ( ) { return bad ( 1 ); }\n", "the parameter pack values must be expanded with ...", 1, 60, report );
	conform_refused ( "template < class... Ts > int none ( Ts... values ) { return ( values + ... ); }\nint use ( ) { return none ( ); }\n", "a fold over an empty pack needs a value", 1, 72, report );

}

void tests::temp_alias_variable_and_derived_templates ( check& report ) {

	const char* letters =
		"template < class T > using pointer = T*;\n"
		"template < class T, int N > struct array_of { T items [ N ]; int size ( ) const { return N; } };\n"
		"template < class T > using four = array_of < T, 4 >;\n"
		"template < class T > constexpr T scale = T ( 2.5 );\n"
		"template < int N > constexpr int squared = N * N;\n"
		"template < class T, T v > struct constant { static constexpr T value = v; using type = constant; constexpr operator T ( ) const { return v; } };\n"
		"template < bool B > struct flag : constant < bool, B > { };\n"
		"using yes = flag < true >;\n"
		"template < class T > struct base_box { T held; T get ( ) const { return held; } };\n"
		"template < class T > struct derived_box : base_box < T > { T twice ( ) const { return this->held * 2; } };\n"
		"template < class T > T deref ( pointer < T > p ) { return *p; }\n"
		"int aliases ( int k ) { int value = k; pointer < int > p = &value; four < short > f; return *p * 100 + f.size ( ) + static_cast < int > ( sizeof ( f ) ); }\n"
		"int variables ( int k ) { int sized [ squared < 3 > ]; return static_cast < int > ( sizeof ( sized ) / sizeof ( int ) ) * 10 + static_cast < int > ( scale < double > * 2.0 ) + scale < int >; }\n"
		"int bases ( int k ) { derived_box < int > d; d.held = k; return d.twice ( ) * 10 + d.get ( ) + yes::value * 1000 + flag < false >::value; }\n"
		"int deduced ( int k ) { int value = k + 1; return deref ( &value ); }\n"
		"int converted ( int k ) { flag < true > on; return on ? 1 : 0; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "aliases(int)" ) ) ( 3 ), 312, "[temp.alias] an alias template names the type it stands for, also one that passes on its arguments" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "variables(int)" ) ) ( 0 ), 97, "[temp.pre] a variable template gives one constant per set of arguments, usable as an array size" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "bases(int)" ) ) ( 4 ), 1084, "[temp.res] a class template with a dependent base finds the base's members, static constants included" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "deduced(int)" ) ) ( 6 ), 7, "[temp.deduct] arguments are deduced through an alias template" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "converted(int)" ) ) ( 0 ), 1, "a conversion function in a class template converts its instances" );

	}

	back_release ( program );

}

void tests::expr_lambda_captures_this ( check& report ) {

	const char* letters =
		"struct counter { int total = 0; int step = 2; void add ( int v ) { total += v; }\n"
		"\tint run ( int k ) { auto by_this = [ this ] ( int v ) { add ( v * step ); return total; }; by_this ( k ); auto by_ref = [ & ] ( ) { total += 100; }; by_ref ( ); auto copy = [ *this ] ( ) { return total + step; }; total = 1; return copy ( ) * 1000 + total; }\n"
		"\tint implicit ( int k ) { auto f = [ = ] ( ) { return this->total + step; }; return f ( ); } };\n"
		"int use ( int k ) { counter c; return c.run ( k ); }\n"
		"int use_implicit ( int k ) { counter c; c.total = k; return c.implicit ( 0 ); }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "use(int)" ) ) ( 3 ), 108001, "[expr.prim.lambda.capture] [ this ] reaches members and member functions, [ & ] captures this by reference and [ *this ] copies the object when the lambda is made" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "use_implicit(int)" ) ) ( 5 ), 7, "[ = ] captures this when the body uses a member" );

	}

	back_release ( program );

	conform_refused ( "struct s { int x; int f ( ) { auto g = [ ] ( ) { return x; }; return g ( ); } };\nint use ( ) { s v; return v.f ( ); }\n", "the lambda does not capture this", 1, 57, report );

}

void tests::expr_lambda_generic_calls_deduce ( check& report ) {

	const char* letters =
		"template < class F > int apply ( F f, int v ) { return f ( v ) + f ( 1 ); }\n"
		"struct scaler { int factor = 3; int run ( int k ) { auto g = [ & ] ( auto x ) { return x * factor; }; return g ( k ); } };\n"
		"int generic ( int k ) { auto twice = [ ] [[nodiscard]] ( auto x ) { return x + x; }; return twice ( k ) * 10 + static_cast < int > ( twice ( 1.5 ) ); }\n"
		"int captured ( int k ) { int base = 100; auto add = [ = ] ( auto x ) { return base + x; }; auto bump = [ & ] ( auto& x ) { x += base; }; int v = 1; bump ( v ); return add ( k ) + v; }\n"
		"int passed ( int k ) { int offset = k; return apply ( [ & ] ( auto x ) { return x + offset; }, 10 ); }\n"
		"int two ( int k ) { auto pick = [ ] ( auto a, auto b ) { return a > b ? a : b; }; return pick ( k, 7 ) + static_cast < int > ( pick ( 2.5, 1.0 ) * 2.0 ); }\n"
		"int members ( int k ) { scaler s; return s.run ( k ); }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "generic(int)" ) ) ( 4 ), 83, "[expr.prim.lambda.closure] a generic lambda makes one call operator for each set of argument types" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "captured(int)" ) ) ( 5 ), 206, "generic lambdas capture by [ = ] and [ & ], and auto& binds to the caller's variable" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "passed(int)" ) ) ( 2 ), 15, "a generic lambda passed to a template is called there with its captures" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "two(int)" ) ) ( 9 ), 14, "each auto parameter is deduced on its own" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "members(int)" ) ) ( 4 ), 12, "a generic lambda reaches members through a captured this" );

	}

	back_release ( program );

}

void tests::expr_const_constexpr_calls_run_at_compile_time ( check& report ) {

	const char* letters =
		"constexpr int fact ( int n ) { return n <= 1 ? 1 : n * fact ( n - 1 ); }\n"
		"constexpr int fib ( int n ) { int a = 0; int b = 1; for ( int i = 0; i < n; i++ ) { int c = a + b; a = b; b = c; } return a; }\n"
		"constexpr int sum_table ( ) { int values [ 5 ] = { 1, 2, 3, 4, 5 }; int total = 0; for ( int v : values ) total += v; return total; }\n"
		"struct pair { int a; int b; };\n"
		"constexpr int add_pair ( int x ) { pair p { x, x * 2 }; return p.a + p.b; }\n"
		"constexpr double half ( double x ) { return x * 0.5; }\n"
		"constexpr bool is_even ( unsigned v ) { return ( v & 1u ) == 0; }\n"
		"constexpr int table [ 3 ] = { 10, 20, 30 };\n"
		"constexpr int pick ( int i ) { return table [ i ]; }\n"
		"constexpr int through ( const int* p, int n ) { int s = 0; for ( int i = 0; i < n; i++ ) s += p [ i ]; return s; }\n"
		"constexpr int pointers ( ) { int local [ 4 ] = { 4, 3, 2, 1 }; return through ( local, 4 ) + through ( table, 3 ); }\n"
		"static_assert ( fact ( 5 ) == 120, \"fact\" );\n"
		"static_assert ( fib ( 10 ) == 55 );\n"
		"int sized ( int k ) { int a [ fact ( 4 ) ]; char b [ sum_table ( ) ]; return static_cast < int > ( sizeof ( a ) / sizeof ( int ) ) * 100 + static_cast < int > ( sizeof ( b ) ); }\n"
		"template < int N > int get ( ) { return N; }\n"
		"int templated ( int k ) { return get < add_pair ( 7 ) > ( ) + get < pick ( 2 ) > ( ) + get < pointers ( ) > ( ) * 1000; }\n"
		"double folded ( double x ) { constexpr double h = half ( 3.0 ); return h + x; }\n"
		"int even ( int k ) { return is_even ( 10u ) * 10 + is_even ( 7u ); }\n"
		"int runtime ( int k ) { return fact ( k ); }\n"
		"constexpr int global_value = fact ( 6 ) + fib ( 5 );\n"
		"int global_read ( int k ) { return global_value; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );
		using one_double = double ( * ) ( double );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "sized(int)" ) ) ( 0 ), 2415, "[expr.const] calls to constexpr functions with loops, recursion, arrays and range for are constants usable as array sizes and in static_assert" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "templated(int)" ) ) ( 0 ), 70051, "and as template arguments, with aggregates, constexpr globals and pointers into local and global arrays" );
		report.expect ( reinterpret_cast < one_double > ( back_function ( program, "folded(double)" ) ) ( 2.0 ) == 3.5, "floating constexpr functions run with the same bits as the generated code" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "even(int)" ) ) ( 0 ), 10, "bool results" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "runtime(int)" ) ) ( 6 ), 720, "the same function still runs at run time with a value known only then" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "global_read(int)" ) ) ( 0 ), 725, "a global set by constexpr calls is data written at compile time" );

	}

	back_release ( program );

	conform_refused ( "constexpr int bad ( int n ) { return 10 / n; }\nstatic_assert ( bad ( 0 ) == 1 );\n", "expected an integer constant; evaluating the call divides by zero", 2, 17, report );
	conform_refused ( "int counter = 0;\nconstexpr int bump ( ) { return counter + 1; }\nstatic_assert ( bump ( ) == 1 );\n", "reads a global that is not a constant", 3, 17, report );

}

void tests::dcl_init_designated_members ( check& report ) {

	const char* letters =
		"struct point { int x = 5; int y; int z = 7; };\n"
		"union value { int i; float f; double d; };\n"
		"struct outer { point p; int tag; };\n"
		"int designated ( int k ) { point a { .x = 1, .z = k }; point b { .y = 2 }; return a.x * 1000 + a.y * 100 + a.z * 10 + b.x + b.y + b.z; }\n"
		"float unions ( float v ) { value u { .f = v }; return u.f; }\n"
		"int nested ( int k ) { outer o { .p { .y = k }, .tag = 9 }; return o.p.x + o.p.y * 10 + o.tag * 100; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );
		using one_float = float ( * ) ( float );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "designated(int)" ) ) ( 3 ), 1044, "[dcl.init.aggr] designated initializers set the members they name; the members left out take their default member initializers or zero" );
		report.expect ( reinterpret_cast < one_float > ( back_function ( program, "unions(float)" ) ) ( 2.5f ) == 2.5f, "a designator chooses the member of a union" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "nested(int)" ) ) ( 4 ), 945, "designators nest, with = or braces" );

	}

	back_release ( program );

	conform_refused ( "struct p { int a; int b; };\nint f ( ) { p v { .b = 1, .a = 2 }; return v.a; }\n", "designators must name members in the order they are declared", 2, 28, report );
	conform_refused ( "struct p { int a; };\nint f ( ) { p v { .c = 1 }; return v.a; }\n", "p has no member named c", 2, 20, report );

}

void tests::cpp_embed_and_using_enum ( check& report ) {

	const char* letters =
		"const unsigned char head [ ] = {\n"
		"#embed \"README.md\" limit ( 3 )\n"
		"};\n"
		"enum class color { red = 1, green = 2, blue = 4 };\n"
		"int embedded ( int k ) { return head [ 0 ] * 10000 + head [ 1 ] * 100 + static_cast < int > ( sizeof ( head ) ); }\n"
		"int colors ( int k ) { using enum color; color c = k > 0 ? green : blue; switch ( c ) { case red: return 1; case green: return 2; case blue: return 4; } return 0; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "embedded(int)" ) ) ( 0 ), 353203, "[cpp.embed] #embed puts a file's bytes in as a list of numbers, limit ( 3 ) keeping the first three" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "colors(int)" ) ) ( 1 ) * 10 + reinterpret_cast < one_int > ( back_function ( program, "colors(int)" ) ) ( 0 ), 24, "[enum.udecl] using enum brings a scoped enum's names into the block" );

	}

	back_release ( program );

	conform_refused ( "const char a [ ] = {\n#embed \"no-such-file.bin\"\n};\n", "cannot find the embedded file \"no-such-file.bin\"", 2, 2, report );

}

void tests::class_compare_defaulted_and_rewritten ( check& report ) {

	const char* letters =
		"struct point { int x; int y; bool operator== ( const point& ) const = default; };\n"
		"struct box { point corner; float size [ 2 ]; bool operator== ( const box& ) const = default; };\n"
		"struct version { int major; int minor; int operator<=> ( const version& other ) const { return major != other.major ? major - other.major : minor - other.minor; } };\n"
		"int equal ( int k ) { point a { 1, k }; point b { 1, 2 }; return ( a == b ) * 10 + ( a != b ); }\n"
		"int boxes ( int k ) { box a { { 1, 2 }, { 1.5f, 2.5f } }; box b = a; b.size [ 1 ] = static_cast < float > ( k ) + 0.5f; return ( a == b ) * 10 + ( a != b ); }\n"
		"int ordered ( int k ) { version a { 1, k }; version b { 1, 5 }; return ( a < b ) * 1000 + ( a <= b ) * 100 + ( a > b ) * 10 + ( a >= b ); }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		one_int equal = reinterpret_cast < one_int > ( back_function ( program, "equal(int)" ) );
		one_int boxes = reinterpret_cast < one_int > ( back_function ( program, "boxes(int)" ) );
		one_int ordered = reinterpret_cast < one_int > ( back_function ( program, "ordered(int)" ) );

		report.same ( equal ( 2 ) * 100 + equal ( 3 ), 1001, "[class.eq] a defaulted == compares the members in order, and != is rewritten as !( a == b )" );
		report.same ( boxes ( 2 ) * 100 + boxes ( 1 ), 1001, "a defaulted == compares member classes with their own == and arrays element by element" );
		report.same ( ordered ( 3 ) * 10000 + ordered ( 5 ), 11000101, "[over.match.oper] < > <= >= are rewritten through a user operator<=> compared with 0" );
	
	}

	back_release ( program );

}

void tests::temp_concepts_constrain_templates ( check& report ) {

	const char* letters =
		"template < class A, class B > struct is_same_t { static constexpr bool value = false; };\n"
		"template < class A > struct is_same_t < A, A > { static constexpr bool value = true; };\n"
		"template < class A, class B > concept same_as = is_same_t < A, B >::value;\n"
		"template < class T > concept small = sizeof ( T ) <= 4;\n"
		"template < class T > concept addable = requires ( T a, T b ) { a + b; };\n"
		"template < class T > concept has_size = requires ( T v ) { v.size ( ); { v.size ( ) } -> same_as < int >; };\n"
		"struct sized { int n; int size ( ) const { return n; } };\n"
		"struct blank { };\n"
		"template < small T > int pick ( T v ) { return 1; }\n"
		"template < class T > int pick ( T v ) requires ( !small < T > ) { return 2; }\n"
		"template < class T > requires addable < T > int twice ( T v ) { return static_cast < int > ( v + v ); }\n"
		"static_assert ( addable < int > && !addable < blank > );\n"
		"int picks ( int k ) { return pick ( k ) * 10 + pick ( 2.0 ); }\n"
		"int checks ( int k ) { return small < char > * 1000 + small < double > * 100 + has_size < sized > * 10 + has_size < blank >; }\n"
		"int asked ( int k ) { return requires ( int x ) { x + 1; typename sized; } ? 1 : 0; }\n"
		"int adds ( int k ) { return twice ( k ); }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "picks(int)" ) ) ( 0 ), 12, "[temp.constr] a constrained parameter and a requires clause choose between overloads" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "checks(int)" ) ) ( 0 ), 1010, "[temp.concept] concept-ids are constants, requires expressions check expressions and their types" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "asked(int)" ) ) ( 0 ), 1, "[expr.prim.req] a requires expression in a function is a constant too" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "adds(int)" ) ) ( 7 ), 14, "a template whose requires clause holds is called" );

	}

	back_release ( program );

	conform_refused ( "template < class T > concept small = sizeof ( T ) <= 4;\ntemplate < small T > int pick ( T v ) { return 1; }\nint use ( ) { return pick ( 2.0 ); }\n", "no pick can be called here", 3, 27, report );

}

void tests::temp_template_template_parameters ( check& report ) {

	const char* letters =
		"template < class T > struct box { T value; T get ( ) const { return value; } };\n"
		"template < class T > struct pair_of { T a; T b; T get ( ) const { return a + b; } };\n"
		"template < template < class > class C, class T > struct holder { C < T > inner; T read ( ) const { return inner.get ( ); } };\n"
		"template < template < class > class C = box > struct defaulted { C < int > inner; };\n"
		"template < template < class > class C > int use_template ( int k ) { C < int > made { }; return sizeof ( made ); }\n"
		"int holders ( int k ) { holder < box, int > h; h.inner.value = k; holder < pair_of, int > p; p.inner.a = k; p.inner.b = 1; return h.read ( ) * 100 + p.read ( ); }\n"
		"int defaults ( int k ) { defaulted < > d; d.inner.value = k; return d.inner.get ( ); }\n"
		"int functions ( int k ) { return use_template < box > ( k ) * 10 + use_template < pair_of > ( k ); }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "holders(int)" ) ) ( 3 ), 304, "[temp.arg.template] a template template parameter names the class template given as its argument" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "defaults(int)" ) ) ( 9 ), 9, "a template template parameter takes a default" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "functions(int)" ) ) ( 0 ), 48, "function templates take template template arguments given explicitly" );

	}

	back_release ( program );

	conform_refused ( "template < template < class > class C > struct h { };\nh < int > x;\n", "template argument 1 must be a template", 2, 3, report );

}

void tests::basic_thread_local_has_one_copy_per_thread ( check& report ) {

	const char* letters =
		"thread_local int counter = 5;\n"
		"thread_local int table [ 4 ] = { 1, 2, 3, 4 };\n"
		"struct point { int x; int y; };\n"
		"static thread_local point spot = { 7, 8 };\n"
		"struct holder { static thread_local int shared; };\n"
		"thread_local int holder::shared = 30;\n"
		"extern \"C\" void* CreateThread ( void* security, unsigned long long stack, unsigned long ( *start ) ( void* ), void* parameter, unsigned flags, unsigned* id );\n"
		"extern \"C\" unsigned WaitForSingleObject ( void* handle, unsigned milliseconds );\n"
		"int bump ( int k ) { counter += k; holder::shared += 1; return counter * 100 + holder::shared; }\n"
		"int local_count ( int k ) { thread_local int calls = 0; calls += 1; return calls * 100 + table [ k ] + spot.x; }\n"
		"int other = 0;\n"
		"unsigned long worker ( void* given ) { other = bump ( 3 ) * 1000 + local_count ( 1 ); return 0; }\n"
		"int main ( ) { bump ( 1 ); local_count ( 0 ); int first = bump ( 2 ); int second = local_count ( 1 ); void* thread = CreateThread ( nullptr, 0, worker, nullptr, 0, nullptr ); WaitForSingleObject ( thread, 0xFFFFFFFFu ); int third = bump ( 0 ); return ( first == 832 ) + ( second == 209 ) * 2 + ( other == 831109 ) * 4 + ( third == 833 ) * 8; }\n";
	int32_t exit_code = -1;

	if ( link_windows ( report ) && conform_program ( letters, exit_code, report ) ) {

		report.expect ( ( exit_code & 1 ) != 0, "[basic.stc.thread] a thread_local keeps its value between calls on one thread, static members too" );
		report.expect ( ( exit_code & 2 ) != 0, "a thread_local local starts once per thread, and arrays and classes set by constants start with their values" );
		report.expect ( ( exit_code & 4 ) != 0, "another thread starts from the initial values" );
		report.expect ( ( exit_code & 8 ) != 0, "and leaves the first thread's copies alone" );

	}

	if ( link_windows ( report ) ) {

		stock::list < code::coff_object > objects;
		code::link_options options;
		code::problems problems;
		stock::list < uint8_t > image;

		code::coff_object start;

	options.output = stock::text ( "conform.dll" );

		if ( link_compile ( "thread_local int counter = 5;\nextern \"C\" __declspec ( dllexport ) int bump ( int k ) { return counter += k; }\n", "unit.cpp", objects.emplace ( ), report ) )
			report.expect ( !code::link_image ( objects, options, image, problems ) && link_problems_text ( problems ).find ( "thread_local variables are not supported in a library yet" ) >= 0, "a DLL with thread_local variables is refused, since the system does not start them in a DLL loaded at run time" );

	}

	conform_refused ( "int seed ( ) { return 3; }\nint f ( ) { thread_local int x = seed ( ); return x; }\n", "a thread_local set at run time is not supported yet", 2, 30, report );

}

void tests::basic_link_names_match_msvc ( check& report ) {

	const char* letters =
		"int f ( int x ) { return x; }\n"
		"void g ( ) { }\n"
		"int add ( int a, int b ) { return a + b; }\n"
		"double scale ( double a, float b ) { return a * b; }\n"
		"void p ( int* a, int* b ) { }\n"
		"void q ( const char* s ) { }\n"
		"void r ( int& a ) { }\n"
		"void r2 ( const int& a ) { }\n"
		"namespace ns { int h ( long long v ) { return 0; } struct item { int a; }; }\n"
		"struct point { int x; int len ( ) const { return x; } void set ( int v ) { x = v; } static int count ( ) { return 1; } static int made; point ( ) : x ( 0 ) { } ~point ( ) { } };\n"
		"int point::made = 0;\n"
		"class secret { int v; int get ( ) { return 4; } public: secret ( ) : v ( get ( ) ) { } };\n"
		"point operator+ ( const point& a, const point& b ) { return a; }\n"
		"struct shape { virtual int area ( ) const { return 0; } virtual ~shape ( ) { } };\n"
		"int counter = 0;\n"
		"int* where = nullptr;\n"
		"template < class T > struct box { T v; T get ( ) const { return v; } };\n"
		"template < class T > T twice ( T v ) { return v * 2; }\n"
		"template < int N > struct fixed { int size ( ) const { return N; } };\n"
		"void take ( ns::item i ) { }\n"
		"void both ( ns::item i, ns::item* j ) { }\n"
		"enum color { red };\n"
		"void paint ( color c ) { }\n"
		"void call ( int ( *fn ) ( int ) ) { }\n"
		"bool even ( unsigned v ) { return true; }\n"
		"struct wrap { operator int ( ) const { return 1; } };\n"
		"struct outer_t { struct inner { void go ( ) { } }; };\n"
		"extern \"C\" int plain_c ( int v ) { return v; }\n"
		"int use ( int k ) { box < int > b; b.v = k; fixed < 3 > f3; shape s; secret c; wrap w; outer_t::inner i; i.go ( ); int wv = w; point pt; pt.set ( k ); return b.get ( ) + twice ( k ) + f3.size ( ) + s.area ( ) + wv + pt.len ( ) + point::count ( ); }\n";
	const char* names [ 34 ] = {
		"?f@@YAHH@Z", "?g@@YAXXZ", "?add@@YAHHH@Z", "?scale@@YANNM@Z", "?p@@YAXPEAH0@Z", "?q@@YAXPEBD@Z", "?r@@YAXAEAH@Z", "?r2@@YAXAEBH@Z",
		"?h@ns@@YAH_J@Z", "?len@point@@QEBAHXZ", "?set@point@@QEAAXH@Z", "?count@point@@SAHXZ", "??0point@@QEAA@XZ", "??1point@@QEAA@XZ", "?made@point@@2HA",
		"?get@secret@@AEAAHXZ", "??0secret@@QEAA@XZ", "??H@YA?AUpoint@@AEBU0@0@Z", "?area@shape@@UEBAHXZ", "??1shape@@UEAA@XZ", "??_7shape@@6B@", "??_Eshape@@UEAAPEAXI@Z",
		"?counter@@3HA", "?where@@3PEAHEA", "?get@?$box@H@@QEBAHXZ", "??$twice@H@@YAHH@Z", "?size@?$fixed@$02@@QEBAHXZ", "?take@@YAXUitem@ns@@@Z",
		"?both@@YAXUitem@ns@@PEAU12@@Z", "?paint@@YAXW4color@@@Z", "?call@@YAXP6AHH@Z@Z", "?even@@YA_NI@Z", "??Bwrap@@QEBAHXZ", "?go@inner@outer_t@@QEAAXXZ"
	};
	code::translation* unit = stock::create < code::translation > ( );

	if ( conform_names_in ( letters, names, 34, "functions, members, constructors, operators, templates, variables and tables get the names MSVC gives them", *unit, report ) ) {

		int32_t readable = code::ir_symbol_find ( unit->module, "?len@point@@QEBAHXZ", 19 );

		report.expect ( code::ir_symbol_find ( unit->module, "plain_c", 7 ) >= 0, "extern \"C\" functions keep their plain names" );
		report.expect ( unit->module.symbols [ readable ].shown == "point::len() const", "and each keeps a readable name for messages and lookups" );

	}

	stock::destroy ( unit );

	const char* more =
		"struct A { virtual void f ( ) { } virtual ~A ( ) { } int a; };\n"
		"struct B { virtual void f ( ) { } virtual ~B ( ) { } int b; };\n"
		"struct C : A, B { void f ( ) override { } ~C ( ) { } };\n"
		"class P { protected: virtual int g ( ) { return 1; } private: virtual int h ( ) { return 2; } public: virtual ~P ( ) { } };\n"
		"template < class T, int N > struct arr { T data [ N ]; T* begin ( ) { return data; } };\n"
		"namespace outer { namespace inner { struct deep { static int j; }; } }\n"
		"int outer::inner::deep::j = 4;\n"
		"struct holder { int* p; holder* next; };\n"
		"void with_holder ( holder&& h, const holder* c, holder** pp ) { }\n"
		"void more_params ( short a, unsigned short b, long c, unsigned long d, unsigned long long e, signed char f, unsigned char g, wchar_t h, char16_t i, char32_t j, long double k ) { }\n"
		"void fn_ref ( void ( &fn ) ( ) ) { }\n"
		"void nullp ( decltype ( nullptr ) n ) { }\n"
		"int values [ 3 ];\n"
		"const char* text_ptr = \"x\";\n"
		"struct vtop { int v; };\n"
		"struct vmid : virtual vtop { int m; };\n"
		"struct left_b { virtual int lf ( ) { return 1; } int l; };\n"
		"struct right_b { virtual int rf ( ) { return 2; } int r; };\n"
		"struct mixed : left_b, right_b { int rf ( ) override { return r; } };\n"
		"int use ( int k ) { C c; P p; arr < char, 16 > x; vmid v; mixed mm; right_b* rb = &mm; return x.begin ( ) != nullptr && rb->rf ( ) == mm.rf ( ); }\n";
	const char* more_names [ 18 ] = {
		"??_7C@@6BA@@@", "??_7C@@6BB@@@", "?f@C@@UEAAXXZ", "?f@C@@WBA@EAAXXZ", "??_EC@@UEAAPEAXI@Z", "??_EC@@WBA@EAAPEAXI@Z", "??1C@@UEAA@XZ",
		"?g@P@@MEAAHXZ", "?h@P@@EEAAHXZ", "?begin@?$arr@D$0BA@@@QEAAPEADXZ", "?j@deep@inner@outer@@2HA", "?with_holder@@YAX$$QEAUholder@@PEBU1@PEAPEAU1@@Z",
		"?more_params@@YAXFGJK_KCE_W_S_UO@Z", "?fn_ref@@YAXA6AXXZ@Z", "?nullp@@YAX$$T@Z", "?values@@3PAHA", "?text_ptr@@3PEBDEB", "??_8vmid@@7B@"
	};
	code::translation* second = stock::create < code::translation > ( );

	if ( conform_names_in ( more, more_names, 18, "thunks, tables for each base, access, nested namespaces, value arguments and every built-in type match MSVC too", *second, report ) ) {

		bool thunked = false;

		for ( const code::ir_symbol& one : second->module.symbols )
			thunked = thunked || one.name.starts ( "?rf@mixed@@W" );

		report.expect ( code::ir_symbol_find ( second->module, "?rf@mixed@@UEAAHXZ", 18 ) >= 0 && !thunked, "an override of a second base's function takes this at that base and sits in its table without a thunk, as MSVC has it" );

	}

	stock::destroy ( second );

}

void tests::names_of_auto_values_carry_their_type ( check& report ) {

	const char* letters =
		"enum class e { x, y }; template < auto v > int f ( ) { return sizeof ( v ); } template < auto... v > void g ( ) { } template < class t, t v > void h ( ) { } template < auto v > int var = 1;\n"
		"template < decltype ( auto ) v > void d ( ) { } template < auto a, int b, class q > void m ( ) { }\n"
		"int use ( ) { g < 1, 'c' > ( ); g < > ( ); h < int, 4 > ( ); d < 7 > ( ); m < 1, 2, int > ( ); f < 1u > ( ); f < true > ( ); f < 'a' > ( ); f < e::y > ( ); f < nullptr > ( ); return f < 1 > ( ) * 10 + f < 1ll > ( ) + var < 5 >; }\n";
	const char* names [ 13 ] = {
		"??$f@$MH00@@YAHXZ", "??$f@$MI00@@YAHXZ", "??$f@$M_N00@@YAHXZ", "??$f@$MD0GB@@@YAHXZ", "??$f@$MW4e@@00@@YAHXZ", "??$f@$M$$T0A@@@YAHXZ", "??$f@$M_J00@@YAHXZ",
		"??$g@$MH00$MD0GD@@@YAXXZ", "??$g@$S@@YAXXZ", "??$h@H$03@@YAXXZ", "??$var@$MH04@@3HA", "??$d@$MH06@@YAXXZ", "??$m@$MH00$01H@@YAXXZ"
	};
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		int32_t ( *use ) ( ) = reinterpret_cast < int32_t ( * ) ( ) > ( back_function ( program, "use()" ) );

		report.expect ( use && use ( ) == 49, "[temp.type] equal values of different types make different templates" );

	}

	back_release ( program );
	conform_names ( letters, names, 13, "values of auto parameters are named with their type, as MSVC names them", report );

}

void tests::conform_names ( const char* letters, const char* const* names, int32_t count, const char* what, check& report ) {

	code::translation* unit = stock::create < code::translation > ( );

	conform_names_in ( letters, names, count, what, *unit, report );
	stock::destroy ( unit );

}

bool tests::conform_names_in ( const char* letters, const char* const* names, int32_t count, const char* what, code::translation& unit, check& report ) {

	code::unit_settings settings;
	code::problems problems;
	stock::writer missing;

	settings.system = os::system_kind::WINDOWS;

	if ( !report.expect ( code::translate_text ( "test.cpp", letters, stock::length ( letters ), settings, unit, problems ), front_first_problem ( problems ).get ( ) ) )
		return false;

	for ( int32_t i = 0; i < count; i++ )
		if ( code::ir_symbol_find ( unit.module, names [ i ], stock::length ( names [ i ] ) ) < 0 )
			missing.add ( names [ i ] ).letter ( ' ' );

	return report.expect ( missing.empty ( ), missing.empty ( ) ? what : missing.get ( ) );

}

void tests::names_of_arrays_match_msvc ( check& report ) {

	const char* letters =
		"extern const int fixed [ 4 ] = { }; extern const int table [ 4 ] [ 2 ] = { }; int grid [ 4 ] [ 2 ]; extern int* const ends [ 3 ] = { }; const int* texts [ 3 ]; volatile int seen [ 3 ];\n"
		"extern int* const pairs [ 3 ] [ 2 ] = { }; extern const volatile int both [ 2 ] = { }; const int ( &whole ) [ 4 ] = fixed; const int ( *at ) [ 4 ] = &fixed;\n"
		"template < class t > struct made { static int v; }; template < class t > int made < t >::v = 1; int use ( ) { return made < const int [ 3 ] >::v + made < int* const [ 3 ] >::v; }\n"
		"void rows ( const int [ 4 ] [ 2 ] ) { } void ends_of ( int* const ( & ) [ 2 ] ) { } void mixed ( int [ ], int*, int [ 4 ] ) { }\n";
	const char* names [ 16 ] = {
		"?fixed@@3QBHB", "?table@@3QAY01$$CBHA", "?grid@@3PAY01HA", "?ends@@3QBQEAHB", "?texts@@3PAPEBHA", "?seen@@3RCHC", "?pairs@@3QAY01QEAHA", "?both@@3SDHD",
		"?whole@@3AEAY03$$CBHEB", "?at@@3PEAY03$$CBHEB", "?v@?$made@$$BY02$$CBH@@2HA", "?v@?$made@$$BY02QEAH@@2HA",
		"?rows@@YAXQEAY01$$CBH@Z", "?ends_of@@YAXAEAY01QEAH@Z", "?mixed@@YAXQEAHPEAH0@Z", "?use@@YAHXZ"
	};
	conform_names ( letters, names, 16, "arrays, references and pointers to them and parameters written as arrays get the names MSVC gives them", report );

}

void tests::names_of_const_parameters_match_msvc ( check& report ) {

	const char* letters =
		"struct q { int a; void m ( int* const ); };\n"
		"void a ( int* ); void a ( int* const p ) { } void b ( int* const ); void b ( int* p ) { p = 0; } void c ( void ( * const f ) ( int ) ) { } void d ( int q::* const m ) { }\n"
		"void e ( int* const* const x, int* const y, int* const z ) { } void f ( int* const volatile x, int* volatile y ) { } void g ( const q a, q b, const q c ) { } void h ( int x [ ], int* const y, int z [ 3 ] ) { }\n"
		"void q::m ( int* p ) { p = 0; } void i ( const int x, const long long y ) { }\n"
		"template < class t > void one ( t* const p ) { } template < class t > void two ( const t p ) { } template < class... t > void more ( const t... p ) { }\n"
		"void use ( ) { int v; one ( &v ); two ( &v ); more ( &v, 1, &v ); }\n";
	const char* names [ 13 ] = {
		"?a@@YAXPEAH@Z", "?b@@YAXQEAH@Z", "?c@@YAXQ6AXH@Z@Z", "?d@@YAXQEQq@@H@Z", "?e@@YAXQEBQEAHQEAH1@Z", "?f@@YAXSEAHREAH@Z", "?g@@YAXUq@@U1@0@Z", "?h@@YAXQEAHQEAH0@Z",
		"?m@q@@QEAAXQEAH@Z", "?i@@YAXH_J@Z", "??$one@H@@YAXQEAH@Z", "??$two@PEAH@@YAXQEAH@Z", "??$more@PEAHHPEAH@@YAXQEAHH0@Z"
	};

	conform_names ( letters, names, 13, "const and volatile of a parameter stay in the name the first declaration gives", report );

}

void tests::comparisons_follow_the_standard ( check& report ) {

	const char* orderings = R"(
		namespace std {
			using zero = decltype ( nullptr );
			struct partial_ordering { signed char v; static const partial_ordering less, equivalent, greater, unordered;
				friend constexpr bool operator== ( partial_ordering a, zero ) { return a.v == 0; } friend constexpr bool operator< ( partial_ordering a, zero ) { return a.v == -1; } friend constexpr bool operator> ( partial_ordering a, zero ) { return a.v == 1; }
				friend constexpr bool operator<= ( partial_ordering a, zero ) { return a.v == 0 || a.v == -1; } friend constexpr bool operator>= ( partial_ordering a, zero ) { return a.v == 0 || a.v == 1; } };
			struct weak_ordering { signed char v; static const weak_ordering less, equivalent, greater; constexpr operator partial_ordering ( ) const { return { v }; }
				friend constexpr bool operator== ( weak_ordering a, zero ) { return a.v == 0; } friend constexpr bool operator< ( weak_ordering a, zero ) { return a.v < 0; } friend constexpr bool operator> ( weak_ordering a, zero ) { return a.v > 0; } };
			struct strong_ordering { signed char v; static const strong_ordering less, equal, equivalent, greater; constexpr operator partial_ordering ( ) const { return { v }; } constexpr operator weak_ordering ( ) const { return { v }; }
				friend constexpr bool operator== ( strong_ordering a, zero ) { return a.v == 0; } friend constexpr bool operator< ( strong_ordering a, zero ) { return a.v < 0; } friend constexpr bool operator> ( strong_ordering a, zero ) { return a.v > 0; }
				friend constexpr bool operator<= ( strong_ordering a, zero ) { return a.v <= 0; } friend constexpr bool operator>= ( strong_ordering a, zero ) { return a.v >= 0; } };
			inline constexpr partial_ordering partial_ordering::less { -1 }, partial_ordering::equivalent { 0 }, partial_ordering::greater { 1 }, partial_ordering::unordered { 2 };
			inline constexpr weak_ordering weak_ordering::less { -1 }, weak_ordering::equivalent { 0 }, weak_ordering::greater { 1 };
			inline constexpr strong_ordering strong_ordering::less { -1 }, strong_ordering::equal { 0 }, strong_ordering::equivalent { 0 }, strong_ordering::greater { 1 };
		}
		template < class a, class b > constexpr bool same = false;
		template < class a > constexpr bool same < a, a > = true;
		using strong = std::strong_ordering; using weak = std::weak_ordering; using partial = std::partial_ordering;
	)";
	const char* bodies [ 5 ] = {
		R"(
			enum class color { red, green };
			static_assert ( same < decltype ( 1 <=> 2 ), strong > && same < decltype ( 1 <=> 2.0 ), partial > && same < decltype ( color::red <=> color::green ), strong > );
			static_assert ( ( 1 <=> 2 ) < 0 && ( -1ll <=> -2ll ) > 0 && ( 4000000000u <=> 1u ) > 0 && ( color::green <=> color::red ) > 0 );
			int order ( double a, double b ) { return ( a <=> b ).v; }
			int failed ( ) { int n [ 2 ]; double hole = 0.0; hole = hole / hole;
				static_assert ( same < decltype ( &n [ 0 ] <=> &n [ 1 ] ), strong > );
				return ( &n [ 0 ] <=> &n [ 1 ] ) < 0 && order ( 1, 2 ) == -1 && order ( 2, 1 ) == 1 && order ( 3, 3 ) == 0 && order ( hole, 1 ) == 2 ? 0 : 1; }
		)",
		R"(
			struct root { int x; auto operator<=> ( const root& ) const = default; };
			struct leaf : root { int n [ 3 ]; short s [ 2 ] [ 2 ]; int low : 3; auto operator<=> ( const leaf& ) const = default; };
			struct pair { int a, b; friend bool operator== ( pair, pair ) = default; friend auto operator<=> ( const pair&, const pair& ) = default; };
			struct empty { auto operator<=> ( const empty& ) const = default; };
			static_assert ( pair { 1, 2 } < pair { 1, 3 } && pair { 2, 0 } > pair { 1, 9 } && pair { 1, 2 } == pair { 1, 2 } && pair { 1, 2 } != pair { 1, 3 } && empty { } == empty { } && same < decltype ( empty { } <=> empty { } ), strong > );
			int failed ( ) { leaf a { { 1 }, { 1, 2, 3 }, { { 1, 2 }, { 3, 4 } }, -2 }, b = a;
				if ( !( a == b ) || a < b || !( a >= b ) ) return 1;
				b.low = -3; if ( a == b || !( a > b ) ) return 2;
				b.s [ 1 ] [ 1 ] = 5; if ( !( a < b ) ) return 3;
				b.n [ 2 ] = 0; if ( !( a > b ) ) return 4;
				b.x = 7; return a < b ? 0 : 5; }
		)",
		R"(
			struct old { int v; constexpr bool operator== ( const old& o ) const { return v == o.v; } constexpr bool operator< ( const old& o ) const { return v < o.v; } };
			struct loose { int v; constexpr weak operator<=> ( const loose& o ) const { return v / 10 <=> o.v / 10; } constexpr bool operator== ( const loose& o ) const { return v / 10 == o.v / 10; } };
			struct holds { old one; int two; strong operator<=> ( const holds& ) const = default; };
			struct floats { old one; double d; partial operator<=> ( const floats& ) const = default; };
			struct mixed { int a; loose b; auto operator<=> ( const mixed& ) const = default; };
			struct real { int a; float f; auto operator<=> ( const real& ) const = default; };
			static_assert ( same < decltype ( mixed { } <=> mixed { } ), weak > && same < decltype ( real { } <=> real { } ), partial > );
			int failed ( ) { double hole = 0.0; hole = hole / hole;
				return holds { { 1 }, 9 } < holds { { 2 }, 0 } && holds { { 2 }, 1 } > holds { { 2 }, 0 } && ( floats { { 1 }, hole } <=> floats { { 1 }, 1 } ).v == 2 && ( floats { { 0 }, hole } <=> floats { { 1 }, 1 } ) < 0
					&& ( mixed { 1, { 11 } } <=> mixed { 1, { 12 } } ) == 0 && mixed { 1, { 11 } } == mixed { 1, { 19 } } && !( real { 1, 2 } < real { 1, 2 } ) ? 0 : 1; }
		)",
		R"(
			struct plain { }; struct link { int& r; bool operator== ( const link& ) const = default; };
			struct holds { plain p; bool operator== ( const holds& ) const = default; auto operator<=> ( const holds& ) const = default; };
			union either { int a; float b; bool operator== ( const either& ) const = default; };
			struct rest { int a; strong operator<=> ( const rest& ) const = default; bool operator< ( const rest& ) const = default; bool operator!= ( const rest& ) const = default; };
			struct later { int a, b; bool operator== ( const later& ) const; }; bool later::operator== ( const later& ) const = default;
			template < class t > struct two { t a, b; auto operator<=> ( const two& ) const = default; };
			template < class t > concept equals = requires ( t a ) { a == a; }; template < class t > concept orders = requires ( t a ) { a <=> a; };
			static_assert ( !equals < link > && !equals < holds > && !orders < holds > && !equals < either > && equals < rest > && orders < two < int > > && !orders < two < plain > > );
			int failed ( ) { bool ( rest::*less ) ( const rest& ) const = &rest::operator<; bool ( rest::*equal ) ( const rest& ) const = &rest::operator==;
				return ( rest { 1 }.*less ) ( rest { 2 } ) && ( rest { 2 }.*equal ) ( rest { 2 } ) && rest { 1 } != rest { 2 } && later { 1, 2 } == later { 1, 2 } && !( later { 1, 2 } == later { 1, 3 } ) && two < int > { 1, 2 } < two < int > { 1, 3 } ? 0 : 1; }
		)",
		R"(
			int steps = 0;
			struct counted { int v; bool operator== ( const counted& o ) const { steps++; return v == o.v; } };
			struct row { counted c [ 4 ]; bool operator== ( const row& ) const = default; };
			int failed ( ) { row a { { { 1 }, { 2 }, { 3 }, { 4 } } }, b { { { 1 }, { 9 }, { 3 }, { 4 } } };
				return !( a == b ) && steps == 2 && a == a && steps == 6 ? 0 : 1; }
		)"
	};
	const char* names [ 5 ] = {
		"[expr.spaceship] the categories of numbers, enums and pointers", "[class.compare.default] bases, arrays and bit-fields in order", "[class.spaceship]/2 orders put together from == and <",
		"[class.compare] deleted, secondary and out of class comparisons", "[class.compare.default]/6 stops at the first difference"
	};

	for ( int32_t i = 0; i < 5; i++ ) {

		stock::writer whole;

		whole.add ( orderings ).add ( bodies [ i ] );
		language_runs ( whole.get ( ), names [ i ], report );

	}

	conform_refused ( "struct s {\n\tint operator== ( const s& ) const = default;\n};\n", "a defaulted operator== returns bool", 2, 6, report );
	conform_refused ( "auto x = 1 <=> 2;\n", "<=> gives a std::strong_ordering here; include <compare>", 1, 12, report );
	conform_refused ( "struct plain { };\nstruct s { plain p; bool operator== ( const s& ) const = default; };\nbool f ( s a ) {\n\treturn a == a;\n}\n", "operator== is deleted, because values of type plain do not compare that way", 4, 11, report );

}

void tests::subscripts_take_any_number_of_values ( check& report ) {

	language_runs ( R"(
		struct point { int x, y; };
		struct grid { int cells [ 6 ]; int& operator[] ( int x, int y ) { return cells [ y * 3 + x ]; } int operator[] ( ) const { return 77; } int operator[] ( point p ) const { return cells [ p.y * 3 + p.x ]; }
			template < class... more > int operator[] ( const char*, more... all ) const { return sizeof... ( all ); } };
		struct flat { static int operator[] ( int a, int b ) { return a - b; } static int operator() ( int a ) { return a * 2; } };
		struct text { const char* letters; operator const char* ( ) const { return letters; } };
		template < class... each > int count ( const grid& g, each... all ) { return g [ "", all... ]; }
		int failed ( ) { grid g { }; g [ 2, 1 ] = 5; const grid& seen = g; flat f; text t { "abc" };
			return g.cells [ 5 ] == 5 && seen [ ] == 77 && seen [ { 2, 1 } ] == 5 && count ( g, 1, 2, 3 ) == 3 && f [ 9, 4 ] == 5 && f ( 4 ) == 8 && flat::operator() ( 3 ) == 6 && t [ 1 ] == 'b' && 2 [ "abc" ] == 'c' ? 0 : 1; }
	)", "[over.sub] any number of values, braces and packs", report );
	conform_refused ( "int f ( int* p ) {\n\treturn p [ 1, 2 ];\n}\n", "[ ] on an array or a pointer takes one number", 2, 11, report );
	conform_refused ( "struct s { };\nint f ( s v ) {\n\treturn v [ 1 ];\n}\n", "s has no operator[]", 3, 11, report );

}

void tests::object_parameters_are_named_and_deduced ( check& report ) {

	const char* names [ 4 ] = { "?f@s@@SAH_VU1@H@Z", "?g@s@@SA?A?<auto>@@_VAEAU1@@Z", "?h@@YA?A?<auto>@@PEAH@Z", "?k@@YA?A?<decltype-auto>@@XZ" };

	language_runs ( R"(
		template < class a, class b > constexpr bool same = false;
		template < class a > constexpr bool same < a, a > = true;
		struct chain { int v = 4;
			template < class self > auto&& get ( this self&& me ) { return static_cast < self&& > ( me ).v; }
			int copy ( this chain c, int n = 2 ) { c.v += n; return c.v; }
			int kind ( this const chain& ) { return 1; } int kind ( this chain& ) { return 2; } int kind ( this chain&& ) { return 3; }
			int inside ( ) { return copy ( 1 ) * 10 + kind ( ); }
			int outside ( this chain& c, int k );
			int operator+ ( this const chain& a, int b ) { return a.v + b; } int operator() ( this chain a, int x ) { return a.v * x; } int operator[] ( this chain& a, int i ) { return a.v - i; }
			explicit operator bool ( this const chain& a ) { return a.v != 0; } };
		int chain::outside ( this chain& c, int k ) { return c.v = k; }
		struct pad { int p = 9; }; struct derived : pad, chain { int w = 7; };
		struct root { template < class self > int twice ( this const self& me ) { return me.count ( ) * 2; } }; struct leaf : root { int count ( ) const { return 5; } };
		struct mixed { int f ( int ) { return 1; } int f ( this mixed&, long long ) { return 2; } };
		int failed ( ) { chain c; const chain fixed; derived d; mixed m; int ( *free ) ( chain, int ) = &chain::copy;
			static_assert ( same < decltype ( c.get ( ) ), int& > && same < decltype ( fixed.get ( ) ), const int& > && same < decltype ( chain { }.get ( ) ), int&& > );
			if ( c.copy ( ) != 6 || c.v != 4 || c.kind ( ) != 2 || fixed.kind ( ) != 1 || chain { }.kind ( ) != 3 || c.inside ( ) != 52 ) return 1;
			if ( d.get ( ) != 4 || d.outside ( 8 ) != 8 || d.v != 8 || d.p != 9 || leaf { }.twice ( ) != 10 || free ( c, 3 ) != 7 ) return 2;
			return c + 1 == 5 && c ( 3 ) == 12 && c [ 1 ] == 3 && ( c ? 1 : 0 ) == 1 && m.f ( 1 ) == 1 && m.f ( 1ll ) == 2 ? 0 : 3; }
	)", "[dcl.fct]/6 members that take their object as a parameter", report );
	language_runs ( R"(
		int failed ( ) { int n = 5;
			auto factorial = [ ] ( this auto self, int k ) -> int { return k < 2 ? 1 : k * self ( k - 1 ); };
			auto climbs = [ n ] ( this const auto& self, int k ) -> int { return k == 0 ? n : 1 + self ( k - 1 ); };
			auto counts = [ & ] ( this auto ) { return n++; };
			struct wider : decltype ( climbs ) { int more = 3; }; wider w { climbs };
			counts ( );
			return factorial ( 5 ) == 120 && climbs ( 6 ) == 11 && n == 6 && w ( 2 ) == 7 ? 0 : 1; }
	)", "[expr.prim.lambda] a lambda calls itself through its object parameter and still reaches its captures", report );
	conform_names ( "struct s { int f ( this s, int ) { return 1; } auto&& g ( this s& me ) { return me.v; } int v; };\nauto* h ( int* p ) { return p; }\ndecltype ( auto ) k ( ) { return 1; }\nint use ( s a, int* p ) { return a.f ( 1 ) + a.g ( ) + *h ( p ) + k ( ); }\n",
		names, 4, "the object parameter and results written with auto get the names clang gives them on Windows", report );
	conform_refused ( "int f ( this int a ) { return a; }\n", "only a member function can take its object as a parameter", 1, 5, report );
	conform_refused ( "struct s {\n\tint f ( this s& a ) const;\n};\n", "const, volatile, &, && and mutable belong to the object parameter of this function", 2, 6, report );
	conform_refused ( "struct s {\n\tstatic int f ( this s& a );\n};\n", "a function that takes its object as a parameter cannot be static or virtual", 2, 13, report );
	conform_refused ( "auto f = [ ] ( this auto a ) mutable { };\n", "const, volatile, &, && and mutable belong to the object parameter of this function", 1, 10, report );

}

void tests::dcl_const_parameters_cannot_change ( check& report ) {

	conform_refused ( "void f ( const int x ) {\n\tx = 1;\n}\n", "cannot assign to a const value", 2, 4, report );
	conform_refused ( "void f ( int* const x ) {\n\tx++;\n}\n", "++ and -- need a value that can change", 2, 3, report );
	conform_refused ( "template < class t > void f ( const t x ) {\n\tx = 1;\n}\nvoid g ( ) { f ( 2 ); }\n", "cannot assign to a const value", 2, 4, report );
	conform_refused ( "auto f = [ ] ( const int x ) {\n\tx = 1;\n};\n", "cannot assign to a const value", 2, 4, report );
	language_runs ( R"(
		template < class a, class b > constexpr bool same = false;
		template < class a > constexpr bool same < a, a > = true;
		int g ( const int ); int g ( int x ) { x += 1; return x; }
		auto h ( const int x ) -> decltype ( &x );
		int failed ( ) {
			static_assert ( same < decltype ( &g ), int ( * ) ( int ) > );
			static_assert ( same < decltype ( h ( 1 ) ), const int* > );
			auto f = [ ] ( const int x, int y [ 2 ] ) { static_assert ( same < decltype ( x ), const int > && same < decltype ( y ), int* > ); y++; return x + *y; };
			int two [ 2 ] = { 3, 4 };
			return f ( 5, two ) == 9 && g ( 1 ) == 2 ? 0 : 1;
		}
	)", "[dcl.fct]/5 const of a parameter belongs to the definition, not to the function's type", report );

}
void tests::expr_typeid_and_dynamic_cast_read_msvc_tables ( check& report ) {

	const char* letters =
		"#ifdef _WIN32\n"
		"namespace std { class type_info { public: virtual ~type_info ( ); const char* raw_name ( ) const { return decorated; } private: mutable void* undecorated; char decorated [ 1 ]; }; }\n"
		"const char* const right [ 4 ] = { \".H\", \".?AUsquare@@\", \".?AUshape@@\", \".PEBD\" };\n"
		"#else\n"
		"namespace std { class type_info { public: virtual ~type_info ( ); const char* raw_name ( ) const { return held; } private: const char* held; }; }\n"
		"const char* const right [ 4 ] = { \"i\", \"6square\", \"5shape\", \"PKc\" };\n"
		"#endif\n"
		"int same ( const char* a, const char* b ) { while ( *a && *a == *b ) { a++; b++; } return *a == *b; }\n"
		"struct shape { virtual ~shape ( ) { } virtual int area ( ) const { return 0; } };\n"
		"struct square : shape { int s = 3; int area ( ) const override { return s * s; } };\n"
		"struct circle : shape { int r = 2; };\n"
		"struct named { virtual int id ( ) const { return 7; } };\n"
		"struct badge : square, named { int b = 5; };\n"
		"struct vroot { virtual int v ( ) const { return 1; } int x = 4; };\n"
		"struct vleft : virtual vroot { int l = 1; };\n"
		"struct vright : virtual vroot { int r = 2; };\n"
		"struct vjoin : vleft, vright { int j = 3; };\n"
		"class hidden_base { public: virtual ~hidden_base ( ) { } };\n"
		"class privately : hidden_base { public: int p = 1; hidden_base* inner ( ) { return this; } };\n"
		"int names ( int k ) { square q; shape& s = q; return same ( typeid ( int ).raw_name ( ), right [ 0 ] ) + same ( typeid ( s ).raw_name ( ), right [ 1 ] ) * 10 + same ( typeid ( shape ).raw_name ( ), right [ 2 ] ) * 100 + ( &typeid ( s ) == &typeid ( square ) ) * 1000 + same ( typeid ( const char* ).raw_name ( ), right [ 3 ] ) * 10000; }\n"
		"int casts ( int k ) { square q; circle c; shape* a = &q; shape* b = &c; shape* nothing = nullptr; square* sq = dynamic_cast < square* > ( a ); square* none = dynamic_cast < square* > ( b ); square* from_null = dynamic_cast < square* > ( nothing ); void* whole = dynamic_cast < void* > ( a ); return ( sq == &q ) + ( none == nullptr ) * 10 + ( from_null == nullptr ) * 100 + ( whole == &q ) * 1000 + sq->area ( ) * 10000; }\n"
		"int across ( int k ) { badge g; named* n = &g; square* s = dynamic_cast < square* > ( n ); badge* back = dynamic_cast < badge* > ( n ); shape* sh = dynamic_cast < shape* > ( n ); void* whole = dynamic_cast < void* > ( n ); return ( back == &g ) + ( s == &g ) * 10 + ( sh == static_cast < shape* > ( &g ) ) * 100 + ( whole == &g ) * 1000 + back->b * 10000; }\n"
		"int through_virtual ( int k ) { vjoin j; vroot* r = &j; vjoin* back = dynamic_cast < vjoin* > ( r ); vright* side = dynamic_cast < vright* > ( r ); return ( back == &j ) + ( side == static_cast < vright* > ( &j ) ) * 10 + back->j * 100 + side->r * 1000 + ( &typeid ( *r ) == &typeid ( vjoin ) ) * 10000; }\n"
		"int references ( int k ) { square q; shape& s = q; square& r = dynamic_cast < square& > ( s ); return r.s; }\n"
		"int hidden ( int k ) { privately p; hidden_base* h = p.inner ( ); return dynamic_cast < privately* > ( h ) == nullptr; }\n";
	const char* names [ 12 ] = {
		"??_R0?AUshape@@@8", "??_R4shape@@6B@", "??_R3shape@@8", "??_R2shape@@8", "??_R1A@?0A@EA@shape@@8", "??_R4badge@@6Bsquare@@@", "??_R4badge@@6Bnamed@@@",
		"??_R1BA@?0A@EA@named@@8", "??_R1A@A@3FA@vroot@@8", "??_R4vjoin@@6B@", "??_8vjoin@@7Bvleft@@@", "??_R1A@?0A@EN@hidden_base@@8"
	};
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "names(int)" ) ) ( 0 ), 11111, "[expr.typeid] typeid gives the type descriptor of the system, with its decorated name, read through the table for a polymorphic object" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "casts(int)" ) ) ( 0 ), 91111, "[expr.dynamic.cast] dynamic_cast goes down when the object is of that type, gives null when it is not or the pointer is null, and void* gives the whole object" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "across(int)" ) ) ( 0 ), 51111, "it goes across from a second base to the first and down to the whole class" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "through_virtual(int)" ) ) ( 0 ), 2311 + 10000, "and down from a virtual base" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "references(int)" ) ) ( 0 ), 3, "a reference cast gives the object" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "hidden(int)" ) ) ( 0 ), 1, "a private base is not a way down" );

	}

	back_release ( program );
	conform_names ( letters, names, 12, "the descriptors, hierarchies, base arrays and locators have the names MSVC gives them", report );
	conform_refused ( "void f ( ) {\n\tauto& p = typeid ( int );\n}\n", "typeid needs std::type_info", 2, 12, report );
	conform_refused ( "struct a { int x; };\nstruct b : a { };\nb* f ( a* p ) { return dynamic_cast < b* > ( p ); }\n", "dynamic_cast down or across needs a class with virtual functions", 3, 24, report );

}

void tests::conformance_tests ( suite& into ) {

	into.add ( "stmt_goto_jumps_forward_and_back", stmt_goto_jumps_forward_and_back );
	into.add ( "stmt_label_must_be_defined", stmt_label_must_be_defined );
	into.add ( "namespace_nameless_members_have_internal_linkage", namespace_nameless_members_have_internal_linkage );
	into.add ( "lex_hex_floats_round_correctly", lex_hex_floats_round_correctly );
	into.add ( "lex_wide_and_unicode_strings_hold_their_units", lex_wide_and_unicode_strings_hold_their_units );
	into.add ( "stmt_for_conditions_end_every_time", stmt_for_conditions_end_every_time );
	into.add ( "stmt_ranges_find_begin_and_end_beside_the_class", stmt_ranges_find_begin_and_end_beside_the_class );
	into.add ( "except_spec_follows_members_and_bases", except_spec_follows_members_and_bases );
	into.add ( "stmt_conditions_declare_and_start", stmt_conditions_declare_and_start );
	into.add ( "stmt_values_are_told_from_declarations", stmt_values_are_told_from_declarations );
	into.add ( "over_postfix_increment_takes_an_int", over_postfix_increment_takes_an_int );
	into.add ( "class_ctor_builds_objects", class_ctor_builds_objects );
	into.add ( "class_dtor_runs_in_reverse_order", class_dtor_runs_in_reverse_order );
	into.add ( "class_copy_and_move_run_their_constructors", class_copy_and_move_run_their_constructors );
	into.add ( "class_derived_holds_its_bases", class_derived_holds_its_bases );
	into.add ( "class_virtual_bases_are_shared", class_virtual_bases_are_shared );
	into.add ( "expr_conditional_reads_only_its_branch", expr_conditional_reads_only_its_branch );
	into.add ( "expr_conditional_joins_pointer_qualifiers", expr_conditional_joins_pointer_qualifiers );
	into.add ( "class_virtual_calls_reach_the_final_overrider", class_virtual_calls_reach_the_final_overrider );
	into.add ( "class_virtual_calls_reach_every_base", class_virtual_calls_reach_every_base );
	into.add ( "class_overriders_may_return_a_derived_class", class_overriders_may_return_a_derived_class );
	into.add ( "class_defaulted_copies_do_not_move", class_defaulted_copies_do_not_move );
	into.add ( "class_a_declared_move_takes_the_copies_away", class_a_declared_move_takes_the_copies_away );
	into.add ( "class_windows_tables_hold_what_cl_puts_there", class_windows_tables_hold_what_cl_puts_there );
	into.add ( "expr_new_and_delete_build_and_free_objects", expr_new_and_delete_build_and_free_objects );
	into.add ( "class_static_members_live_once", class_static_members_live_once );
	into.add ( "class_conv_functions_convert_objects", class_conv_functions_convert_objects );
	into.add ( "stmt_static_locals_start_once", stmt_static_locals_start_once );
	into.add ( "temp_variadic_packs_expand_and_fold", temp_variadic_packs_expand_and_fold );
	into.add ( "temp_alias_variable_and_derived_templates", temp_alias_variable_and_derived_templates );
	into.add ( "expr_lambda_captures_this", expr_lambda_captures_this );
	into.add ( "expr_lambda_generic_calls_deduce", expr_lambda_generic_calls_deduce );
	into.add ( "expr_const_constexpr_calls_run_at_compile_time", expr_const_constexpr_calls_run_at_compile_time );
	into.add ( "dcl_init_designated_members", dcl_init_designated_members );
	into.add ( "cpp_embed_and_using_enum", cpp_embed_and_using_enum );
	into.add ( "class_compare_defaulted_and_rewritten", class_compare_defaulted_and_rewritten );
	into.add ( "temp_concepts_constrain_templates", temp_concepts_constrain_templates );
	into.add ( "temp_template_template_parameters", temp_template_template_parameters );
	into.add ( "basic_thread_local_has_one_copy_per_thread", basic_thread_local_has_one_copy_per_thread );
	into.add ( "basic_link_names_match_msvc", basic_link_names_match_msvc );
	into.add ( "names_of_auto_values_carry_their_type", names_of_auto_values_carry_their_type );
	into.add ( "names_of_arrays_match_msvc", names_of_arrays_match_msvc );
	into.add ( "names_of_const_parameters_match_msvc", names_of_const_parameters_match_msvc );
	into.add ( "comparisons_follow_the_standard", comparisons_follow_the_standard );
	into.add ( "subscripts_take_any_number_of_values", subscripts_take_any_number_of_values );
	into.add ( "object_parameters_are_named_and_deduced", object_parameters_are_named_and_deduced );
	into.add ( "dcl_const_parameters_cannot_change", dcl_const_parameters_cannot_change );
	into.add ( "expr_typeid_and_dynamic_cast_read_msvc_tables", expr_typeid_and_dynamic_cast_read_msvc_tables );

}