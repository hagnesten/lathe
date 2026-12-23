#pragma once
#include "code/compile/front/templates/templates.h"

namespace code {

	bool instances_open_argument ( const translation& t, const template_argument& one );

	bool instances_open ( const translation& t, const template_argument* arguments, int32_t count );

	bool instances_allowed ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t place );

	int32_t instances_class ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t place );

	void instances_finish ( translation& t, int32_t type );

	void instances_nested ( translation& t, int32_t record_index );

	void instances_complete ( translation& t, int32_t record_index );

	int32_t instances_alias ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t place );

	int32_t instances_variable ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t place );

	int32_t instances_function ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t place );

	int32_t instances_replay ( translation& t, int32_t from, int32_t template_index, const template_argument* arguments, int32_t count, int32_t known );

}