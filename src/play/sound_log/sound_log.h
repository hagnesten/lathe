#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sdk/lathe/lathe.h"

#define SOUND_LOG_KEPT 1024
#define SOUND_LOG_NEAR 12
#define SOUND_LOG_JOIN 0.5

namespace play {

	struct hearing_state;

	enum class log_kind : int32_t {

		STARTED,
		ENDED,
		HEARD,
		UNHEARD,
		ASKED,
		PROBLEM,
		REFUSED

	};

	struct log_entry {

		double second = 0.0;
		log_kind kind = log_kind::STARTED;
		stock::text name;
		stock::text bus;
		double value = 0.0;
		int32_t times = 1;

	};

	struct log_slot {

		uint32_t generation = 0;
		bool taken = false;
		bool mixed = false;
		double started = 0.0;
		stock::text name;
		stock::text bus;

	};

	struct sound_log {

		bool on = false;
		stock::list < log_entry > entries;
		stock::list < log_slot > slots;
		stock::text problem;
		int32_t refused = 0;
		int64_t written = 0;

	};

	const char* log_word ( log_kind kind );

	void log_add ( sound_log& log, double second, log_kind kind, const stock::text& name, const stock::text& bus, double value = 0.0 );

	void log_follow ( hearing_state& state );

	void log_asked ( hearing_state& state, const lathe::sound_request& one );

	stock::text log_words ( const log_entry& one );

	stock::text log_line ( const log_entry& one );

	bool log_matches ( const log_entry& one, const char* find );

}