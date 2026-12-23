#include "tests/compile_front_tests/compile_front_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "stock/memory/allocator/allocator.h"
#include "code/compile/front/translate/translate.h"
#include "code/compile/front/supplied/supplied.h"
#include "code/build/driver/driver.h"
#include "code/reflect/gather/gather.h"
#include "code/reflect/emit/emit.h"

stock::text tests::front_spell ( const code::expander& from ) {

	stock::writer joined;

	for ( const code::piece& one : from.out ) {

		if ( one.kind == code::token_kind::END )
			break;

		if ( !joined.empty ( ) )
			joined.letter ( ' ' );

		joined.add ( one.letters, one.size );

	}

	return stock::text ( joined.get ( ), joined.size ( ) );

}

bool tests::front_expand ( const char* letters, stock::text& spelled, code::problems& report ) {

	code::name_table names;
	code::expander into;
	code::expand_settings settings;
	bool fine = code::expand_text ( "test.cpp", letters, stock::length ( letters ), settings, names, into, report );

	spelled = front_spell ( into );

	return fine;

}

bool tests::front_has_problem ( const code::problems& report, int32_t line, int32_t column, const char* part ) {

	for ( const code::problem& one : report.items )
		if ( ( line == 0 || one.line == line ) && ( column == 0 || one.column == column ) && one.message.find ( part ) >= 0 )
			return true;

	return false;

}

void tests::names_intern_once_and_keep_keywords_first ( check& report ) {

	code::name_table names;

	code::names_start ( names, os::system_kind::WINDOWS );
	report.same ( code::names_find ( names, "static", 6 ), code::KEYWORD_STATIC, "keywords take the first ids in order" );
	report.same ( code::names_find ( names, "_Pragma", 7 ), code::KEYWORD_PRAGMA_OPERATOR, "including the last one" );

	int32_t first = code::names_intern ( names, "speed" );

	report.same ( code::names_intern ( names, "speed" ), first, "a name interned twice keeps its id" );
	report.expect ( code::names_is ( names, first, "speed" ) && code::names_size ( names, first ) == 5, "and its letters" );

	stock::writer many;

	for ( int32_t i = 0; i < 5000; i++ ) {

		many.clear ( );
		many.add ( "name_" ).number ( i );
		code::names_intern ( names, many.get ( ), many.size ( ) );

	}

	report.same ( code::names_find ( names, "name_4321", 9 ), first + 1 + 4321, "thousands of names stay findable after growing" );
	report.same ( code::names_find ( names, "name_5000", 9 ), -1, "and an unknown name is not found" );

}

void tests::expand_replaces_object_and_function_macros ( check& report ) {

	code::problems problems;
	stock::text spelled;

	report.expect ( front_expand ( "#define TWO 2\n#define ADD( a, b ) ( ( a ) + ( b ) )\nint x = ADD ( TWO, 3 );\n#define EMPTY\nEMPTY int ADD;\n#undef TWO\nTWO", spelled, problems ), "plain macros expand without problems" );
	report.same ( spelled, "int x = ( ( 2 ) + ( 3 ) ) ; int ADD ; TWO", "objects, calls, a function macro named without ( and #undef" );

	code::name_table names;
	code::expander into;
	code::expand_settings settings;
	const char* letters = "#define AT __LINE__\nint a = AT;\n  int b = __COUNTER__ + __COUNTER__;\n";

	settings.defines.push ( stock::text ( "LATHE_MODULE=1" ) );
	settings.defines.push ( stock::text ( "PLAIN" ) );
	code::expand_text ( "made.cpp", letters, stock::length ( letters ), settings, names, into, problems );
	report.same ( front_spell ( into ), "int a = 2 ; int b = 0 + 1 ;", "__LINE__ is the line of the use and __COUNTER__ counts" );
	report.expect ( into.out.count ( ) > 7 && into.out [ 5 ].line == 3 && into.out [ 5 ].column == 3, "tokens keep their line and column" );

	code::expander second;
	code::name_table other;

	code::expand_text ( "made.cpp", "LATHE_MODULE PLAIN __cplusplus __INT32_TYPE__", 45, settings, other, second, problems );
	report.same ( front_spell ( second ), "1 1 202002L int", "command line and predefined macros" );
	report.same ( problems.errors, 0, "no errors along the way" );

}

