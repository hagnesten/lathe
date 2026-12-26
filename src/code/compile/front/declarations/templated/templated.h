#pragma once

#include "code/compile/front/templates/templates.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"

namespace code {

	struct class_head {

		int32_t tags = -1;
		bool is_class = false;
		bool is_union = false;
		int32_t marks_first = -1;
		int32_t scope = -1;
		int32_t place = -1;
		int32_t name = -1;
		int32_t within = -1;
		token_span needs;

	};

	void templated_declaration ( translation& t );

	void templated_friend ( translation& t );

	bool templated_class_ahead ( const translation& t, int32_t ahead = 0 );

	bool templated_class_head ( translation& t, class_head& out );

	bool templated_through ( translation& t, class_head& out );

	int32_t templated_named_class ( translation& t, int32_t scope, int32_t name );

	void templated_specialized_class ( translation& t );

	void templated_specialized_body ( translation& t, const class_head& head, int32_t made );

	void templated_specialization ( translation& t );

	void templated_partial ( translation& t, const class_head& head, const stock::list < template_parameter >& parameters );

	void templated_class ( translation& t, stock::list < template_parameter >& parameters, const token_span& needs );

	void templated_primary ( translation& t, const class_head& head, stock::list < template_parameter >& parameters );

	void templated_alias ( translation& t, const stock::list < template_parameter >& parameters, const token_span& needs );

	void templated_variable ( translation& t, int32_t index, const declarator& named, int32_t after );

	void templated_function ( translation& t, const stock::list < template_parameter >& parameters, const token_span& needs );

	void templated_declare ( translation& t, int32_t index, const specifiers& given, const declarator& named );

	int32_t templated_matching ( translation& t, const declarator& named );

	void templated_instantiate_class ( translation& t, int32_t record_index );

	void templated_keep_variable ( translation& t, int32_t variable_index );

	void templated_instantiate_variable ( translation& t, const declarator& named );

	void templated_instantiation ( translation& t );

}