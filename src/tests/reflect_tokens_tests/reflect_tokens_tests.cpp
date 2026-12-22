#include "tests/reflect_tokens_tests/reflect_tokens_tests.h"
#include "code/reflect/constants/constants.h"
#include "stock/strings/writer/writer.h"
#include "stock/memory/bytes/bytes.h"

int32_t tests::reflect_lex_all ( const char* letters, stock::list < code::token >& out, code::problems& report ) {

	code::lexer state;
	code::token one;

	out.clear ( );
	code::lex_start ( state, letters, stock::length ( letters ), "test.h", &report );

	while ( code::lex ( state, one ) )
		out.push ( one );

	return out.count ( );

}

code::constant_result tests::reflect_evaluate ( const char* letters ) {

	stock::list < code::token > tokens;
	code::problems report;

	reflect_lex_all ( letters, tokens, report );

	return code::constant_evaluate ( letters, tokens.data ( ), tokens.count ( ), nullptr, 0 );

}

void tests::tokens_read_names_numbers_marks_and_positions ( check& report ) {

	const char* letters = "int a = 0x1F;\n\tb += 1'000u;";
	stock::list < code::token > tokens;
	code::problems problems;

	report.same ( reflect_lex_all ( letters, tokens, problems ), 9, "nine tokens" );
	report.same ( problems.count ( ), 0, "no problems" );

	if ( tokens.count ( ) != 9 )
		return;

	report.expect ( code::token_is ( letters, tokens [ 0 ], "int" ) && tokens [ 0 ].line == 1 && tokens [ 0 ].column == 1, "a name at 1:1" );
	report.expect ( ( tokens [ 0 ].flags & TOKENS_LINE_START ) != 0, "the first token starts a line" );
	report.expect ( code::token_is ( letters, tokens [ 1 ], "a" ) && tokens [ 1 ].column == 5 && ( tokens [ 1 ].flags & TOKENS_SPACE_BEFORE ), "a name after a space" );
	report.expect ( code::token_mark ( tokens [ 2 ], "=" ), "an equals mark" );
	report.expect ( tokens [ 3 ].kind == code::token_kind::NUMBER && tokens [ 3 ].size == 4 && tokens [ 3 ].column == 9, "a hex number" );
	report.expect ( code::token_mark ( tokens [ 4 ], ";" ) && tokens [ 4 ].column == 13, "a semicolon right after" );
	report.expect ( code::token_is ( letters, tokens [ 5 ], "b" ) && tokens [ 5 ].line == 2 && tokens [ 5 ].column == 2 && ( tokens [ 5 ].flags & TOKENS_LINE_START ), "the second line, after a tab" );
	report.expect ( code::token_mark ( tokens [ 6 ], "+=" ), "a compound mark" );
	report.same ( code::token_text ( letters, tokens [ 7 ] ), "1'000u", "a number with a separator and a suffix" );
	report.expect ( code::token_mark ( tokens [ 8 ], ";" ) && tokens [ 8 ].line == 2 && tokens [ 8 ].column == 13, "the last mark" );

}

