#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"

#define RECORDS_DEPTH_MOST 32
#define RECORDS_VALUES_MOST 134217728
#define RECORDS_NONE -1

namespace models {

	enum struct record_kind : uint8_t {

		EMPTY,
		DERIVED,
		NUMBER,
		WORDS,
		CHOICE,
		LINK,
		GROUP,
		TYPED

	};

	struct record_value {

		double number = 0.0;
		int64_t place = 0;
		int32_t size = 0;
		int32_t inside = RECORDS_NONE;
		int32_t next = RECORDS_NONE;
		int32_t count = 0;
		record_kind kind = record_kind::EMPTY;

	};

	struct record_part {

		int64_t id = 0;
		int64_t place = 0;
		int32_t size = 0;
		int32_t values = RECORDS_NONE;
		int32_t next = RECORDS_NONE;

	};

	struct record_file {

		const char* letters = nullptr;
		int64_t size = 0;
		stock::list < record_value > values;
		stock::list < record_part > parts;
		stock::table < int64_t, int32_t > named;

	};

	struct record_reader {

		record_file* into = nullptr;
		int64_t at = 0;
		stock::text why;

	};

	bool records_read ( const uint8_t* bytes, int64_t size, record_file& out, stock::text& why );

	bool records_fail ( record_reader& from, const char* what );

	void records_skip ( record_reader& from );

	bool records_take ( record_reader& from, char letter );

	bool records_word ( record_reader& from, const char* word );

	bool records_name ( record_reader& from, int64_t& place, int32_t& size );

	bool records_id ( record_reader& from, int64_t& out );

	bool records_number ( record_reader& from, double& out );

	bool records_leaf ( record_reader& from, record_value& out );

	bool records_values ( record_reader& from, int32_t& out );

	bool records_part ( record_reader& from, int64_t id, int32_t& out );

	bool records_line ( record_reader& from );

	int32_t records_find ( const record_file& in, int64_t id );

	bool records_is ( const record_file& in, int32_t part, const char* name );

	int32_t records_side ( const record_file& in, int32_t part, const char* name );

	int32_t records_value ( const record_file& in, int32_t part, int32_t index );

	int32_t records_link ( const record_file& in, int32_t value );

	int32_t records_link_at ( const record_file& in, int32_t part, int32_t index );

	double records_real ( const record_file& in, int32_t value, double fallback );

	double records_real_at ( const record_file& in, int32_t part, int32_t index, double fallback );

	int32_t records_inside ( const record_file& in, int32_t value );

	bool records_chosen ( const record_file& in, int32_t value, const char* choice );

	bool records_same ( const record_file& in, int64_t place, int32_t size, const char* name );

	stock::text records_text ( const record_file& in, int32_t value );

	int32_t records_hex ( const record_file& in, int64_t at, int64_t end, int32_t digits, uint32_t& out );

}