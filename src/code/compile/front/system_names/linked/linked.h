#pragma once

#include "code/compile/front/system_names/entities/entities.h"

namespace code {

	void linked_function ( translation& t, int32_t function_index, structor_form form, stock::writer& out );

	void linked_variable ( translation& t, int32_t variable_index, const char* prefix, stock::writer& out );

	void linked_offset ( char letter, int64_t offset, int64_t from, stock::writer& out );

	void linked_thunk ( translation& t, int32_t function_index, const moved_call& move, stock::writer& out );

	void linked_building ( translation& t, int32_t whole, int64_t start, int32_t part, stock::writer& out );

	void linked_type ( translation& t, int32_t type, const char* prefix, stock::writer& out );

	void linked_object ( translation& t, int32_t index, stock::writer& out );

}