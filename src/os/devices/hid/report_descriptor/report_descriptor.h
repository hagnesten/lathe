#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define HID_MOST_FIELDS 1024
#define HID_MOST_SPANS 4096
#define HID_MOST_SPANS_PER_ITEM 256
#define HID_MOST_DEPTH 32
#define HID_MOST_PUSHES 16
#define HID_MOST_REPORT_BITS 32768
#define HID_MOST_REPORTS 256
#define HID_FLAG_CONSTANT 0x001u
#define HID_FLAG_VARIABLE 0x002u
#define HID_FLAG_RELATIVE 0x004u
#define HID_FLAG_WRAP 0x008u
#define HID_FLAG_NONLINEAR 0x010u
#define HID_FLAG_NO_PREFERRED 0x020u
#define HID_FLAG_NULL_STATE 0x040u
#define HID_FLAG_VOLATILE 0x080u
#define HID_FLAG_BUFFERED 0x100u
#define HID_PAGE_DESKTOP 0x01u
#define HID_PAGE_SIMULATION 0x02u
#define HID_PAGE_BUTTON 0x09u
#define HID_PAGE_CONSUMER 0x0Cu
#define HID_PAGE_PHYSICAL 0x0Fu
#define HID_USAGE( page, id ) ( ( static_cast < uint32_t > ( page ) << 16 ) | static_cast < uint32_t > ( id ) )
#define HID_COLLECTION_PHYSICAL 0x00u
#define HID_COLLECTION_APPLICATION 0x01u
#define HID_COLLECTION_LOGICAL 0x02u

namespace os {

	enum class hid_kind : int32_t {

		INPUT,
		OUTPUT,
		FEATURE

	};

	enum class hid_problem : int32_t {

		NONE,
		CUT_SHORT,
		TOO_DEEP,
		UNBALANCED,
		TOO_MANY_PUSHES,
		POP_EMPTY,
		TOO_MANY_FIELDS,
		TOO_MANY_USAGES,
		REPORT_TOO_LONG,
		TOO_MANY_REPORTS,
		BAD_REPORT_ID,
		BAD_RANGE,
		BAD_FIELD_SIZE

	};

	struct hid_span {

		uint32_t least = 0;
		uint32_t most = 0;

	};

	struct hid_field {

		hid_kind kind = hid_kind::INPUT;
		uint8_t report_id = 0;
		uint32_t flags = 0;
		int32_t bit_offset = 0;
		int32_t bit_size = 0;
		int32_t count = 0;
		int32_t logical_least = 0;
		int32_t logical_most = 0;
		int32_t physical_least = 0;
		int32_t physical_most = 0;
		uint32_t unit = 0;
		int32_t unit_exponent = 0;
		int32_t first_span = 0;
		int32_t span_count = 0;
		uint32_t collection = 0;
		uint32_t application = 0;

	};

	struct hid_report {

		hid_kind kind = hid_kind::INPUT;
		uint8_t id = 0;
		int32_t bits = 0;

	};

	struct hid_layout {

		stock::list < hid_field > fields;
		stock::list < hid_span > spans;
		stock::list < hid_report > reports;
		uint32_t application = 0;
		bool numbered = false;
		hid_problem problem = hid_problem::NONE;
		int32_t problem_at = -1;

	};

	struct hid_globals {

		uint32_t page = 0;
		int32_t logical_least = 0;
		int32_t logical_most = 0;
		uint32_t logical_most_bare = 0;
		int32_t physical_least = 0;
		int32_t physical_most = 0;
		uint32_t physical_most_bare = 0;
		int32_t unit_exponent = 0;
		uint32_t unit = 0;
		int32_t report_size = 0;
		int32_t report_count = 0;
		uint8_t report_id = 0;

	};

	struct hid_local_usage {

		uint32_t value = 0;
		int32_t size = 0;

	};

	struct hid_locals {

		stock::list < hid_span > spans;
		hid_local_usage least;
		hid_local_usage most;
		bool has_least = false;
		bool has_most = false;

	};

	struct hid_parser {

		hid_layout* layout = nullptr;
		hid_globals now;
		hid_globals saved [ HID_MOST_PUSHES ];
		int32_t pushes = 0;
		uint32_t collections [ HID_MOST_DEPTH ] = { };
		uint8_t collection_kinds [ HID_MOST_DEPTH ] = { };
		int32_t depth = 0;
		hid_locals locals;

	};

	const char* hid_problem_name ( hid_problem which );

	bool hid_parse ( const uint8_t* bytes, int32_t size, hid_layout& layout );

	bool hid_fail ( hid_parser& parser, hid_problem problem, int32_t at );

	uint32_t hid_full_usage ( const hid_parser& parser, hid_local_usage usage );

	bool hid_add_main ( hid_parser& parser, hid_kind kind, uint32_t flags, int32_t at );

	hid_report* hid_find_report ( hid_layout& layout, hid_kind kind, uint8_t id );

	const hid_report* hid_find_report ( const hid_layout& layout, hid_kind kind, uint8_t id );

	int32_t hid_report_bytes ( const hid_layout& layout, hid_kind kind, uint8_t id );

	int32_t hid_usage_count ( const hid_layout& layout, const hid_field& field );

	uint32_t hid_usage_at ( const hid_layout& layout, const hid_field& field, int32_t slot );

	bool hid_read_bits ( const uint8_t* report, int32_t size, int32_t bit_offset, int32_t bit_size, uint32_t& out );

	bool hid_write_bits ( uint8_t* report, int32_t size, int32_t bit_offset, int32_t bit_size, uint32_t value );

	int32_t hid_field_bit ( const hid_layout& layout, const hid_field& field, int32_t slot );

	bool hid_read_value ( const hid_layout& layout, const hid_field& field, const uint8_t* report, int32_t size, int32_t slot, int32_t& value );

	bool hid_write_value ( const hid_layout& layout, const hid_field& field, uint8_t* report, int32_t size, int32_t slot, int32_t value );

}