void tests::expand_stringizes_and_pastes ( check& report ) {

	code::problems problems;
	stock::text spelled;

	front_expand ( "#define STR( x ) #x\n#define CAT( a, b ) a ## b\n#define XSTR( x ) STR ( x )\n#define N 42\nSTR ( a  \"b\\n\"   c ) CAT ( x, 1 ) CAT ( , y ) CAT ( z, ) XSTR ( N ) STR ( N ) CAT ( N, N )", spelled, problems );
	report.same ( spelled, "\"a \\\"b\\\\n\\\" c\" x1 y z \"42\" \"N\" NN", "# quotes the raw argument, ## joins names and handles empty sides" );
	report.same ( problems.errors, 0, "no errors" );

	code::problems broken;

	front_expand ( "#define CAT( a, b ) a ## b\nCAT ( +, - )", spelled, broken );
	report.expect ( front_has_problem ( broken, 2, 1, "does not give a valid token" ), "pasting two marks that do not make one is an error at the use" );

	code::problems ends;

	front_expand ( "#define BAD ## x\n#define WORSE( a ) # b", spelled, ends );
	report.expect ( front_has_problem ( ends, 1, 13, "either end" ) && front_has_problem ( ends, 2, 20, "must be followed by a macro parameter" ), "## at an end and # without a parameter are refused" );

}

void tests::expand_paints_names_that_would_recurse ( check& report ) {

	code::problems problems;
	stock::text spelled;

	front_expand ( "#define foo foo bar\n#define bar foo\nfoo", spelled, problems );
	report.same ( spelled, "foo foo", "a macro never expands inside itself" );
	front_expand ( "#define f( a ) a * g\n#define g( a ) f ( a )\nf ( 2 ) ( 9 )", spelled, problems );
	report.same ( spelled, "2 * 9 * g", "the standard's rescanning example" );
	front_expand ( "#define self( x ) self ( x + 1 )\nself ( self ( 0 ) )", spelled, problems );
	report.same ( spelled, "self ( self ( 0 + 1 ) + 1 )", "a painted name stays painted in arguments" );
	report.same ( problems.errors, 0, "no errors" );

}

void tests::expand_counts_lines_as_told ( check& report ) {

	code::problems problems;
	stock::text spelled;

	front_expand ( "__LINE__\n#line 40\n\n__LINE__\n#line 017 \"other.c\"\n__LINE__ __FILE__\n#define AT 90\n#define NAMED \"third.c\"\n#line AT NAMED\n__LINE__ __FILE__\n# 7 \"fourth.c\" 2 3\n__LINE__ \\\n__LINE__ __FILE__\n#line 5 \\\n \"fifth.c\"\n__LINE__ __FILE__", spelled, problems );
	report.same ( spelled, "1 41 17 \"other.c\" 90 \"third.c\" 7 8 \"fourth.c\" 5 \"fifth.c\"", "the line after #line has its number and the file its name" );
	report.same ( problems.errors, 0, "no errors" );

	problems.clear ( );
	front_expand ( "#line 200 \"made.c\"\nint a;\n#error here", spelled, problems );
	report.expect ( problems.count ( ) == 1 && problems.items [ 0 ].file == "made.c" && problems.items [ 0 ].line == 201, "an error is told at the place #line gives" );

	const char* const refused [ 4 ] = { "#line", "#line x", "#line 2147483648", "#line 3 L\"a\"" };

	for ( const char* letters : refused ) {

		problems.clear ( );
		front_expand ( letters, spelled, problems );
		report.same ( problems.errors, 1, letters );

	}

}

