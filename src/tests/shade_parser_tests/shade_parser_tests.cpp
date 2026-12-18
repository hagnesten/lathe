#include "tests/shade_parser_tests/shade_parser_tests.h"
#include "shade/parser/parser.h"
#include "shade/lexer/lexer.h"
#include "stock/math/scalar/scalar.h"

constinit const char* const tests::shade_sprite_source =
	"struct sprite_point {\n"
	"\tfloat2 position;\n"
	"\tfloat2 uv;\n"
	"\tfloat4 tint;\n"
	"}\n"
	"\n"
	"[frame] uniform view {\n"
	"\tfloat4x4 view_projection;\n"
	"\tfloat time;\n"
	"}\n"
	"\n"
	"[material] texture2d atlas;\n"
	"[material] sampler atlas_sampler;\n"
	"\n"
	"option bool OUTLINED = false;\n"
	"\n"
	"struct to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 uv;\n"
	"\tfloat4 tint;\n"
	"}\n"
	"\n"
	"vertex to_pixel sprite_vertex ( sprite_point from ) {\n"
	"\tto_pixel out;\n"
	"\tout.position = view.view_projection * float4 ( from.position, 0, 1 );\n"
	"\tout.uv = from.uv;\n"
	"\tout.tint = from.tint;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 sprite_pixel ( to_pixel from ) {\n"
	"\tfloat4 color = sample ( atlas, atlas_sampler, from.uv ) * from.tint;\n"
	"\tif ( OUTLINED && color.a < 0.5 )\n"
	"\t\tdiscard;\n"
	"\treturn color;\n"
	"}";

int32_t tests::shade_parse_text ( const char* letters, int32_t size, stock::writer& tree, stock::list < shade::error >& errors ) {

	shade::store memory;
	shade::problems report;
	stock::list < shade::source > files;
	shade::source file;

	file.path = shade::slice_of ( "test.shade" );
	file.letters = letters;
	file.size = size;
	files.push ( file );
	report.into = &errors;
	report.files = &files;

	shade::node* top = shade::parse ( letters, size, 0, memory, report );

	shade::problems_sort ( report );
	shade::syntax_write_all ( tree, top );

	return shade::nodes_count ( top );

}

stock::text tests::shade_parse_expression ( const char* expression ) {

	stock::writer whole;
	stock::writer tree;
	stock::list < shade::error > errors;
	shade::store memory;
	shade::problems report;

	whole.add ( "float f ( ) { return " ).add ( expression ).add ( "; }" );
	report.into = &errors;

	shade::node* top = shade::parse ( whole.get ( ), whole.size ( ), 0, memory, report );

	if ( !errors.empty ( ) )
		return stock::text ( errors [ 0 ].message );

	shade::syntax_write ( tree, top->third->first->first );

	return tree.take ( );

}

stock::text tests::shade_parse_body ( const char* body ) {

	stock::writer whole;
	stock::writer tree;
	stock::list < shade::error > errors;
	shade::store memory;
	shade::problems report;

	whole.add ( "void f ( ) { " ).add ( body ).add ( " }" );
	report.into = &errors;

	shade::node* top = shade::parse ( whole.get ( ), whole.size ( ), 0, memory, report );

	if ( !errors.empty ( ) )
		return stock::text ( errors [ 0 ].message );

	shade::syntax_write_all ( tree, top->third->first );

	return tree.take ( );

}

