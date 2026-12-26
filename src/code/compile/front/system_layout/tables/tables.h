#pragma once

#include "code/compile/front/system_layout/overriding/overriding.h"
#include "code/compile/front/unit/unit.h"

#define TABLES_ENTRY 8
#define TABLES_BEFORE 2

namespace code {

	struct table_number {

		int64_t value = 0;
		int32_t vbase = -1;
		int32_t function = -1;

	};

	enum class table_item_kind : uint8_t {

		NUMBER,
		INFO,
		CALL,
		DELETE

	};

	struct table_item {

		table_item_kind kind = table_item_kind::NUMBER;
		int64_t number = 0;
		overrider chosen;
		moved_call move;

	};

	struct table_point {

		inside_part part;
		int64_t offset = 0;

	};

	struct table_group {

		whole_layout whole;
		int32_t record = -1;
		int32_t tied = -1;
		stock::list < table_item > items;
		stock::list < table_point > points;
		stock::list < table_point > tables;

	};

	struct pointer_entry {

		inside_part part;
		int32_t record = -1;
		int64_t start = 0;
		int32_t vbase = -1;
		int64_t inner = 0;
		bool sub_table = false;

	};

	void tables_build ( translation& t, int32_t record_index, const whole_layout& whole, table_group& out );

	void tables_one ( translation& t, table_group& out, const inside_part& part, bool is_virtual, bool through );

	void tables_inside ( translation& t, table_group& out, const inside_part& part, bool through );

	void tables_virtuals ( translation& t, table_group& out, int32_t record_index, stock::list < int32_t >& seen );

	bool tables_leads ( const translation& t, const table_group& group, const inside_part& at, const inside_part& part );

	void tables_numbers ( translation& t, const whole_layout& whole, int32_t top, const inside_part& part, int64_t from, bool is_virtual, stock::list < table_number >& out );

	void tables_vbases ( const translation& t, const whole_layout& whole, int32_t record_index, int64_t from, stock::list < table_number >& out );

	void tables_vcalls ( translation& t, const whole_layout& whole, int32_t top, const inside_part& part, int64_t from, stock::list < table_number >& out );

	void tables_calls ( translation& t, const whole_layout& whole, const inside_part& part, stock::list < overrider >& out );

	inside_part tables_lead ( const translation& t, const whole_layout& whole, const inside_part& part );

	moved_call tables_move ( translation& t, const table_group& group, const overrider& slot, const overrider& chosen );

	bool tables_path ( const translation& t, const whole_layout& whole, const inside_part& from, const inside_part& to, int32_t& vbase, int64_t& inner );

	int64_t tables_vbase_position ( translation& t, int32_t record_index, int32_t vbase );

	int64_t tables_vcall_position ( translation& t, int32_t vbase, int32_t function_index );

	int64_t tables_point ( const table_group& group, const inside_part& part );

	void tables_pointers ( translation& t, const whole_layout& whole, int32_t record_index, bool top, stock::list < pointer_entry >& out );

	void tables_inner_pointers ( translation& t, const whole_layout& whole, const pointer_entry& from, const inside_part& part, bool through, stock::list < int32_t >& seen, stock::list < pointer_entry >& out );

	void tables_virtual_pointers ( translation& t, const whole_layout& whole, int32_t record_index, stock::list < int32_t >& seen, stock::list < pointer_entry >& out );

	int32_t tables_pointer_at ( const stock::list < pointer_entry >& pointers, const inside_part& part, int32_t record_index, bool sub_table );

}