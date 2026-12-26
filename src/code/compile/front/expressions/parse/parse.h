#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	operand expressions_comma ( translation& t, const operand& left, const operand& right, int32_t place );

	operand expressions_parse ( translation& t );

	void expressions_unused ( translation& t, const operand& value );

	operand expressions_assignment ( translation& t );

	bool expressions_constant ( translation& t, operand& out );

	bool expressions_truth ( translation& t, bool& holds );

	void expressions_not_constant ( translation& t, int32_t place );

	operand expressions_binary ( translation& t, int32_t least );

	bool expressions_logical_overload ( translation& t, uint32_t mark, const operand& left, int32_t least, int32_t place, operand& out );

	operand expressions_combine ( translation& t, uint32_t mark, const operand& left, const operand& right, int32_t place );

	int32_t expressions_precedence ( const translation& t, uint32_t& mark );

	struct braced_view {

		translation& t;
		int32_t at;
		stock::list < pack_index > packs;

		braced_view ( translation& of, const operand& given );

		~braced_view ( );

	};

	operand expressions_braced ( translation& t );

	bool expressions_arguments ( translation& t, stock::list < operand >& out );

	operand expressions_bad ( );

	bool expressions_is_bad ( const operand& value );

	void expressions_mark_text ( uint32_t mark, stock::writer& out );

}