void tests::expand_spreads_variadic_arguments ( check& report ) {

	code::problems problems;
	stock::text spelled;

	front_expand ( "#define V( f, ... ) f ( __VA_ARGS__ )\n#define O( x, ... ) x __VA_OPT__ ( , ) __VA_ARGS__\nV ( g, 1, ( 2, 3 ) ) V ( h ) O ( a ) O ( b, c )", spelled, problems );
	report.same ( spelled, "g ( 1 , ( 2 , 3 ) ) h ( ) a b , c", "__VA_ARGS__ keeps commas and __VA_OPT__ shows only with arguments" );

	front_expand ( "#define L( f, rest... ) s ( f, ## rest )\n#define A( all... ) m ( all ) #all\n#define B( a, b... ) a [ b ] __VA_OPT__ ( some )\nL ( 1 ) L ( 1, 2, 3 ) A ( ) A ( 1, 2 ) B ( 1 ) B ( 1, 2, 3 )", spelled, problems );
	report.same ( spelled, "s ( 1 ) s ( 1 , 2 , 3 ) m ( ) \"\" m ( 1 , 2 ) \"1, 2\" 1 [ ] 1 [ 2 , 3 ] some", "a parameter followed by ... takes the rest under its own name" );

	front_expand ( "#define L( f, ... ) s ( f, ## __VA_ARGS__ )\n#define A( ... ) m ( 0, ## __VA_ARGS__ )\n#define two 2\nL ( 1 ) L ( 1, ) L ( 1, two, 3 ) A ( ) A ( two )", spelled, problems );
	report.same ( spelled, "s ( 1 ) s ( 1 , ) s ( 1 , 2 , 3 ) m ( 0 ) m ( 0 , 2 )", ", ## leaves the comma out when nothing follows the named arguments" );
	report.same ( problems.errors, 0, "no errors" );

	code::problems counted;

	front_expand ( "#define TWO( a, b ) a b\nTWO ( 1 )\nTWO ( 1, 2, 3 )\n#define NONE( ) x\nNONE ( 1 )", spelled, counted );
	report.expect ( front_has_problem ( counted, 2, 1, "takes 2 arguments but 1 were given" ), "too few arguments, at the call" );
	report.expect ( front_has_problem ( counted, 3, 1, "takes 2 arguments but 3 were given" ), "too many arguments" );
	report.expect ( front_has_problem ( counted, 5, 1, "takes no arguments" ), "an argument for a macro without parameters" );

	code::problems open;

	front_expand ( "#define F( a ) a\nint x = F ( 1, \n", spelled, open );
	report.expect ( front_has_problem ( open, 2, 9, "is not closed" ), "a call that never closes is an error at its name" );

}

void tests::expand_evaluates_conditions ( check& report ) {

	code::problems problems;
	stock::text spelled;

	front_expand ( "#define A 2\n#if A * 3 == 6 && defined ( A ) && !defined B\nyes1\n#else\nno1\n#endif\n#ifdef B\nno2\n#elif A > 5\nno3\n#elif __has_builtin ( __builtin_sqrtf ) && UNKNOWN == 0\nyes2\n#else\nno4\n#endif\n#if 0\n#if 1\nno5\n#else\nno6\n#endif\n#error not seen\n#elifndef A\nno7\n#else\nyes3\n#endif\n#if 'A' == 65 && ( -1 < 0u ) == 0 && true\nyes4\n#endif", spelled, problems );
	report.same ( spelled, "yes1 yes2 yes3 yes4", "#if, #ifdef, #elif, #elifndef, #else and nested skipping" );
	report.same ( problems.errors, 0, "no errors, and #error inside a skipped branch is quiet" );

	code::problems broken;

	front_expand ( "#if 1 +\n#endif\n#if\n#endif\n#if defined\n#endif\n#else\n#if 1\n#else\n#else\n#endif\n#if 1\n", spelled, broken );
	report.expect ( front_has_problem ( broken, 1, 0, "the #if condition cannot be read" ), "a broken condition" );
	report.expect ( front_has_problem ( broken, 3, 2, "#if needs a condition" ), "an empty condition" );
	report.expect ( front_has_problem ( broken, 5, 5, "defined needs a macro name" ), "defined without a name" );
	report.expect ( front_has_problem ( broken, 7, 2, "#else without an #if" ), "an #else with no #if" );
	report.expect ( front_has_problem ( broken, 10, 2, "a second #else" ), "two #else for one #if" );
	report.expect ( front_has_problem ( broken, 12, 2, "not closed by an #endif" ), "an #if left open at the end" );

}

