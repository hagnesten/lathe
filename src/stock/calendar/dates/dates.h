#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/writer/writer.h"

#define DATES_SECOND 1000000000ll
#define DATES_DAY_SECONDS 86400ll
#define DATES_EPOCH_SHIFT 719468ll
#define DATES_ERA_DAYS 146097ll

namespace stock {

	struct date_parts {

		int64_t year = 1970;
		int32_t month = 1;
		int32_t day = 1;
		int32_t hour = 0;
		int32_t minute = 0;
		int32_t second = 0;
		int32_t weekday = 4;

	};

	date_parts dates_split ( int64_t nanoseconds );

	int64_t dates_join ( const date_parts& when );

	int64_t dates_days ( int64_t year, int32_t month, int32_t day );

	void dates_write_day ( const date_parts& when, writer& out );

	void dates_write_time ( const date_parts& when, writer& out );

}