void tests::shade_lexer_reads_every_mark_and_keyword ( check& report ) {

	const char* source = "<<= >>= && || << >> ++ -- <= >= == != += -= *= /= %= &= |= ^= ( ) { } [ ] ; , . : ? + - * / % & | ^ ~ ! < > = struct uniform const option import if else for while do break continue return discard true false vertex pixel compute name_1 _x \"common.shade\"";
	const shade::token_kind wanted [ ] = { shade::token_kind::SHIFT_LEFT_ASSIGN, shade::token_kind::SHIFT_RIGHT_ASSIGN, shade::token_kind::AND_AND, shade::token_kind::BAR_BAR, shade::token_kind::SHIFT_LEFT, shade::token_kind::SHIFT_RIGHT, shade::token_kind::PLUS_PLUS, shade::token_kind::MINUS_MINUS, shade::token_kind::LESS_EQUAL, shade::token_kind::GREATER_EQUAL, shade::token_kind::EQUAL_EQUAL, shade::token_kind::BANG_EQUAL, shade::token_kind::PLUS_ASSIGN, shade::token_kind::MINUS_ASSIGN, shade::token_kind::STAR_ASSIGN, shade::token_kind::SLASH_ASSIGN, shade::token_kind::PERCENT_ASSIGN, shade::token_kind::AND_ASSIGN, shade::token_kind::OR_ASSIGN, shade::token_kind::XOR_ASSIGN, shade::token_kind::LEFT_PAREN, shade::token_kind::RIGHT_PAREN, shade::token_kind::LEFT_BRACE, shade::token_kind::RIGHT_BRACE, shade::token_kind::LEFT_BRACKET, shade::token_kind::RIGHT_BRACKET, shade::token_kind::SEMICOLON, shade::token_kind::COMMA, shade::token_kind::DOT, shade::token_kind::COLON, shade::token_kind::QUESTION, shade::token_kind::PLUS, shade::token_kind::MINUS, shade::token_kind::STAR, shade::token_kind::SLASH, shade::token_kind::PERCENT, shade::token_kind::AMPERSAND, shade::token_kind::BAR, shade::token_kind::CARET, shade::token_kind::TILDE, shade::token_kind::BANG, shade::token_kind::LESS, shade::token_kind::GREATER, shade::token_kind::ASSIGN, shade::token_kind::STRUCTURE, shade::token_kind::UNIFORM, shade::token_kind::CONST, shade::token_kind::OPTION, shade::token_kind::IMPORT, shade::token_kind::IF, shade::token_kind::ELSE, shade::token_kind::FOR, shade::token_kind::WHILE, shade::token_kind::DO, shade::token_kind::BREAK, shade::token_kind::CONTINUE, shade::token_kind::RETURN, shade::token_kind::DISCARD, shade::token_kind::TRUE, shade::token_kind::FALSE, shade::token_kind::VERTEX, shade::token_kind::PIXEL, shade::token_kind::COMPUTE, shade::token_kind::NAME, shade::token_kind::NAME, shade::token_kind::TEXT, shade::token_kind::END };
	int32_t count = static_cast < int32_t > ( sizeof ( wanted ) / sizeof ( wanted [ 0 ] ) );
	stock::list < shade::token > tokens;
	stock::list < shade::error > errors;
	shade::problems problems;

	problems.into = &errors;
	shade::lex ( source, stock::length ( source ), 0, problems, tokens );
	report.same ( errors.count ( ), 0, "no errors in good input" );

	if ( !report.same ( tokens.count ( ), count, "one token per mark and word" ) )
		return;

	for ( int32_t i = 0; i < count; i++ )
		if ( !report.same ( static_cast < int32_t > ( tokens [ i ].kind ), static_cast < int32_t > ( wanted [ i ] ), "token kind in order" ) )
			return;

	const char* spaced = "a/*x\n*/b// end\nc";

	shade::lex ( spaced, stock::length ( spaced ), 0, problems, tokens );
	report.same ( tokens.count ( ), 3 + count + 1, "comments are skipped like space" );
	report.same ( tokens [ count + 1 ].at, 7, "a token after a block comment keeps its byte offset" );
	report.same ( tokens [ count + 2 ].at, 15, "a token after a line comment keeps its byte offset" );

}

void tests::shade_lexer_reads_numbers_exactly ( check& report ) {

	const char* sources [ ] = { "0", "42", "0x1F", "7u", "4294967295u", "0xFFFFFFFF", "2147483647", "1.5", ".25", "1e3", "2.5e-3f", "3f", "0.1", "3.14159265", "1e-45", "3.4028235e38", "1.17549435e-38", "16777217.0", "0.000000000000000000000000000000000000000000001401298464324817", "100000000000000000000000000000000000000.0" };
	const uint32_t bits [ ] = { 0, 42, 31, 7, 0xFFFFFFFFu, 0xFFFFFFFFu, 0x7FFFFFFFu, 0x3FC00000u, 0x3E800000u, 0x447A0000u, 0x3B23D70Au, 0x40400000u, 0x3DCCCCCDu, 0x40490FDBu, 0x00000001u, 0x7F7FFFFFu, 0x00800000u, 0x4B800000u, 0x00000001u, 0x7E967699u };
	const bool real [ ] = { false, false, false, false, false, false, false, true, true, true, true, true, true, true, true, true, true, true, true, true };

	for ( int32_t i = 0; i < static_cast < int32_t > ( sizeof ( bits ) / sizeof ( bits [ 0 ] ) ); i++ ) {

		stock::list < shade::token > tokens;
		stock::list < shade::error > errors;
		shade::problems problems;

		problems.into = &errors;
		shade::lex ( sources [ i ], stock::length ( sources [ i ] ), 0, problems, tokens );

		if ( !report.same ( errors.count ( ), 0, sources [ i ] ) )
			continue;

		report.same ( tokens.count ( ), 2, sources [ i ] );
		report.expect ( ( tokens [ 0 ].kind == shade::token_kind::REAL ) == real [ i ], sources [ i ] );
		report.same ( tokens [ 0 ].bits, bits [ i ], sources [ i ] );

	}

	stock::list < shade::token > tokens;
	stock::list < shade::error > errors;
	shade::problems problems;

	problems.into = &errors;
	shade::lex ( "7u 3", 4, 0, problems, tokens );
	report.expect ( tokens [ 0 ].whole_unsigned && !tokens [ 1 ].whole_unsigned, "the u suffix marks a uint" );

}