void tests::tokens_read_every_number_form ( check& report ) {

	const number_case cases [ ] = {

		{ "0", 0 },
		{ "123", 123 },
		{ "1'000'000", 1000000 },
		{ "0x1F", 31 },
		{ "0XdeadBEEF", 0xDEADBEEF },
		{ "0b1010", 10 },
		{ "0B1'0", 2 },
		{ "017", 15 },
		{ "12u", 12, false, true },
		{ "12ul", 12, false, true },
		{ "12LL", 12 },
		{ "12uLL", 12, false, true },
		{ "12llu", 12, false, true },
		{ "12z", 12 },
		{ "12uz", 12, false, true },
		{ "18446744073709551615u", LATHE_UINT64_MOST, false, true },
		{ "0xFFFFFFFFFFFFFFFF", LATHE_UINT64_MOST, false, true },
		{ "9223372036854775807", LATHE_INT64_MOST },
		{ "12_km", 12 },
		{ "1.5", 0, true },
		{ ".5", 0, true },
		{ "1.", 0, true },
		{ "1e10", 0, true },
		{ "1E-3", 0, true },
		{ "1.5e+3f", 0, true },
		{ "0x1.8p3", 0, true },
		{ "0x.8P-1", 0, true },
		{ "0x1p0L", 0, true },
		{ "1.0f16", 0, true },
		{ "1.0BF16", 0, true },
		{ "1.5_m", 0, true },
		{ "1'0.0'1e1'0", 0, true }

	};

	for ( const number_case& each : cases ) {

		stock::list < code::token > tokens;
		code::problems problems;
		stock::writer what;

		reflect_lex_all ( each.letters, tokens, problems );
		what.add ( each.letters ).add ( " reads as one good number" );

		bool one = tokens.count ( ) == 1 && tokens [ 0 ].kind == code::token_kind::NUMBER && tokens [ 0 ].size == stock::length ( each.letters );

		report.expect ( one && problems.count ( ) == 0 && ( tokens [ 0 ].flags & TOKENS_BROKEN ) == 0, what.take ( ).get ( ) );

		if ( !one )
			continue;

		code::number_form form;

		code::number_read ( each.letters, tokens [ 0 ].size, form );
		what.clear ( );
		what.add ( each.letters ).add ( " has the right kind and value" );
		report.expect ( form.valid && form.floating == each.floating && ( each.floating || ( form.value == each.value && form.is_unsigned == each.is_unsigned ) ), what.take ( ).get ( ) );

	}

}

void tests::tokens_refuse_malformed_numbers ( check& report ) {

	const char* cases [ ] = { "0x", "0b", "0b2", "09", "08", "1'a", "0x1.8", "1e", "1.5e", "12lL", "12abc", "1.5u", "99999999999999999999", "0x1p", "12uu", "1.5ff" };

	for ( const char* each : cases ) {

		stock::list < code::token > tokens;
		code::problems problems;
		stock::writer what;

		reflect_lex_all ( each, tokens, problems );
		what.add ( each ).add ( " is one broken number with one problem" );
		report.expect ( tokens.count ( ) == 1 && ( tokens [ 0 ].flags & TOKENS_BROKEN ) && problems.count ( ) == 1 && problems.has ( "malformed number" ), what.take ( ).get ( ) );

	}

	code::number_form form;

	report.expect ( !code::number_read ( "99999999999999999999", 20, form ) && form.overflow, "an integer past 64 bits overflows" );

}

void tests::tokens_read_character_and_string_literals ( check& report ) {

	const constant_case characters [ ] = {

		{ "'a'", 97 },
		{ "'\\n'", 10 },
		{ "'\\x41'", 65 },
		{ "'\\101'", 65 },
		{ "'\\''", 39 },
		{ "'\\xFF'", -1 },
		{ "u8'a'", 97 },
		{ "L'\\u00e9'", 0xE9 },
		{ "U'\\U0001F600'", 0x1F600 },
		{ "u'\xC3\xA9'", 0xE9 },
		{ "'ab'", 0x6162 }

	};

	for ( const constant_case& each : characters ) {

		stock::list < code::token > tokens;
		code::problems problems;
		int64_t value = 0;
		stock::writer what;

		reflect_lex_all ( each.letters, tokens, problems );
		what.add ( each.letters ).add ( " is one character with the right value" );
		report.expect ( tokens.count ( ) == 1 && tokens [ 0 ].kind == code::token_kind::CHARACTER && problems.count ( ) == 0 && code::character_value ( each.letters, tokens [ 0 ].size, value ) && value == each.value, what.take ( ).get ( ) );

	}

	const char* strings [ ] = { "\"hi\\tthere\"", "u8\"x\"", "R\"(a\\nb)\"", "R\"x(a)\"b)x\"", "LR\"(z)\"", "\"abc\"sv", "\"\\u00e9\"", "\"\"" };
	const char* values [ ] = { "hi\tthere", "x", "a\\nb", "a)\"b", "z", "abc", "\xC3\xA9", "" };

	for ( int32_t i = 0; i < 8; i++ ) {

		stock::list < code::token > tokens;
		code::problems problems;
		stock::text value;
		stock::writer what;

		reflect_lex_all ( strings [ i ], tokens, problems );
		what.add ( strings [ i ] ).add ( " is one string with the right value" );

		bool one = tokens.count ( ) == 1 && tokens [ 0 ].kind == code::token_kind::STRING && tokens [ 0 ].size == stock::length ( strings [ i ] ) && problems.count ( ) == 0;

		report.expect ( one && code::string_value ( strings [ i ], tokens [ 0 ].size, value ) && value == values [ i ], what.take ( ).get ( ) );

	}

	stock::list < code::token > tokens;
	code::problems problems;
	const char* spanning = "R\"(a\nb)\" x";

	reflect_lex_all ( spanning, tokens, problems );
	report.expect ( tokens.count ( ) == 2 && tokens [ 1 ].line == 2 && tokens [ 1 ].column == 5, "a raw string keeps counting lines" );

}

