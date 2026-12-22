#pragma once

#include "code/compile/front/reader/reader.h"
#include "code/compile/front/unit/unit.h"

#define PLACING_POINTER 8
#define PLACING_MOST_ELEMENTS 64

namespace code {

	struct placing_claim {

		int32_t vbase = -1;
		int32_t holder = -1;
		int32_t root = -1;
		int64_t offset = 0;

	};

	struct placing_state {

		int32_t record = -1;
		int64_t bits = 0;
		int64_t size = 0;
		int32_t align = 1;
		stock::list < empty_part > empties;
		stock::list < placing_claim > claims;
		stock::list < int32_t > placed;

	};

	void placing_record ( translation& t, int32_t record_index, const attribute_set& marks );

	void placing_tables ( translation& t, int32_t record_index );

	void placing_lead ( translation& t, int32_t record_index );

	void placing_leads ( const translation& t, int32_t record_index, stock::list < int32_t >& out );

	bool placing_nearly_empty ( const translation& t, int32_t record_index );

	int32_t placing_nearest ( const translation& t, int32_t record_index, const stock::list < int32_t >& led, int32_t& first );

	void placing_claims ( const translation& t, placing_state& state, int32_t holder, int32_t root, int64_t offset, stock::list < int32_t >& seen );

	void placing_follow ( translation& t, placing_state& state, int32_t holder, int32_t root, int64_t inner, int64_t offset );

	int64_t placing_base ( translation& t, placing_state& state, int32_t base );

	void placing_virtual ( translation& t, placing_state& state, int32_t base, int64_t offset );

	void placing_virtuals ( translation& t, placing_state& state, int32_t record_index );

	void placing_field ( translation& t, placing_state& state, int32_t field_index );

	void placing_bits ( translation& t, placing_state& state, int32_t field_index );

	void placing_parts ( translation& t, int32_t type, bool part, stock::list < empty_part >& out );

	bool placing_fits ( const placing_state& state, const stock::list < empty_part >& parts, int64_t offset );

	void placing_keep ( placing_state& state, const stock::list < empty_part >& parts, int64_t offset );

	bool placing_plain ( translation& t, int32_t type );

	int64_t placing_up ( int64_t value, int64_t align );

}