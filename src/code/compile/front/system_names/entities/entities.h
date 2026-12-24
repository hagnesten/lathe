#pragma once

#include "code/compile/front/system_names/ranks/ranks.h"
#include "code/compile/front/system_names/tree/tree.h"
#include "code/compile/front/unit/unit.h"

#define ENTITY_OPERATOR_CODES 44
#define ENTITY_KEY_STEP 1099511628211ull

namespace code {

	enum class structor_form : uint8_t {

		WHOLE,
		PART,
		DELETING

	};

	struct operator_code {

		const char* name;
		const char* code;
		const char* alone;

	};

	bool entity_tag_before ( const char* one, const char* other );

	void entity_tags ( const translation& t, name_tree& tree, int32_t node, int32_t tags, const stock::list < int32_t >& more );

	stock::list < int32_t > entity_type_tags ( translation& t, const name_tree& named, int32_t type );

	stock::list < int32_t > entity_function_tags ( translation& t, int32_t function_index, structor_form form );

	stock::list < int32_t > entity_variable_tags ( translation& t, int32_t variable_index );

	void entity_inside ( translation& t, name_tree& tree, int32_t node, int32_t scope );

	void entity_module ( const translation& t, name_tree& tree, int32_t node, int32_t scope, int32_t place );

	int32_t entity_scope ( translation& t, name_tree& tree, int32_t scope );

	int32_t entity_record ( translation& t, name_tree& tree, int32_t record_index );

	int32_t entity_owner ( translation& t, name_tree& tree, const lambda_owner& owner, int32_t scope );

	void entity_lambda ( translation& t, name_tree& tree, int32_t node, int32_t record_index );

	void entity_type ( translation& t, name_tree& tree, int32_t node, int32_t scope, const ranked& one, int32_t tags );

	void entity_enum ( translation& t, name_tree& tree, int32_t node, int32_t enum_index );

	int32_t entity_template ( translation& t, name_tree& tree, int32_t template_index );

	void entity_instance ( translation& t, name_tree& tree, int32_t node, int32_t template_index, const template_argument* arguments, int32_t count );

	bool entity_operator ( const translation& t, name_tree& tree, int32_t node, int32_t name, int32_t operands );

	void entity_function_letters ( translation& t, name_tree& tree, int32_t node, int32_t function_index, structor_form form );

	int32_t entity_function_name ( translation& t, name_tree& tree, int32_t function_index, structor_form form );

	int32_t entity_function ( translation& t, name_tree& tree, int32_t function_index, structor_form form );

	int32_t entity_variable ( translation& t, name_tree& tree, int32_t variable_index );

	void entity_tokens ( const translation& t, name_tree& tree, int32_t node, const char* before, const token_span& tokens );

	int32_t entity_converted ( translation& t, int32_t function_index );

	void entity_arguments ( translation& t, name_tree& tree, int32_t node, int32_t function_index );

	int32_t entity_field ( translation& t, name_tree& tree, int32_t field_index );

}