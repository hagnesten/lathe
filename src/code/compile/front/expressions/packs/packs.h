#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	bool expressions_fold_operator ( const translation& t, int32_t at );

	int32_t expressions_fold_dots ( const translation& t, int32_t open, int32_t close );

	operand expressions_fold_operand ( translation& t, int32_t first, int32_t end, const pack_expansion& packs, int32_t index );

	operand expressions_fold ( translation& t, int32_t open, int32_t dots, int32_t close );

	operand expressions_fold_logical ( translation& t, bool is_and, const stock::list < int32_t >& firsts, const stock::list < int32_t >& ends, const stock::list < int32_t >& indexes, const pack_expansion& packs, int32_t place );

	bool expressions_expand ( translation& t, int32_t start, int32_t end, stock::list < operand >& out );

}