void tests::shade_lexer_reports_bad_characters_and_numbers ( check& report ) {

	const char* sources [ ] = { "a @ b", "x /* open", "12abc", "4294967296u", "2147483648", "1e", "0x", "\"open", "1e39", "\xE2\x82\xAC" };
	const char* messages [ ] = { "this character has no meaning here: @", "this comment is never closed with */", "this is not a number: 12abc", "this number does not fit in 32 bits: 4294967296u", "this number is too large for an int; add u for a uint: 2147483648", "this is not a number: 1e", "this is not a number: 0x", "this text is never closed with \"", "this number is too large for a float: 1e39", "this character has no meaning here" };
	const int32_t columns [ ] = { 3, 3, 1, 1, 1, 1, 1, 1, 1, 1 };

	for ( int32_t i = 0; i < static_cast < int32_t > ( sizeof ( columns ) / sizeof ( columns [ 0 ] ) ); i++ ) {

		stock::writer tree;
		stock::list < shade::error > errors;
		stock::list < shade::token > tokens;
		shade::problems problems;
		stock::list < shade::source > files;
		shade::source file;

		file.path = shade::slice_of ( "bad.shade" );
		file.letters = sources [ i ];
		file.size = stock::length ( sources [ i ] );
		files.push ( file );
		problems.into = &errors;
		problems.files = &files;
		shade::lex ( file.letters, file.size, 0, problems, tokens );

		if ( !report.same ( errors.count ( ), 1, sources [ i ] ) )
			continue;

		report.same ( errors [ 0 ].message, messages [ i ], "the message names the problem" );
		report.same ( errors [ 0 ].column, columns [ i ], "the column points at the problem" );
		report.same ( errors [ 0 ].file, "bad.shade", "the error names the file" );
		report.same ( tokens.back ( ).kind == shade::token_kind::END ? 1 : 0, 1, "the tokens still end" );

	}

}

void tests::shade_parser_follows_operator_precedence ( check& report ) {

	report.same ( shade_parse_expression ( "a + b * c" ), "(binary + (name a) (binary * (name b) (name c)))", "times binds tighter than plus" );
	report.same ( shade_parse_expression ( "a - b - c" ), "(binary - (binary - (name a) (name b)) (name c))", "minus groups to the left" );
	report.same ( shade_parse_expression ( "a = b = c" ), "(assign = (name a) (assign = (name b) (name c)))", "assignment groups to the right" );
	report.same ( shade_parse_expression ( "a ? b : c ? d : e" ), "(choose (name a) (name b) (choose (name c) (name d) (name e)))", "choice groups to the right" );
	report.same ( shade_parse_expression ( "a || b && c | d ^ e & f == g < h << i + j * k" ), "(binary || (name a) (binary && (name b) (binary | (name c) (binary ^ (name d) (binary & (name e) (binary == (name f) (binary < (name g) (binary << (name h) (binary + (name i) (binary * (name j) (name k)))))))))))", "every level in order" );
	report.same ( shade_parse_expression ( "-a.xy [ 1 ]++" ), "(unary - (step ++ after (index (member xy (name a)) (number 1))))", "postfix binds tighter than prefix" );
	report.same ( shade_parse_expression ( "f ( 1, 2.5, true )" ), "(call f [(number 1) (number 2.500) (truth true)])", "calls take their arguments" );
	report.same ( shade_parse_expression ( "x += 2u" ), "(assign += (name x) (number 2u))", "compound assignment" );
	report.same ( shade_parse_expression ( "( a + b ) * ~c" ), "(binary * (binary + (name a) (name b)) (unary ~ (name c)))", "parentheses group" );
	report.same ( shade_parse_expression ( "--i + !b" ), "(binary + (step -- before (name i)) (unary ! (name b)))", "prefix steps" );
	report.same ( shade_parse_expression ( "f ( )" ), "(call f)", "a call without arguments" );
	report.same ( shade_parse_expression ( "a +" ), "expected an expression but found ';'", "a missing operand is reported" );

}

