#pragma once

#include "code/compile/front/supplied/supplied.h"
#include "code/compile/front/unit/unit.h"

namespace code {

	operand atomic_objects ( translation& t, const supplied_function& called, int32_t place );

	bool atomic_objects_given ( translation& t, stock::list < operand >& given, int32_t type );

	bool atomic_objects_whole ( int64_t size );

	void atomic_objects_lower ( translation& t, const supplied_function& called, ir_type width, bool strict, const stock::list < operand >& given, operand& made );

	operand atomic_objects_library ( translation& t, const supplied_function& called, int64_t size, const stock::list < operand >& given, int32_t place );

	operand atomic_objects_flag ( translation& t, const supplied_function& called, int32_t place );

	operand atomic_objects_free ( translation& t, const supplied_function& called, int32_t place );

	operand atomic_objects_pair ( translation& t, const supplied_function& called, int32_t place );

}