void tests::tokens_report_unclosed_literals_and_comments ( check& report ) {

	const char* cases [ ] = { "\"abc\nx", "'a\nx", "''", "R\"(abc", "/* abc", "R\"a very long delimiter(x)a very long delimiter\"" };
	const char* messages [ ] = { "string is not closed", "character is not closed", "character literal is empty", "raw string is not closed", "comment is not closed", "raw string delimiter is not valid" };

	for ( int32_t i = 0; i < 6; i++ ) {

		stock::list < code::token > tokens;
		code::problems problems;
		stock::writer what;

		reflect_lex_all ( cases [ i ], tokens, problems );
		what.add ( "reports: " ).add ( messages [ i ] );
		report.expect ( problems.has ( messages [ i ] ), what.take ( ).get ( ) );

	}

	stock::list < code::token > tokens;
	code::problems problems;

	reflect_lex_all ( "\"abc\nnext", tokens, problems );
	report.expect ( tokens.count ( ) == 2 && code::token_is ( "\"abc\nnext", tokens [ 1 ], "next" ) && tokens [ 1 ].line == 2, "an open string ends at the line end" );
	reflect_lex_all ( "a @ b", tokens, problems );
	report.expect ( tokens.count ( ) == 3 && tokens [ 1 ].kind == code::token_kind::OTHER && problems.has ( "unexpected character 0x40" ), "a stray character is its own token" );

}

void tests::tokens_read_every_operator_and_digraph ( check& report ) {

	const char* letters = "{ } [ ] ( ) ; , ? ~ : :: . ... .* -> ->* - -- -= + ++ += * *= / /= % %= ^ ^= & && &= | || |= = == ! != < <= <=> << <<= > >= >> >>= # ##";
	stock::list < code::token > tokens;
	code::problems problems;
	int32_t words = 0;
	bool same = true;

	reflect_lex_all ( letters, tokens, problems );

	for ( int32_t at = 0; letters [ at ]; ) {

		char word [ 8 ] = { };
		int32_t used = 0;

		while ( letters [ at ] && letters [ at ] != ' ' && used < 7 )
			word [ used++ ] = letters [ at++ ];

		while ( letters [ at ] == ' ' )
			at++;

		same = same && words < tokens.count ( ) && tokens [ words ].kind == code::token_kind::MARK && tokens [ words ].mark == code::mark_of ( word );
		words++;

	}

	report.same ( tokens.count ( ), words, "one token per operator" );
	report.expect ( same, "every operator reads as itself" );
	report.same ( problems.count ( ), 0, "no problems" );

	reflect_lex_all ( "<% %> <: :> %: %:%:", tokens, problems );
	report.expect ( tokens.count ( ) == 6 && code::token_mark ( tokens [ 0 ], "{" ) && code::token_mark ( tokens [ 1 ], "}" ) && code::token_mark ( tokens [ 2 ], "[" ) && code::token_mark ( tokens [ 3 ], "]" ) && code::token_mark ( tokens [ 4 ], "#" ) && code::token_mark ( tokens [ 5 ], "##" ), "digraphs read as the marks they stand for" );

	reflect_lex_all ( "a<::b", tokens, problems );
	report.expect ( tokens.count ( ) == 4 && code::token_mark ( tokens [ 1 ], "<" ) && code::token_mark ( tokens [ 2 ], "::" ), "<:: is a less-than and a scope" );

	reflect_lex_all ( "a<::>", tokens, problems );
	report.expect ( tokens.count ( ) == 3 && code::token_mark ( tokens [ 1 ], "[" ) && code::token_mark ( tokens [ 2 ], "]" ), "<::> is a digraph pair" );

	reflect_lex_all ( "a>>=b>>c", tokens, problems );
	report.expect ( tokens.count ( ) == 5 && code::token_mark ( tokens [ 1 ], ">>=" ) && code::token_mark ( tokens [ 3 ], ">>" ), "the longest mark wins" );

}