void tests::expand_reports_errors_with_places ( check& report ) {

	code::problems problems;
	stock::text spelled;

	front_expand ( "int a;\n#include \"missing.h\"\n  #frobnicate\n#error stop here\n#include\n#define\n#define defined 1\n#undef __LINE__\n", spelled, problems );
	report.expect ( front_has_problem ( problems, 2, 2, "cannot find the included file \"missing.h\"" ), "a missing include names the file" );
	report.expect ( front_has_problem ( problems, 3, 4, "unknown directive #frobnicate" ), "an unknown directive" );
	report.expect ( front_has_problem ( problems, 4, 1, "#error: stop here" ), "#error carries its text" );
	report.expect ( front_has_problem ( problems, 5, 2, "#include needs a path" ), "an empty #include" );
	report.expect ( front_has_problem ( problems, 6, 2, "#define needs a macro name" ), "an empty #define" );
	report.expect ( front_has_problem ( problems, 7, 9, "cannot be a macro" ), "defined cannot be defined" );
	report.expect ( front_has_problem ( problems, 8, 8, "cannot be removed" ), "built-in macros stay" );
	report.same ( spelled, "int a ;", "and the good tokens still come through" );

}

void tests::expand_judges_only_what_is_left ( check& report ) {

	code::problems problems;
	stock::text spelled;

	front_expand ( "#define RANGE( x ) x @ \\ 0..2\n#define STR( x ) #x\n#define CAT( a, b ) a ## b\nSTR ( 1..2 @ ) CAT ( 0x, 1F )", spelled, problems );
	report.same ( spelled, "\"1..2 @\" 0x1F", "odd characters and numbers may stand in macros and between # and ##" );
	report.same ( problems.errors, 0, "no errors" );

	code::problems left;

	front_expand ( "#define RANGE( x ) x @ \\ y\nRANGE ( a )", spelled, left );
	report.same ( left.errors, 2, "one error for each character that is left" );
	report.expect ( front_has_problem ( left, 2, 1, "unexpected character 0x40" ) && front_has_problem ( left, 2, 1, "unexpected character 0x5c" ), "at the use of the macro" );
	report.same ( spelled, "a y", "and the rest comes through" );

}

void tests::expand_includes_files_once ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-expand", root ) == os::file_error::NONE, "a temporary folder" ) )
		return;

	stock::text inner = stock::path_join ( root, stock::text ( "inner" ) );

	os::folder_create ( inner );

	const char* once = "#pragma once\nonce_body\n";
	const char* guarded = "#ifndef GUARD\n#define GUARD\nguarded_body\n#endif\n";
	const char* plain = "plain_body\n";
	const char* main = "#include \"once.h\"\n#include \"once.h\"\n#include <guarded.h>\n#include \"guarded.h\"\n#define WHERE <plain.h>\n#include WHERE\n#include \"inner/plain.h\"\n#if __has_include ( \"once.h\" ) && !__has_include ( <nowhere.h> )\nfound\n#endif\n";

	os::file_save ( stock::path_join ( root, stock::text ( "once.h" ) ), once, stock::length ( once ) );
	os::file_save ( stock::path_join ( root, stock::text ( "guarded.h" ) ), guarded, stock::length ( guarded ) );
	os::file_save ( stock::path_join ( inner, stock::text ( "plain.h" ) ), plain, stock::length ( plain ) );
	os::file_save ( stock::path_join ( root, stock::text ( "main.cpp" ) ), main, stock::length ( main ) );

	code::name_table names;
	code::expander into;
	code::expand_settings settings;
	code::problems problems;

	settings.folders.push ( inner );
	settings.folders.push ( root );

	bool fine = code::expand_path ( stock::path_join ( root, stock::text ( "main.cpp" ) ), settings, names, into, problems );

	report.expect ( fine, problems.items.empty ( ) ? "the files expand" : problems.items [ 0 ].message.get ( ) );
	report.same ( front_spell ( into ), "once_body guarded_body plain_body plain_body found", "#pragma once and guards keep a file to one copy, folders are searched in order" );

	stock::text self = stock::path_join ( root, stock::text ( "self.h" ) );
	const char* loop = "#include \"self.h\"\n";
	code::name_table names_loop;
	code::expander looping;
	code::problems deep;

	os::file_save ( self, loop, stock::length ( loop ) );
	code::expand_path ( self, settings, names_loop, looping, deep );
	report.expect ( front_has_problem ( deep, 1, 1, "#include nests too deeply" ), "a file that includes itself stops with an error" );
	os::folder_remove_tree ( root );

}