void tests::shade_parser_reads_statements ( check& report ) {

	report.same ( shade_parse_body ( "float x = 1, y [ 2 ];" ), "(declare [(field x (type float) - (number 1)) (field y (type float) (number 2))])", "declarations with several names" );
	report.same ( shade_parse_body ( "const float k = 2;" ), "(declare const (field const k (type float) - (number 2)))", "constant locals" );
	report.same ( shade_parse_body ( "if ( x ) discard; else x = 2;" ), "(if (name x) (discard) (expression (assign = (name x) (number 2))))", "if with else" );
	report.same ( shade_parse_body ( "for ( int i = 0; i < 4; i++ ) continue;" ), "(for (declare (field i (type int) - (number 0))) (binary < (name i) (number 4)) (step ++ after (name i)) (continue))", "for with a declaration" );
	report.same ( shade_parse_body ( "for ( ; ; ) break;" ), "(for - - - (break))", "for with nothing" );
	report.same ( shade_parse_body ( "while ( a ) { a--; }" ), "(while (name a) - - (block (expression (step -- after (name a)))))", "while" );
	report.same ( shade_parse_body ( "do a++; while ( a < 3 );" ), "(do (binary < (name a) (number 3)) - - (expression (step ++ after (name a))))", "do while" );
	report.same ( shade_parse_body ( "return; ;" ), "(return) (empty)", "empty return and empty statement" );
	report.same ( shade_parse_body ( "float w [ 3 ] = { 1, 2, 3 };" ), "(declare (field w (type float) (number 3) (list [(number 1) (number 2) (number 3)])))", "brace initializers" );
	report.same ( shade_parse_body ( "if ( a ) if ( b ) x = 1; else x = 2;" ), "(if (name a) (if (name b) (expression (assign = (name x) (number 1))) (expression (assign = (name x) (number 2)))))", "else goes with the nearest if" );

}

void tests::shade_parser_reads_every_declaration ( check& report ) {

	stock::writer tree;
	stock::list < shade::error > errors;
	int32_t count = shade_parse_text ( shade_sprite_source, stock::length ( shade_sprite_source ), tree, errors );

	report.same ( errors.count ( ), 0, "the sprite shader parses" );
	report.same ( count, 8, "eight declarations in the sprite shader" );
	report.expect ( tree.take ( ).starts ( "(struct sprite_point [(field position (type float2)) (field uv (type float2)) (field tint (type float4))]) (uniform view :frame [(field view_projection (type float4x4)) (field time (type float))]) (resource atlas :material (type texture2d))" ), "structs, blocks and resources keep their members and tags" );

	const char* source = "import \"common.shade\";\nbuffer < light > lights;\nrw_buffer < uint > counts;\n[draw] image2d < rgba8 > target;\nconst float PI = 3.5;\noption int TAPS = 4;\ncompute ( 8, 8, 1 ) void fill ( uint3 id : thread_id ) { }\npixel float4 shade ( to_pixel from, out float d, inout int k ) : target0 { return from.color; }\nfloat3 helper ( float3 a ) { return a; }";
	stock::writer second;

	errors.clear ( );
	count = shade_parse_text ( source, stock::length ( source ), second, errors );
	report.same ( errors.count ( ), 0, "every declaration form parses" );
	report.same ( count, 9, "nine declarations" );
	report.same ( second.take ( ), "(import common.shade) (resource lights (type buffer (type light))) (resource counts (type rw_buffer (type uint))) (resource target :draw (type image2d (type rgba8))) (constant PI (type float) - (number 3.500)) (option TAPS (type int) - (number 4)) (function compute fill (type void) (field id :thread_id (type uint3)) (block) [(number 8) (number 8) (number 1)]) (function pixel shade :target0 (type float4) [(field from (type to_pixel)) (field out d (type float)) (field inout k (type int))] (block (return (member color (name from))))) (function helper (type float3) (field a (type float3)) (block (return (name a))))", "the whole tree" );

}

