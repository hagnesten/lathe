#pragma once

#include "code/compile/front/system_names/entities/entities.h"
#include "code/compile/front/unit/unit.h"

namespace code {

	structor_form structors_form ( const translation& t, int32_t function_index );

	bool structors_takes_tables ( const translation& t, int32_t function_index );

	bool structors_wraps ( function_made made );

	int32_t structors_written ( translation& t, int32_t record_index );

	int32_t structors_add ( translation& t, int32_t record_index, int32_t target, function_made made );

	int32_t structors_build ( translation& t, int32_t constructor, structor_form form );

	int32_t structors_destroy ( translation& t, int32_t record_index, structor_form form );

	void structors_begin ( translation& t, int32_t function_index );

	void structors_emit ( translation& t, int32_t function_index );

	void structors_beside ( translation& t, int32_t function_index );

}