void tests::expand_refuses_runaway_input ( check& report ) {

	stock::writer text;
	code::problems problems;
	stock::text spelled;

	text.add ( "#define A0 x x\n" );

	for ( int32_t i = 1; i <= 22; i++ )
		text.add ( "#define A" ).number ( i ).add ( " A" ).number ( i - 1 ).add ( " A" ).number ( i - 1 ).letter ( '\n' );

	text.add ( "A22\n" );
	text.seal ( );
	report.expect ( !front_expand ( text.get ( ), spelled, problems ) && front_has_problem ( problems, 24, 1, "too many tokens" ), "an exponential macro stops at the token limit" );

	stock::writer chain;
	code::problems deep;

	chain.add ( "#define M0 end\n" );

	for ( int32_t i = 1; i <= 5000; i++ )
		chain.add ( "#define M" ).number ( i ).add ( " M" ).number ( i - 1 ).letter ( '\n' );

	chain.add ( "M5000\n" );
	chain.seal ( );
	report.expect ( !front_expand ( chain.get ( ), spelled, deep ) && front_has_problem ( deep, 5002, 1, "nests too deeply" ), "a long macro chain stops at the nesting limit" );

	stock::writer many;
	code::problems flood;

	for ( int32_t i = 0; i < 300; i++ )
		many.add ( "#bad\n" );

	many.seal ( );
	front_expand ( many.get ( ), spelled, flood );
	report.expect ( flood.errors <= EXPAND_MOST_ERRORS && front_has_problem ( flood, 0, 0, "too many problems" ), "problems stop at a limit" );

}

void tests::expand_survives_mutated_source ( check& report ) {

	const char* seed_text = "#pragma once\n#define LIMIT( a, ... ) ( ( a ) < 4 ? __VA_ARGS__ : #a )\n#define JOIN( a, b ) a ## b\n#if defined ( LIMIT ) && 3 > 2\nint JOIN ( x, 1 ) = LIMIT ( 2, 7, 8 );\n#elif 0\n#else\n#endif\nconst char* s = \"q\\\"x\" R\"(raw)\";\n/* note */ // line\nchar c = '\\n';\n";
	stock::random_state random = stock::random_seeded ( 77 );
	int32_t size = stock::length ( seed_text );
	const char alphabet [ ] = "#()\"',\\ \n_a1<>=.*/{}";
	int32_t finished = 0;

	for ( int32_t round = 0; round < 400; round++ ) {

		stock::list < char > letters;

		letters.add ( seed_text, size );

		int32_t changes = 1 + static_cast < int32_t > ( stock::random_below ( random, 8 ) );

		for ( int32_t c = 0; c < changes; c++ ) {

			int32_t at = static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( letters.count ( ) ) ) );
			uint32_t how = stock::random_below ( random, 3 );
			char letter = round % 5 == 0 ? static_cast < char > ( stock::random_next ( random ) ) : alphabet [ stock::random_below ( random, static_cast < uint32_t > ( sizeof ( alphabet ) - 1 ) ) ];

			if ( how == 0 )
				letters [ at ] = letter;
			else if ( how == 1 )
				letters.insert ( at, letter );
			else if ( letters.count ( ) > 1 )
				letters.remove ( at );

		}

		code::name_table names;
		code::expander into;
		code::expand_settings settings;
		code::problems problems;

		code::expand_text ( "fuzz.cpp", letters.data ( ), letters.count ( ), settings, names, into, problems );

		if ( !into.out.empty ( ) && into.out.back ( ).kind == code::token_kind::END )
			finished++;

	}

	report.same ( finished, 400, "every mutated file finishes with an end token" );

}

stock::text tests::front_first_problem ( const code::problems& report ) {

	for ( const code::problem& one : report.items ) {

		if ( one.level != code::problem_level::ERROR )
			continue;

		stock::writer said;

		said.add ( one.file ).letter ( ':' ).number ( one.line ).letter ( ':' ).number ( one.column ).add ( ": " ).add ( one.message );

		return stock::text ( said.get ( ), said.size ( ) );

	}

	return stock::text ( "no problems" );

}

bool tests::front_translate ( const char* letters, code::translation& t, code::problems& report ) {

	code::unit_settings settings;

	return code::translate_text ( "test.cpp", letters, stock::length ( letters ), settings, t, report );

}

