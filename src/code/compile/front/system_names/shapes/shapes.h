#pragma once

#include "code/compile/front/system_names/tree/tree.h"
#include "code/compile/front/unit/unit.h"

#define SHAPES_VAGUE "u9dependent"

namespace code {

	struct shape_code {

		type_kind kind;
		const char* code;

	};

	const char* shape_builtin ( type_kind kind );

	int32_t shape_type ( translation& t, name_tree& tree, int32_t type );

	int32_t shape_member ( translation& t, name_tree& tree, int32_t type );

	void shape_qualifiers ( name_tree& tree, int32_t node, uint8_t qualifiers );

	void shape_length ( name_tree& tree, int32_t node, int64_t length );

	stock::text shape_parameter ( int64_t index );

	void shape_function ( translation& t, name_tree& tree, int32_t node, int32_t type );

	void shape_parameters ( translation& t, name_tree& tree, int32_t node, int32_t type, int32_t pack );

	bool shape_expands ( const translation& t, int32_t type );

	int32_t shape_expansion ( name_tree& tree, int32_t inner );

	void shape_arguments ( translation& t, name_tree& tree, int32_t node, const template_argument* arguments, int32_t count );

	void shape_argument ( translation& t, name_tree& tree, int32_t node, const template_argument& argument );

	void shape_number ( translation& t, name_tree& tree, int32_t node, int32_t type, int64_t value );

	void shape_object ( translation& t, name_tree& tree, int32_t node, const fixed_value& value, bool top );

	void shape_aimed ( translation& t, name_tree& tree, int32_t node, const fixed_value& value, bool top );

	void shape_owner ( translation& t, name_tree& tree, int32_t node, int32_t symbol );

	bool shape_empty ( const fixed_value& value );

}