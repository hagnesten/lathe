#pragma once

#include "code/compile/front/unit/unit.h"

#define TEMPLATES_PLACEHOLDER -2

namespace code {

	void templates_declaration ( translation& t );

	bool templates_parameters ( translation& t, stock::list < template_parameter >& out );

	bool templates_parameter_list ( translation& t, int32_t scope, stock::list < template_parameter >& out );

	int32_t templates_placeholder ( translation& t );

	int32_t templates_value_type ( translation& t, int32_t primary, int32_t index, const stock::list < template_argument >& so_far, int32_t given );

	bool templates_arguments ( translation& t, int32_t template_index, stock::list < template_argument >& out );

	bool templates_argument_list ( translation& t, stock::list < template_argument >& raw );

	int32_t templates_function_from ( const translation& t, int32_t symbol );

	bool templates_argument_ends ( const translation& t, int32_t ahead = 0 );

	bool templates_may_name_template ( const translation& t );

	bool templates_one_argument ( translation& t, template_argument& out );

	bool templates_close ( translation& t );

	bool templates_expansion ( translation& t, int32_t start, int32_t end, int32_t dots, pack_expansion& out );

	bool templates_expanded_inside ( const translation& t, const stock::list < int32_t >& opens, int32_t at, int32_t end, int32_t dots );

	void templates_element_begin ( translation& t, const pack_expansion& packs, int32_t index );

	void templates_element_end ( translation& t, const pack_expansion& packs );

	bool templates_normalize ( translation& t, int32_t template_index, const stock::list < template_argument >& raw, stock::list < template_argument >& out, int32_t place );

	int32_t templates_instantiate ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t place );

	int32_t templates_bind ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count );

	int32_t templates_bind_placeholders ( translation& t, int32_t template_index, const template_argument* known, const uint8_t* is_known );

	bool templates_match_arguments ( translation& t, const template_argument* pattern, int32_t pattern_count, const template_argument* actual, int32_t actual_count, stock::list < template_argument >& bound, stock::list < uint8_t >& known );

	bool templates_deduce ( translation& t, int32_t pattern, int32_t actual, stock::list < template_argument >& bound, stock::list < uint8_t >& known );

	bool templates_pattern ( translation& t, int32_t partial, stock::list < template_argument >& out );

	int32_t templates_choose_partial ( translation& t, int32_t primary, const template_argument* arguments, int32_t count, stock::list < template_argument >& bound );

	bool templates_more_special ( translation& t, int32_t a, int32_t b );

	int32_t templates_function ( translation& t, int32_t template_index, const template_argument* explicit_arguments, int32_t explicit_count, const operand* arguments, int32_t count, int32_t place );

	int32_t templates_function_instance ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t place );

	int32_t templates_skip_bases ( translation& t );

	int32_t templates_statement_end ( const translation& t, int32_t from );

	int32_t templates_alias ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t place );

	int32_t templates_variable ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t place );

	int32_t templates_pack_of ( translation& t, int32_t type );

	bool templates_deduce_argument ( translation& t, int32_t pattern, const operand& argument, stock::list < template_argument >& bound, stock::list < uint8_t >& known );

	bool templates_function_pattern ( translation& t, int32_t template_index, const template_argument* known, const uint8_t* is_known, int32_t& type, int32_t& pack_position );

	int32_t templates_replay ( translation& t, int32_t from, int32_t template_index, const template_argument* arguments, int32_t count, int32_t known );

	bool templates_vague ( const translation& t, int32_t type );

	bool templates_same_constraints ( const translation& t, int32_t a, int32_t b );

	bool templates_same_tokens ( const translation& t, int32_t a, int32_t b, int32_t a_first, int32_t a_end, int32_t b_first, int32_t b_end );

	bool templates_merge ( translation& t, int32_t index, int32_t target );

	int32_t templates_specialize_record ( translation& t, int32_t template_index, const stock::list < template_argument >& raw, int32_t place );

	int32_t templates_register_function ( translation& t, int32_t template_index, const stock::list < template_argument >& raw, int32_t place );

	void templates_save ( translation& t, stock::list < pack_index >& packs, int32_t& at, int32_t& current, bool& pattern, bool& angle, int32_t& split, bool& discard );

	void templates_restore ( translation& t, stock::list < pack_index >& packs, int32_t at, int32_t current, bool pattern, bool angle, int32_t split, bool discard );

}