#pragma once

#include "code/compile/front/unit/unit.h"

#define TEMPLATES_PLACEHOLDER -2

namespace code {


	bool templates_parameters ( translation& t, stock::list < template_parameter >& out );

	bool templates_parameter_list ( translation& t, int32_t scope, stock::list < template_parameter >& out );

	bool templates_value_parameter ( translation& t, template_parameter& out );

	int32_t templates_placeholder ( translation& t, int32_t parameter, bool variadic );
	void templates_bind_pack ( translation& t, int32_t symbol, const template_argument& given );

	int32_t templates_value_type ( translation& t, int32_t primary, int32_t index, const stock::list < template_argument >& so_far, int32_t given );

	bool templates_arguments ( translation& t, int32_t template_index, stock::list < template_argument >& out );

	bool templates_argument_list ( translation& t, stock::list < template_argument >& raw );

	int32_t templates_function_from ( const translation& t, int32_t symbol );

	bool templates_argument_ends ( const translation& t, int32_t ahead = 0 );

	bool templates_may_name_template ( const translation& t );

	int64_t templates_length ( translation& t, int32_t close );

	bool templates_named_value ( const translation& t, template_argument& out );

	bool templates_names_member ( const translation& t, int32_t at );

	bool templates_dependent ( const translation& t, int32_t from, int32_t end );

	int64_t templates_expression_key ( const translation& t, int32_t from, int32_t end );

	bool templates_one_argument ( translation& t, template_argument& out );

	void templates_skip_arguments ( translation& t );

	bool templates_close ( translation& t );

	bool templates_indexed ( const translation& t, int32_t dots );

	bool templates_expansion ( translation& t, int32_t start, int32_t end, int32_t dots, pack_expansion& out );

	bool templates_expanded_inside ( const translation& t, const stock::list < int32_t >& opens, int32_t at, int32_t end, int32_t dots );

	void templates_element_begin ( translation& t, const pack_expansion& packs, int32_t index );

	void templates_element_end ( translation& t, const pack_expansion& packs );

	bool templates_unsettled ( argument_kind kind );

	bool templates_settle_value ( translation& t, int32_t template_index, int32_t parameter, const stock::list < template_argument >& before, template_argument& value, int32_t place );

	template_argument templates_as_wanted ( const translation& t, const template_parameter& wanted, const template_argument& given );

	bool templates_normalize ( translation& t, int32_t template_index, const stock::list < template_argument >& raw, stock::list < template_argument >& out, int32_t place );

	int32_t templates_bind ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count );

	int32_t templates_bind_placeholders ( translation& t, int32_t template_index, const template_argument* known, const uint8_t* is_known );

	int32_t templates_skip_bases ( translation& t );

	int32_t templates_statement_end ( const translation& t, int32_t from );

	bool templates_same_constraints ( const translation& t, int32_t a, int32_t b );

	bool templates_same_tokens ( const translation& t, int32_t a, int32_t b, int32_t a_first, int32_t a_end, int32_t b_first, int32_t b_end );

	void templates_keep_defaults ( translation& t, int32_t template_index, stock::list < template_parameter >& given );

	token_span templates_signature ( const translation& t, int32_t index );

	int32_t templates_declared ( translation& t, int32_t index, int32_t target, bool exact );

	bool templates_merge ( translation& t, int32_t index, int32_t target );

	int32_t templates_specialize_record ( translation& t, int32_t template_index, const stock::list < template_argument >& raw, int32_t place );


	void templates_save ( translation& t, replay_state& out );

	void templates_restore ( translation& t, replay_state& from );

}