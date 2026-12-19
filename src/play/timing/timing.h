#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/formats/lines/lines.h"

#define TIMING_RATE 60
#define TIMING_RATE_LEAST 1
#define TIMING_RATE_MOST 1000
#define TIMING_CATCH_UP 5
#define TIMING_CATCH_UP_MOST 120
#define TIMING_SPEED_LEAST 0.01
#define TIMING_SPEED_MOST 100.0
#define TIMING_SECOND 1000000000.0

namespace play {

	struct timing {

		int32_t rate = TIMING_RATE;
		int32_t catch_up = TIMING_CATCH_UP;
		double speed = 1.0;
		bool smooth = true;

	};

	double timing_step ( const timing& with );

	int64_t timing_interval ( const timing& with );

	bool timing_default ( const timing& with );

	bool timing_check ( const timing& with, stock::text& why );

	void timing_write ( const timing& with, stock::lines_writer& out );

	bool timing_read ( const stock::lines_document& document, int32_t line, timing& out, stock::text& why );

	bool timing_set ( timing& into, const stock::text& field, const stock::text& value, stock::text& why );

	bool timing_field ( const stock::text& field );

}