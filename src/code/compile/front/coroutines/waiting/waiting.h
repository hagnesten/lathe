#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	enum class waiting_kind : uint8_t {
		WRITTEN,
		YIELDED,
		FIRST,
		LAST
	};

	operand waiting_promise ( translation& t );

	bool waiting_has ( translation& t, const char* name );

	bool waiting_allowed ( translation& t, int32_t place );

	operand waiting_converted ( translation& t, const operand& given, int32_t place );

	operand waiting_handle ( translation& t, int32_t place );

	void waiting_drop ( translation& t, int32_t place );

	int32_t waiting_next ( translation& t, const operand& given, int32_t resumed, int32_t place );

	bool waiting_suspend ( translation& t, const operand& waited, waiting_kind kind, int32_t resumed, int32_t place );

	operand waiting_for ( translation& t, operand given, waiting_kind kind, int32_t place );

	operand waiting_await ( translation& t );

	operand waiting_yield ( translation& t );

}