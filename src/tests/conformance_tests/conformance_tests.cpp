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

void tests::conformance_tests ( suite& into ) {

	into.add ( "stmt_goto_jumps_forward_and_back", stmt_goto_jumps_forward_and_back );
	into.add ( "stmt_label_must_be_defined", stmt_label_must_be_defined );
	into.add ( "namespace_nameless_members_have_internal_linkage", namespace_nameless_members_have_internal_linkage );
	into.add ( "lex_hex_floats_round_correctly", lex_hex_floats_round_correctly );

}