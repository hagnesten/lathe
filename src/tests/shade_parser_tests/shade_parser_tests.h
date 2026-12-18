#pragma once

#include "tests/suite/suite.h"
#include "stock/strings/writer/writer.h"
#include "shade/program/program.h"
#include "shade/syntax/syntax.h"

namespace tests {

	extern const char* const shade_sprite_source;

	int32_t shade_parse_text ( const char* letters, int32_t size, stock::writer& tree, stock::list < shade::error >& errors );

	stock::text shade_parse_expression ( const char* expression );

	stock::text shade_parse_body ( const char* body );

	void shade_lexer_reads_every_mark_and_keyword ( check& report );

	void shade_lexer_reads_numbers_exactly ( check& report );

	void shade_lexer_reports_bad_characters_and_numbers ( check& report );

	void shade_parser_follows_operator_precedence ( check& report );

	void shade_parser_reads_statements ( check& report );

	void shade_parser_reads_every_declaration ( check& report );

	void shade_parser_reports_several_errors_with_places ( check& report );

	void shade_parser_survives_truncated_input ( check& report );

	void shade_parser_survives_garbage_and_deep_nesting ( check& report );

	void shade_parser_tests ( suite& into );

}