void tests::shade_parser_reports_several_errors_with_places ( check& report ) {

	const char* source = "float f ( ) {\n\tfloat x = ;\n\tx = 1 +;\n\treturn x\n}\nstruct s { float a }\n[frame] const float k = 1;\nfloat g ( ) { return 1; }";
	stock::writer tree;
	stock::list < shade::error > errors;
	int32_t count = shade_parse_text ( source, stock::length ( source ), tree, errors );
	const char* messages [ ] = { "expected an expression but found ';'", "expected an expression but found ';'", "expected ';' but found '}'", "expected ';' but found '}'", "only resources take a frequency tag" };
	const int32_t lines [ ] = { 2, 3, 5, 6, 7 };
	const int32_t columns [ ] = { 12, 9, 1, 20, 2 };

	report.same ( errors.count ( ), 5, "every error is reported" );

	for ( int32_t i = 0; i < 5 && i < errors.count ( ); i++ ) {

		report.same ( errors [ i ].message, messages [ i ], "the message" );
		report.same ( errors [ i ].line, lines [ i ], "the line" );
		report.same ( errors [ i ].column, columns [ i ], "the column" );

	}

	report.same ( count, 4, "the declarations around the errors are kept" );

}

void tests::shade_parser_survives_truncated_input ( check& report ) {

	int32_t size = stock::length ( shade_sprite_source );
	int32_t complained = 0;

	for ( int32_t cut = 0; cut <= size; cut++ ) {

		stock::writer tree;
		stock::list < shade::error > errors;

		shade_parse_text ( shade_sprite_source, cut, tree, errors );
		complained += errors.empty ( ) ? 0 : 1;

		if ( !report.expect ( errors.count ( ) <= SHADE_PROBLEMS_MOST, "errors stay bounded" ) )
			return;

		if ( cut == size )
			report.same ( errors.count ( ), 0, "the whole source has no errors" );

	}

	report.expect ( complained > size / 2, "most cuts are reported" );

}

void tests::shade_parser_survives_garbage_and_deep_nesting ( check& report ) {

	const char* alphabet = "(){}[];,.+-*/<>=!&|^~?:ab 01\"\n";
	int32_t letters = stock::length ( alphabet );
	uint32_t seed = 12345;
	stock::list < char > junk;

	for ( int32_t run = 0; run < 300; run++ ) {

		junk.clear ( );

		int32_t size = run % 97 * 4;

		for ( int32_t i = 0; i < size; i++ ) {

			seed = seed * 1664525u + 1013904223u;
			junk.push ( alphabet [ ( seed >> 16 ) % static_cast < uint32_t > ( letters ) ] );

		}

		stock::writer tree;
		stock::list < shade::error > errors;

		shade_parse_text ( junk.data ( ), junk.count ( ), tree, errors );

		if ( !report.expect ( errors.count ( ) <= SHADE_PROBLEMS_MOST, "garbage gives bounded errors" ) )
			return;

	}

	stock::writer deep;

	deep.add ( "float f ( ) { return " ).repeat ( '(', 5000 ).add ( "1" ).repeat ( ')', 5000 ).add ( "; }" );

	stock::writer tree;
	stock::list < shade::error > errors;

	shade_parse_text ( deep.get ( ), deep.size ( ), tree, errors );
	report.expect ( errors.count ( ) >= 1 && errors [ 0 ].message == "this is nested too deeply", "deep parentheses are refused" );

	stock::writer blocks;

	blocks.add ( "void f ( ) " ).repeat ( '{', 3000 ).repeat ( '}', 3000 ).add ( " float g ( ) { return 1; }" );
	errors.clear ( );

	int32_t count = shade_parse_text ( blocks.get ( ), blocks.size ( ), tree, errors );

	report.expect ( errors.count ( ) >= 1 && errors [ 0 ].message == "this is nested too deeply", "deep blocks are refused" );
	report.expect ( count >= 1, "parsing goes on after deep blocks" );

}

void tests::shade_parser_tests ( suite& into ) {

	into.add ( "shade_lexer_reads_every_mark_and_keyword", shade_lexer_reads_every_mark_and_keyword );
	into.add ( "shade_lexer_reads_numbers_exactly", shade_lexer_reads_numbers_exactly );
	into.add ( "shade_lexer_reports_bad_characters_and_numbers", shade_lexer_reports_bad_characters_and_numbers );
	into.add ( "shade_parser_follows_operator_precedence", shade_parser_follows_operator_precedence );
	into.add ( "shade_parser_reads_statements", shade_parser_reads_statements );
	into.add ( "shade_parser_reads_every_declaration", shade_parser_reads_every_declaration );
	into.add ( "shade_parser_reports_several_errors_with_places", shade_parser_reports_several_errors_with_places );
	into.add ( "shade_parser_survives_truncated_input", shade_parser_survives_truncated_input );
	into.add ( "shade_parser_survives_garbage_and_deep_nesting", shade_parser_survives_garbage_and_deep_nesting );

}