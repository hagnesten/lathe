#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	bool attached_hidden ( const translation& t, int32_t symbol );

	int32_t attached_next ( const translation& t, int32_t symbol );

	bool attached_joins ( const translation& t, int32_t symbol );

	int32_t attached_module ( const translation& t, int32_t place );

	int32_t attached_function ( const translation& t, int32_t function_index );

	bool attached_member ( const translation& t, int32_t record_index );

	bool attached_elsewhere ( const translation& t, int32_t place );

	void attached_skip ( translation& t );

	void attached_loosen ( translation& t, int32_t first, int32_t end );

	void attached_export ( translation& t );

	void attached_again ( translation& t, int32_t symbol );

	void attached_ending ( const translation& t, int32_t home, stock::writer& out );

}