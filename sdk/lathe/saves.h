#pragma once

#include "basics.h"
#include "input.h"

namespace lathe {

	enum class save_act : int32_t {

		KEEP,
		OPEN,
		DROP,
		RESTORE,
		COUNT,
		FIND,
		LOOK

	};

	struct last_crash {

		text report;

	};

	struct save_facts {

		const char* slot = "";
		const char* title = "";
		const char* problem = "";
		int64_t tick = 0;
		int64_t written = 0;
		int64_t size = 0;

	};

	struct photo_request {

		const char* name = "";
		int32_t width = 0;
		int32_t height = 0;

	};

	struct photo_facts {

		const char* file = "";
		const char* problem = "";
		int32_t waiting = 0;
		int32_t taken = 0;
		bool drawing = false;

	};

	enum class choice_act : int32_t {

		NUMBER,
		SWITCH,
		WORDS,
		HAS,
		DROP,
		SET_NUMBER,
		SET_SWITCH,
		SET_WORDS

	};

}