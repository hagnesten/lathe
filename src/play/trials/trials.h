#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define TRIALS_EXTENSION ".trial"
#define TRIALS_FILE_MOST ( 1 << 20 )
#define TRIALS_STEPS_MOST 512
#define TRIALS_SECONDS_MOST 600.0f

namespace play {

	enum class trial_act : uint8_t {

		HOLD,
		SEND,
		EXPECT,
		COUNT

	};

	enum class trial_test : uint8_t {

		ABOVE,
		BELOW,
		AT_LEAST,
		AT_MOST,
		EQUAL,
		NOT_EQUAL,
		EXISTS,
		GONE,
		COUNT

	};

	struct trial_step {

		trial_act act = trial_act::EXPECT;
		float at = 0.0f;
		float until = 0.0f;
		bool always = false;
		stock::text word;
		float x = 1.0f;
		float y = 0.0f;
		int32_t player = 1;
		stock::text who;
		stock::text field;
		trial_test test = trial_test::EXISTS;
		stock::text value;

	};

	struct trial {

		stock::text scene;
		float seconds = 5.0f;
		bool faults = false;
		stock::list < trial_step > steps;

	};

	const char* trials_act_name ( trial_act act );

	const char* trials_test_name ( trial_test test );

	bool trials_act_find ( const char* name, trial_act& out );

	bool trials_test_find ( const char* name, trial_test& out );

	bool trials_read ( const char* letters, int32_t size, trial& out, stock::text& why );

	int32_t trials_settle ( trial& of, int32_t followed = -1 );

	bool trials_fine ( const trial& of, stock::text& why );

	const char* trials_wrong ( const trial& of, const trial_step& one );

	void trials_write ( const trial& from, stock::text& out );

	stock::text trials_title ( const trial_step& of );

}