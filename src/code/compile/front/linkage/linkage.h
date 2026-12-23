#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	struct owner_view {

		translation& t;
		lambda_owner before;

		owner_view ( translation& given, const lambda_owner& owner );

		owner_view ( const owner_view& ) = delete;

		~owner_view ( );

	};

	bool linkage_internal_scope ( const translation& t, int32_t scope );

	bool linkage_internal_record ( const translation& t, int32_t record_index );

	bool linkage_internal_type ( const translation& t, int32_t type );

	bool linkage_internal_arguments ( const translation& t, const template_argument* arguments, int32_t count );

	int32_t linkage_function ( const translation& t, int32_t scope );

	bool linkage_undeclared ( const translation& t, int32_t scope );

	int32_t linkage_ordinal ( translation& t, int32_t scope, int32_t place );

	int32_t linkage_count ( translation& t, int32_t function_index, int32_t place );

	int32_t linkage_owner ( translation& t );

	int32_t linkage_lambda ( translation& t, int32_t owner );

	void linkage_name_type ( translation& t, int32_t type, int32_t name );

}