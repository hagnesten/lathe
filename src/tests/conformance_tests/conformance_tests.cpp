#include "tests/conformance_tests/conformance_tests.h"
#include "code/compile/front/translate/translate.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"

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

		report.expect ( stock::bytes_equal ( w, host_w, 10 ), "[lex.string] L strings are UTF-16 on Windows, with surrogate pairs above U+FFFF" );
		report.expect ( stock::bytes_equal ( s, host_s, 8 ), "u strings join and hold UTF-16" );
		report.expect ( stock::bytes_equal ( u, host_u, 12 ), "U strings hold UTF-32" );
		report.expect ( stock::bytes_equal ( e, host_e, 4 ), "u8 strings hold UTF-8 as char8_t" );
		report.expect ( j [ 0 ] == L'a' && j [ 1 ] == L'b' && j [ 2 ] == 0, "a plain string joins a wide one and takes its prefix" );
		report.expect ( r [ 0 ] == L'x' && r [ 1 ] == L'\\' && r [ 2 ] == L'y' && r [ 3 ] == 0, "a raw wide string keeps its backslash" );
		report.same ( reinterpret_cast < number > ( back_function ( program, "sizes()" ) ) ( ), 8 * 100 + 16 * 10 + 3, "sizeof counts code units with the terminator" );
		report.expect ( g [ 0 ] == L'g' && g [ 1 ] == L'o' && g [ 2 ] == 0 && g [ 7 ] == 0, "a wide array is set from a wide string and the rest is zero" );
		report.same ( reinterpret_cast < number > ( back_function ( program, "local()" ) ) ( ), 0xE9 + 't' + 8, "a local char16_t array takes its length from the string" );
		report.same ( reinterpret_cast < number > ( back_function ( program, "units()" ) ) ( ), 0xE9 + 0x4E2D + 0x1F600, "wide and Unicode character literals" );

	}

	back_release ( program );
	conform_refused ( "const void* f ( ) {\n\treturn L\"a\" u\"b\";\n}\n", "different encoding prefixes", 2, 14, report );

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

void tests::conformance_tests ( suite& into ) {

	into.add ( "stmt_goto_jumps_forward_and_back", stmt_goto_jumps_forward_and_back );
	into.add ( "stmt_label_must_be_defined", stmt_label_must_be_defined );
	into.add ( "namespace_nameless_members_have_internal_linkage", namespace_nameless_members_have_internal_linkage );
	into.add ( "lex_hex_floats_round_correctly", lex_hex_floats_round_correctly );
	into.add ( "lex_wide_and_unicode_strings_hold_their_units", lex_wide_and_unicode_strings_hold_their_units );
	into.add ( "stmt_conditions_declare_and_start", stmt_conditions_declare_and_start );
	into.add ( "over_postfix_increment_takes_an_int", over_postfix_increment_takes_an_int );

}