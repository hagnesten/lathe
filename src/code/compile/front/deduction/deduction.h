#pragma once
#include "code/compile/front/templates/templates.h"

namespace code {

	struct deduced_packs {

		stock::list < int32_t > packs;
		stock::list < template_argument > elements;

	};

	bool deduction_type ( translation& t, int32_t pattern, int32_t actual, stock::list < template_argument >& bound, stock::list < uint8_t >& known );

	bool deduction_template ( translation& t, int32_t parameter, const stock::list < template_argument >& pattern, const type_entry& actual, stock::list < template_argument >& bound, stock::list < uint8_t >& known );

	bool deduction_length ( const type_table& table, int64_t pattern, int64_t actual, stock::list < template_argument >& bound, stock::list < uint8_t >& known );

	bool deduction_settle ( translation& t, int32_t template_index, stock::list < template_argument >& bound );

	bool deduction_fits ( translation& t, int32_t partial, const stock::list < template_argument >& bound, const template_argument* arguments, int32_t count );

	bool deduction_settle_one ( int32_t parameter, const template_argument& actual, stock::list < template_argument >& bound, stock::list < uint8_t >& known );

	bool deduction_arguments ( translation& t, const template_argument* pattern, int32_t pattern_count, const template_argument* actual, int32_t actual_count, stock::list < template_argument >& bound, stock::list < uint8_t >& known );

	bool deduction_pattern ( translation& t, int32_t partial, stock::list < template_argument >& out );

	bool deduction_more_special ( translation& t, int32_t a, int32_t b );

	int32_t deduction_choose_partial ( translation& t, int32_t primary, const template_argument* arguments, int32_t count, stock::list < template_argument >& bound );

	void deduction_packs ( translation& t, int32_t type, stock::list < int32_t >& out );

	void deduction_packs_of ( translation& t, const template_argument& argument, stock::list < int32_t >& out );

	bool deduction_element ( deduced_packs& gathered, const stock::list < template_argument >& local, const stock::list < uint8_t >& local_known, stock::list < template_argument >& bound, stock::list < uint8_t >& known );

	bool deduction_gather ( translation& t, const deduced_packs& gathered, stock::list < template_argument >& bound, stock::list < uint8_t >& known );

	int32_t deduction_widened ( translation& t, int32_t pattern, int32_t actual );

	bool deduction_class ( translation& t, int32_t pattern, int32_t actual, stock::list < template_argument >& bound, stock::list < uint8_t >& known );

	bool deduction_argument ( translation& t, int32_t pattern, const operand& argument, stock::list < template_argument >& bound, stock::list < uint8_t >& known );

	bool deduction_function_pattern ( translation& t, int32_t template_index, const template_argument* known, const uint8_t* is_known, int32_t& type, int32_t& pack_position, int32_t* needed = nullptr );

	int32_t deduction_by_type ( translation& t, int32_t template_index, const template_argument* explicit_arguments, int32_t explicit_count, const operand* arguments, int32_t count, int32_t function_type, int32_t place );

	int32_t deduction_conversion ( translation& t, int32_t template_index, int32_t target );

	bool deduction_defaults ( translation& t, int32_t template_index, stock::list < template_argument >& bound, stock::list < uint8_t >& known );

	bool deduction_spread ( translation& t, int32_t pattern, const operand* arguments, int32_t count, stock::list < template_argument >& bound, stock::list < uint8_t >& known );

	bool deduction_match ( translation& t, int32_t template_index, const template_argument* explicit_arguments, int32_t explicit_count, const operand* arguments, int32_t count, stock::list < template_argument >& bound, stock::list < uint8_t >& known );

	bool deduction_bind ( translation& t, int32_t template_index, const template_argument* explicit_arguments, int32_t explicit_count, const operand* arguments, int32_t count, stock::list < template_argument >& bound );

	int32_t deduction_function ( translation& t, int32_t template_index, const template_argument* explicit_arguments, int32_t explicit_count, const operand* arguments, int32_t count, int32_t place );

	bool deduction_vague ( const translation& t, int32_t type );

	bool deduction_reaches ( const translation& t, int32_t type );

	bool deduction_reaches_argument ( const translation& t, const template_argument& argument );

}