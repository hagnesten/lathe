#pragma once

#include "code/compile/front/initialize/initialize.h"

namespace code {

	struct aggregate_source {

		stock::list < operand > values;
		int32_t next = 0;
		int32_t start = -1;

	};

	bool aggregates_braced ( translation& t, const init_place& at, int32_t type, int32_t place );

	bool aggregates_spreads ( translation& t, int32_t type, const stock::list < operand >& given );

	void aggregates_values ( translation& t, const init_place& at, int32_t type, const stock::list < operand >& given, int32_t place );

	bool aggregates_scalar ( translation& t, const init_place& at, int32_t type, int32_t place );

	bool aggregates_read ( translation& t, aggregate_source& from );

	bool aggregates_more ( translation& t, aggregate_source& from, bool braced, bool full );

	bool aggregates_takes ( translation& t, int32_t type, const operand& value );

	bool aggregates_element ( translation& t, const init_place& at, int32_t type, aggregate_source& from, int32_t place );

	int64_t aggregates_length ( translation& t, int32_t element, int64_t alike );

	bool aggregates_array ( translation& t, const init_place& at, int32_t type, aggregate_source& from, bool braced, int32_t place );

	int32_t aggregates_named_field ( translation& t, int32_t record_index, int32_t next, int32_t& alias );

	void aggregates_rest ( translation& t, const init_place& at, int32_t record_index, int32_t bases, int32_t first, int32_t end, int32_t place );

	bool aggregates_copy ( translation& t, const init_place& at, int32_t type, aggregate_source& from, int32_t place );

	bool aggregates_record ( translation& t, const init_place& at, int32_t record_index, aggregate_source& from, bool braced, int32_t place );

}