void tests::tokens_skip_comments_and_join_spliced_lines ( check& report ) {

	const char* letters = "a // x\nb /* y\n z */ c";
	stock::list < code::token > tokens;
	code::problems problems;

	reflect_lex_all ( letters, tokens, problems );
	report.expect ( tokens.count ( ) == 3 && tokens [ 1 ].line == 2 && tokens [ 2 ].line == 3 && tokens [ 2 ].column == 7, "comments are skipped and lines still count" );
	report.expect ( tokens.count ( ) == 3 && ( tokens [ 2 ].flags & TOKENS_LINE_START ), "a token after a comment that spans lines starts a line" );

	code::source_file file;
	const char* spliced = "ab\\\ncd x\\\n y";

	code::source_read ( "test.h", spliced, stock::length ( spliced ), file, problems );
	report.same ( file.tokens.count ( ), 4, "three tokens and the end" );

	if ( file.tokens.count ( ) == 4 ) {

		report.same ( code::token_text ( file.text ( ), file.tokens [ 0 ] ), "abcd", "a splice joins a name" );
		report.expect ( file.tokens [ 1 ].line == 2 && file.tokens [ 1 ].column == 4, "positions after a splice are on the next line" );
		report.expect ( file.tokens [ 2 ].line == 3 && file.tokens [ 2 ].column == 2, "positions after a second splice" );

	}

	const char* continued = "// note \\\n still note\nz";

	code::source_read ( "test.h", continued, stock::length ( continued ), file, problems );
	report.expect ( file.tokens.count ( ) == 2 && code::token_is ( file.text ( ), file.tokens [ 0 ], "z" ) && file.tokens [ 0 ].line == 3, "a splice continues a line comment" );

	const char* windows = "a\\\r\nb\r\nc";

	code::source_read ( "test.h", windows, stock::length ( windows ), file, problems );
	report.expect ( file.tokens.count ( ) == 3 && code::token_is ( file.text ( ), file.tokens [ 0 ], "ab" ) && file.tokens [ 1 ].line == 3, "carriage returns are handled" );
	report.same ( problems.count ( ), 0, "no problems" );

}

void tests::source_records_includes_defines_and_pragma_once ( check& report ) {

	const char* letters = "#pragma once\n#include \"a/b.h\"\n#include <c/d.h>\n  #  define SIZE 4\n#define TWICE(x) ((x)*2)\n#define SPACED (y)\nint x # y;\n";
	code::source_file file;
	code::problems problems;

	report.expect ( code::source_read ( "test.h", letters, stock::length ( letters ), file, problems ), "the file reads without errors" );
	report.expect ( file.pragma_once, "pragma once is noted" );
	report.same ( file.includes.count ( ), 2, "two includes" );

	if ( file.includes.count ( ) == 2 ) {

		report.expect ( file.includes [ 0 ].path == "a/b.h" && !file.includes [ 0 ].angled && file.includes [ 0 ].line == 2, "a quoted include" );
		report.expect ( file.includes [ 1 ].path == "c/d.h" && file.includes [ 1 ].angled && file.includes [ 1 ].line == 3, "an angled include" );

	}

	report.same ( file.macros.count ( ), 3, "three macros" );

	if ( file.macros.count ( ) == 3 ) {

		report.expect ( !file.macros [ 0 ].function_like && file.macros [ 0 ].count == 1 && file.macros [ 0 ].line == 4, "an object macro" );
		report.expect ( file.macros [ 1 ].function_like && file.macros [ 1 ].count == 7, "a function macro keeps its body" );
		report.expect ( !file.macros [ 2 ].function_like && file.macros [ 2 ].count == 3, "a space before ( makes an object macro" );

	}

	report.same ( file.tokens.count ( ), 6, "a # inside a line is an ordinary mark" );
	report.expect ( file.tokens.back ( ).kind == code::token_kind::END, "the last token is the end" );
	report.same ( file.lines, 8, "eight lines" );

}