bool tests::front_sample ( const char* sample, check& report ) {

	stock::text sdk;

	if ( !code::build_sdk_folder ( sdk ) ) {

		report.skip ( "the SDK is not beside this program" );

		return false;

	}

	stock::text samples;

	if ( !driver_samples ( samples ) ) {

		report.skip ( "the sample games are not beside this checkout" );

		return false;

	}

	stock::text folder = stock::path_join ( samples, stock::text ( stock::writer ( ).add ( sample ).add ( "/module" ).get ( ) ) );
	code::build_request asked;

	if ( !report.expect ( code::build_gather_folder ( folder, asked ), "the sample's module folder is found" ) )
		return false;

	code::unit_settings settings;
	int32_t units = 0;
	bool fine = true;

	settings.folders.push ( sdk );
	settings.folders.push ( folder );
	settings.defines.push ( stock::text ( "LATHE_MODULE=1" ) );

	for ( const stock::text& source : asked.sources ) {

		if ( !source.ends ( ".cpp" ) )
			continue;

		code::translation* unit = stock::create < code::translation > ( );
		code::problems problems;
		bool read = code::translate_file ( source, settings, *unit, problems );

		units++;
		fine = report.expect ( read && problems.errors == 0, front_first_problem ( problems ).get ( ) ) && fine;
		fine = report.expect ( unit->module.functions.count ( ) > 0, "each unit makes code" ) && fine;
		stock::destroy ( unit );

	}

	code::model reflected;
	code::problems gathered;
	stock::writer generated;

	if ( !report.expect ( code::gather_module ( sample, asked.sources, reflected, gathered ), "the reflection generator reads the sample" ) )
		return false;

	code::emit_module ( reflected, generated );

	code::translation* unit = stock::create < code::translation > ( );
	code::problems problems;
	bool read = code::translate_text ( "generated.cpp", generated.get ( ), generated.size ( ), settings, *unit, problems );
	bool exported = false;

	for ( const code::ir_symbol& one : unit->module.symbols )
		exported = exported || ( one.exported && one.name == "lathe_module" && one.defined );

	fine = report.expect ( read && problems.errors == 0, front_first_problem ( problems ).get ( ) ) && fine;
	fine = report.expect ( exported, "the registration exports lathe_module" ) && fine;
	stock::destroy ( unit );

	return report.expect ( units > 0, "the sample has source files" ) && fine;

}

void tests::translate_reads_glean_and_its_registration ( check& report ) {

	front_sample ( "glean", report );

}

void tests::translate_reads_ember_and_its_registration ( check& report ) {

	front_sample ( "ember", report );

}

void tests::translate_lowers_a_function_to_ir ( check& report ) {

	code::translation* unit = stock::create < code::translation > ( );
	code::problems problems;
	const char* letters = "int add ( int a, int b ) {\n\treturn a + b * 2;\n}\nfloat half ( float x ) {\n\treturn x * 0.5f;\n}\nint folded ( ) {\n\treturn ( 7 * 6 + 1 ) / 2;\n}\n";

	report.expect ( front_translate ( letters, *unit, problems ), front_first_problem ( problems ).get ( ) );

	int32_t add = code::ir_symbol_find_shown ( unit->module, "add(int,int)", 12 );
	int32_t half = code::ir_symbol_find_shown ( unit->module, "half(float)", 11 );
	int32_t folded = code::ir_symbol_find_shown ( unit->module, "folded()", 8 );

	if ( !report.expect ( add >= 0 && half >= 0 && folded >= 0, "the functions get symbols named by their signature" ) ) {

		stock::destroy ( unit );

		return;

	}

	stock::writer text;

	code::ir_write_function ( unit->module, unit->module.functions [ unit->module.symbols [ add ].function ], text );
	code::ir_write_function ( unit->module, unit->module.functions [ unit->module.symbols [ half ].function ], text );
	code::ir_write_function ( unit->module, unit->module.functions [ unit->module.symbols [ folded ].function ], text );

	stock::text dump ( text.get ( ), text.size ( ) );

	report.expect ( dump.find ( "mul.i32" ) >= 0 && dump.find ( "add.i32" ) >= 0, "integer math becomes i32 operations" );
	report.expect ( dump.find ( "fmul.f32" ) >= 0 && dump.find ( "0.5f" ) >= 0, "float math stays in f32" );
	report.expect ( dump.find ( "return 21" ) >= 0, "constant math folds at compile time" );
	stock::destroy ( unit );

}

