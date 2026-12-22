#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/writer/writer.h"
#include "net/sessions/client_side/client_side.h"

#define METERING_WINDOW 1000000000ll
#define METERING_FRAMES_LEAST 30.0
#define METERING_STOP 0.1
#define METERING_LOAD_MOST 0.9
#define METERING_SILENT 0.5
#define METERING_LOST_MOST 0.02
#define METERING_UNEVEN_MOST 0.03
#define METERING_TRIP_MOST 0.15

namespace match {

	enum class meter_cause : int32_t {

		NONE,
		COMPUTER,
		SERVER,
		CONNECTION

	};

	struct meter_facts {

		double frames = 0.0;
		double longest = 0.0;
		double load = 0.0;
		double silent = 0.0;
		double lost = 0.0;
		double uneven = 0.0;
		double trip = 0.0;
		double behind = 0.0;

	};

	struct meter {

		meter_facts facts;
		bool known = false;
		int64_t began = 0;
		int64_t previous = 0;
		int64_t longest = 0;
		int32_t frames = 0;
		uint64_t numbered = 0;
		net::link_counters counted;

	};

	void metering_frame ( meter& of, const net::client_side& session, int64_t now );

	meter_cause metering_cause ( const meter_facts& facts );

	void metering_say ( const meter_facts& facts, stock::writer& out );

}