void tests::source_reads_only_the_taken_branches ( check& report ) {

	const char* letters =
		"#if 0\nskipped_a\n#else\nkept_a\n#endif\n"
		"#ifdef _WIN32\nkept_b\n#else\nskipped_b\n#endif\n"
		"#ifndef GUARD\n#define GUARD\nkept_c\n#endif\n"
		"#ifndef GUARD\nskipped_c\n#endif\n"
		"#define LEVEL 3\n"
		"#if defined ( LEVEL ) && LEVEL > 2\nkept_d\n#elif 1\nskipped_d\n#else\nskipped_e\n#endif\n"
		"#if LATHE_CHECKS\nskipped_f\n#elif LEVEL == 3\nkept_e\n#endif\n"
		"#if 1\n#if 0\nskipped_g\n#elif 1\nkept_f\n#endif\n#else\n#if 1\nskipped_h\n#endif\n#endif\n"
		"#undef LEVEL\n#ifdef LEVEL\nskipped_i\n#endif\n"
		"#if 0\ndon't care about ' this or \" that\n#error not here\n#endif\n"
		"#define DEEP LEVEL_TWO + 1\n#define LEVEL_TWO 2\n#if DEEP == 3\nkept_g\n#endif\n"
		"#define SELF SELF\n#if SELF\nskipped_j\n#endif\n"
		"#if 0\n#elifdef _WIN64\nkept_h\n#endif\n"
		"#if LATHE_SDK_VERSION >= 3\nkept_i\n#else\nskipped_k\n#endif\n";
	code::source_file file;
	code::problems problems;
	stock::writer names;

	code::source_read ( "test.h", letters, stock::length ( letters ), file, problems );

	for ( const code::token& each : file.tokens ) {

		if ( each.kind == code::token_kind::NAME )
			names.add ( file.text ( ) + each.at, each.size ).letter ( ' ' );

	}

	report.same ( names.take ( ), "kept_a kept_b kept_c kept_d kept_e kept_f kept_g kept_h kept_i ", "only the taken branches are read" );
	report.same ( problems.errors, 0, "no errors" );
	report.same ( problems.notes, 1, "a macro defined as itself is noted as unknown" );

	const char* asked = "#if __has_include ( <x.h> )\nskipped\n#endif\nkept";

	problems.clear ( );
	code::source_read ( "test.h", asked, stock::length ( asked ), file, problems );
	report.expect ( file.tokens.count ( ) == 2 && code::token_is ( file.text ( ), file.tokens [ 0 ], "kept" ), "a condition the reader cannot know skips its branch" );
	report.expect ( problems.errors == 0 && problems.notes == 1, "and says so in a note" );

}

void tests::source_reports_broken_conditionals ( check& report ) {

	const char* letters = "#endif\n#if 1\n#else\n#else\n#endif\n#if 1 +\n#endif\n#if 1\n#else\n#elif 1\n#endif\n#error stop here\n#ifdef\n#endif\n#if 1\n";
	code::source_file file;
	code::problems problems;

	report.expect ( !code::source_read ( "test.h", letters, stock::length ( letters ), file, problems ), "the read fails" );
	report.expect ( problems.has ( "#endif without an #if" ), "a lone #endif" );
	report.expect ( problems.has ( "a second #else" ), "two #else" );
	report.expect ( problems.has ( "cannot be read" ), "a broken condition" );
	report.expect ( problems.has ( "#elif after #else" ), "#elif after #else" );
	report.expect ( problems.has ( "#error: stop here" ), "an #error in a taken branch" );
	report.expect ( problems.has ( "need a macro name" ), "#ifdef without a name" );
	report.expect ( problems.has ( "#if is not closed" ), "an #if left open" );

	bool placed = false;

	for ( const code::problem& each : problems.items )
		placed = placed || ( each.message.find ( "stop here" ) >= 0 && each.line == 12 && each.column == 1 && each.file == "test.h" );

	report.expect ( placed, "problems carry their file and position" );

}