void tests::translate_refuses_what_it_does_not_support ( check& report ) {

	const char* cases [ 6 ] = {
		"struct a { int k; }; struct b { int x; }; struct c : b, a { }; struct v { virtual a* f ( ); };\nstruct d : virtual v { c* f ( ) override; };",
		"void f ( ) {\n\tauto p = typeid ( int );\n}",
		"void f ( ) {\n\tco_return;\n}",
		"void f ( ) {\n\tasm ( \"frobnicate\" );\n}",
		"int f ( ) {\n\tthread_local int n = f ( );\n\treturn n;\n}",
		"void f ( ) {\n\tthrow 1;\n}"
	};
	const char* said [ 6 ] = { "cannot be overridden by one whose result has to be moved yet", "typeid needs std::type_info", "a function that suspends needs std::coroutine_traits", "cannot assemble frobnicate", "a thread_local set at run time is not supported yet", "throw needs the option -fexceptions" };
	int32_t columns [ 6 ] = { 27, 11, 2, 8, 19, 2 };

	for ( int32_t i = 0; i < 6; i++ ) {

		code::translation* unit = stock::create < code::translation > ( );
		code::problems problems;

		front_translate ( cases [ i ], *unit, problems );
		report.expect ( front_has_problem ( problems, 2, columns [ i ], said [ i ] ), front_first_problem ( problems ).get ( ) );
		stock::destroy ( unit );

	}

}

void tests::translate_reports_type_errors_with_places ( check& report ) {

	const char* cases [ 6 ] = {
		"void f ( ) {\n\tundefined_thing = 1;\n}",
		"struct p {\n\tint x;\n};\nvoid f ( ) {\n\tp one;\n\tone.y = 2;\n}",
		"const int c = 1;\nvoid g ( ) {\n\tc = 2;\n}",
		"void h ( int a ) { }\nvoid k ( ) {\n\th ( 1, 2 );\n}",
		"int m ( ) {\n\treturn \"x\";\n}",
		"void n ( ) {\n\tint a [ 2 ] = { 1, 2, 3 };\n}"
	};
	const char* said [ 6 ] = { "undefined_thing is not declared", "has no member named y", "the left side cannot be assigned", "no h takes these arguments", "cannot convert", "too many initializers" };
	int32_t lines [ 6 ] = { 2, 6, 3, 3, 2, 2 };
	int32_t columns [ 6 ] = { 2, 6, 4, 4, 9, 24 };

	for ( int32_t i = 0; i < 6; i++ ) {

		code::translation* unit = stock::create < code::translation > ( );
		code::problems problems;

		report.expect ( !front_translate ( cases [ i ], *unit, problems ), "a broken unit does not translate" );
		report.expect ( front_has_problem ( problems, lines [ i ], columns [ i ], said [ i ] ), front_first_problem ( problems ).get ( ) );
		stock::destroy ( unit );

	}

}

void tests::compile_front_tests ( suite& into ) {

	into.add ( "translate_reads_glean_and_its_registration", translate_reads_glean_and_its_registration );
	into.add ( "translate_reads_ember_and_its_registration", translate_reads_ember_and_its_registration );
	into.add ( "translate_lowers_a_function_to_ir", translate_lowers_a_function_to_ir );
	into.add ( "translate_refuses_what_it_does_not_support", translate_refuses_what_it_does_not_support );
	into.add ( "translate_reports_type_errors_with_places", translate_reports_type_errors_with_places );

	into.add ( "names_intern_once_and_keep_keywords_first", names_intern_once_and_keep_keywords_first );
	into.add ( "expand_replaces_object_and_function_macros", expand_replaces_object_and_function_macros );
	into.add ( "expand_stringizes_and_pastes", expand_stringizes_and_pastes );
	into.add ( "expand_paints_names_that_would_recurse", expand_paints_names_that_would_recurse );
	into.add ( "expand_spreads_variadic_arguments", expand_spreads_variadic_arguments );
	into.add ( "expand_counts_lines_as_told", expand_counts_lines_as_told );
	into.add ( "expand_evaluates_conditions", expand_evaluates_conditions );
	into.add ( "expand_reports_errors_with_places", expand_reports_errors_with_places );
	into.add ( "expand_judges_only_what_is_left", expand_judges_only_what_is_left );
	into.add ( "expand_includes_files_once", expand_includes_files_once );
	into.add ( "expand_refuses_runaway_input", expand_refuses_runaway_input );
	into.add ( "expand_survives_mutated_source", expand_survives_mutated_source );

}