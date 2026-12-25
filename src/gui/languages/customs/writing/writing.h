#pragma once

#include "gui/languages/customs/table/table.h"
#include "stock/calendar/dates/dates.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/writer/writer.h"
#include "sdk/lathe/lathe.h"

#define CUSTOMS_DECIMALS_MOST 9
#define CUSTOMS_DECIMALS_USUAL 3
#define CUSTOMS_SECONDS_MOST 9000000000.0

namespace gui {

	enum class custom_shape : uint8_t {

		PLAIN,
		NUMBER,
		PERCENT,
		DAY,
		DAY_LONG,
		TIME

	};

	struct custom_place {

		int32_t which = 0;
		int32_t size = 0;
		int32_t decimals = -1;
		custom_shape shape = custom_shape::PLAIN;

	};

	bool customs_place ( const char* letters, int32_t size, int32_t at, custom_place& out );

	bool customs_shape ( const char* letters, int32_t size, custom_place& out );

	const custom_row& customs_of ( const char* code );

	void customs_say ( const custom_row& row, const custom_place& place, const lathe::ui_argument& given, stock::writer& out );

	void customs_number ( const custom_row& row, double value, int32_t decimals, stock::writer& out );

	void customs_percent ( const custom_row& row, double value, int32_t decimals, stock::writer& out );

	void customs_date ( const custom_row& row, const char* pattern, const stock::date_parts& when, stock::writer& out );

	void customs_date_part ( const custom_row& row, char letter, int32_t times, const stock::date_parts& when, stock::writer& out );

	void customs_digits ( const custom_row& row, int64_t value, int32_t least, stock::writer& out );

}