void tests::constants_evaluate_integer_expressions ( check& report ) {

	const constant_case cases [ ] = {

		{ "1 + 2 * 3", 7 },
		{ "( 1 << 4 ) | 3", 19 },
		{ "-5 / 2", -2 },
		{ "-5 % 3", -2 },
		{ "~0u", -1, true },
		{ "1 ? 2 : 3", 2 },
		{ "0 ? 2 : 3", 3 },
		{ "0 && 1 / 0", 0 },
		{ "1 || 1 / 0", 1 },
		{ "0 ? 1 / 0 : 5", 5 },
		{ "'A' + 1", 66 },
		{ "true + true", 2 },
		{ "0xFFFFFFFFFFFFFFFF > 0", 1 },
		{ "-1 < 0u", 0 },
		{ "static_cast < int > ( 7 )", 7 },
		{ "1 and not 0", 1 },
		{ "6 bitand 3 bitor 8", 10 },
		{ "-9223372036854775807 - 1", LATHE_INT64_LEAST },
		{ "1 - 2 - 3", -4 },
		{ "2 * ( 3 + 4 ) % 5", 4 },
		{ "1 < 2 == 1", 1 },
		{ "8 >> 1 >> 1", 2 },
		{ "-8 >> 1", -4 },
		{ "1'0 + 0b1", 11 },
		{ "compl 0", -1 },
		{ "1 ? 2 : 0 ? 3 : 4", 2 }

	};

	for ( const constant_case& each : cases ) {

		code::constant_result result = reflect_evaluate ( each.letters );
		stock::writer what;

		what.add ( each.letters ).add ( " is " ).number ( each.value );
		report.expect ( result.state == code::constant_state::CONSTANT && result.value.value == each.value && result.value.is_unsigned == each.is_unsigned, what.take ( ).get ( ) );

	}

	const char* unknown [ ] = { "x", "f ( 1 )", "1.5", "sizeof ( int )", "\"s\"", "a::b + 1", "int32_t { 3 }" };

	for ( const char* each : unknown ) {

		stock::writer what;

		what.add ( each ).add ( " is not a constant" );
		report.expect ( reflect_evaluate ( each ).state == code::constant_state::NOT_CONSTANT, what.take ( ).get ( ) );

	}

}

void tests::constants_refuse_overflow_and_division_by_zero ( check& report ) {

	const char* cases [ ] = { "1 +", "( 1", "1 / 0", "5 % 0", "9223372036854775807 + 1", "1 << 64", "1 << -1", "-9223372036854775807 - 2", ")", "", "1 2", "1 ? 2", "-( -9223372036854775807 - 1 )", "4611686018427387904 * 2" };

	for ( const char* each : cases ) {

		stock::writer what;

		what.add ( "'" ).add ( each ).add ( "' is refused" );
		report.expect ( reflect_evaluate ( each ).state == code::constant_state::BROKEN, what.take ( ).get ( ) );

	}

	report.same ( stock::text ( reflect_evaluate ( "1 / 0" ).why ), "division by zero", "the reason is given" );

}

