#pragma once

#include "tests/suite/suite.h"
#include "code/reflect/tokens/tokens.h"
#include "code/reflect/source/source.h"

namespace tests {

	struct number_case {

		const char* letters = "";
		uint64_t value = 0;
		bool floating = false;
		bool is_unsigned = false;

	};

	struct constant_case {

		const char* letters = "";
		int64_t value = 0;
		bool is_unsigned = false;

	};

	int32_t reflect_lex_all ( const char* letters, stock::list < code::token >& out, code::problems& report );

	code::constant_result reflect_evaluate ( const char* letters );

	void tokens_read_names_numbers_marks_and_positions ( check& report );

	void tokens_read_every_number_form ( check& report );

	void tokens_refuse_malformed_numbers ( check& report );

	void tokens_read_character_and_string_literals ( check& report );

	void tokens_report_unclosed_literals_and_comments ( check& report );

	void tokens_read_every_operator_and_digraph ( check& report );

	void tokens_skip_comments_and_join_spliced_lines ( check& report );

	void source_records_includes_defines_and_pragma_once ( check& report );

	void source_reads_only_the_taken_branches ( check& report );

	void source_reports_broken_conditionals ( check& report );

	void constants_evaluate_integer_expressions ( check& report );

	void constants_refuse_overflow_and_division_by_zero ( check& report );

	void tokens_survive_garbage_truncation_and_deep_nesting ( check& report );

	void reflect_tokens_tests ( suite& into );

}