void tests::tokens_survive_garbage_truncation_and_deep_nesting ( check& report ) {

	uint64_t seed = 0x9E3779B97F4A7C15ull;
	const char* pieces = "#if\n#else\n#endif\n'\"/*\\(){}<>R\"x(u8L 0x1.p 1e+ ::...//\n\r\t#define A A\n";
	int32_t piece_count = stock::length ( pieces );
	bool bounded = true;

	for ( int32_t round = 0; round < 120; round++ ) {

		stock::list < char > noise;
		int32_t size = ( round * 37 ) % 3000;

		for ( int32_t i = 0; i < size; i++ ) {

			seed = seed * 6364136223846793005ull + 1442695040888963407ull;

			uint8_t byte = static_cast < uint8_t > ( seed >> 56 );

			noise.push ( round % 2 == 0 ? static_cast < char > ( byte ) : pieces [ byte % piece_count ] );

		}

		code::source_file file;
		code::problems problems;

		code::source_read ( "noise.h", noise.data ( ), noise.count ( ), file, problems );
		bounded = bounded && file.tokens.count ( ) <= size + 1 && problems.count ( ) <= REFLECT_PROBLEMS_MOST && file.tokens.back ( ).kind == code::token_kind::END;

	}

	report.expect ( bounded, "random bytes give bounded tokens and problems" );

	const char* sample = "#pragma once\n#include \"x.h\"\n#if defined ( A ) || 1\nstruct [[lathe::component]] a { float b = 1.5f; char c = '\\''; const char* d = R\"q(x)q\"; };\n/* note */\n#endif\n";
	int32_t sample_size = stock::length ( sample );
	bool prefixes = true;

	for ( int32_t cut = 0; cut <= sample_size; cut++ ) {

		code::source_file file;
		code::problems problems;

		code::source_read ( "cut.h", sample, cut, file, problems );
		prefixes = prefixes && file.tokens.count ( ) <= cut + 1;

	}

	report.expect ( prefixes, "every prefix of a file reads" );

	stock::writer huge;

	huge.repeat ( '9', 100000 );
	huge.add ( " \"" ).repeat ( 'x', 200000 ).add ( "\"" );

	code::source_file file;
	code::problems problems;

	code::source_read ( "huge.h", huge.get ( ), huge.size ( ), file, problems );
	report.expect ( file.tokens.count ( ) == 3 && problems.count ( ) == 1 && problems.has ( "too large" ), "a huge number is one problem and a huge string is fine" );

	stock::writer deep;

	deep.repeat ( '(', 100000 ).letter ( '1' ).repeat ( ')', 100000 );
	report.same ( stock::text ( reflect_evaluate ( stock::text ( deep.get ( ), deep.size ( ) ).get ( ) ).why ), "the expression is nested too deeply", "deep parentheses are refused, not followed" );

	deep.clear ( );
	deep.repeat ( '-', 100000 ).letter ( '1' );
	report.expect ( reflect_evaluate ( stock::text ( deep.get ( ), deep.size ( ) ).get ( ) ).state == code::constant_state::BROKEN, "a long run of signs is refused" );

	stock::writer open;

	for ( int32_t i = 0; i < 5000; i++ )
		open.add ( "#if 1\n" );

	problems.clear ( );
	code::source_read ( "open.h", open.get ( ), open.size ( ), file, problems );
	report.expect ( problems.errors == 5000 && problems.count ( ) == REFLECT_PROBLEMS_MOST && problems.dropped == 5000 - REFLECT_PROBLEMS_MOST, "thousands of open branches are counted and the list is capped" );

	stock::writer bad;

	bad.repeat ( '@', 1000 );
	problems.clear ( );
	code::source_read ( "bad.h", bad.get ( ), bad.size ( ), file, problems );
	report.same ( problems.count ( ), TOKENS_MOST_PROBLEMS, "one file reports at most a fixed number of problems" );

}

void tests::reflect_tokens_tests ( suite& into ) {

	into.add ( "tokens_read_names_numbers_marks_and_positions", tokens_read_names_numbers_marks_and_positions );
	into.add ( "tokens_read_every_number_form", tokens_read_every_number_form );
	into.add ( "tokens_refuse_malformed_numbers", tokens_refuse_malformed_numbers );
	into.add ( "tokens_read_character_and_string_literals", tokens_read_character_and_string_literals );
	into.add ( "tokens_report_unclosed_literals_and_comments", tokens_report_unclosed_literals_and_comments );
	into.add ( "tokens_read_every_operator_and_digraph", tokens_read_every_operator_and_digraph );
	into.add ( "tokens_skip_comments_and_join_spliced_lines", tokens_skip_comments_and_join_spliced_lines );
	into.add ( "source_records_includes_defines_and_pragma_once", source_records_includes_defines_and_pragma_once );
	into.add ( "source_reads_only_the_taken_branches", source_reads_only_the_taken_branches );
	into.add ( "source_reports_broken_conditionals", source_reports_broken_conditionals );
	into.add ( "constants_evaluate_integer_expressions", constants_evaluate_integer_expressions );
	into.add ( "constants_refuse_overflow_and_division_by_zero", constants_refuse_overflow_and_division_by_zero );
	into.add ( "tokens_survive_garbage_truncation_and_deep_nesting", tokens_survive_garbage_truncation_and_deep_nesting );

}