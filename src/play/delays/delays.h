#pragma once

#include "stock/essentials/integers/integers.h"
#include "input/stamps/stamps.h"

#define DELAYS_STAGES 7
#define DELAYS_PICTURE_STAGES 3
#define DELAYS_GIVEN_UP 2000000000ll

namespace play {

	enum class delay_stage : int32_t {

		DEVICE,
		FRAME,
		DRAWING,
		TICK,
		SIMULATION,
		SENDING,
		SERVER

	};

	struct delay_watch {

		int64_t pressed = 0;
		int64_t read = 0;
		int64_t ran = 0;
		int64_t number = -1;
		bool ahead = false;
		bool shown = false;
		bool answered = false;
		int64_t stages [ DELAYS_STAGES ] = { };
		int64_t last [ DELAYS_STAGES ] = { };
		bool known = false;

	};

	extern const char* const delays_names [ DELAYS_STAGES ];

	void delays_read ( delay_watch& of, const input::change_log& log, int64_t now );

	void delays_tick ( delay_watch& of, int64_t until, int64_t began, int64_t ended, int64_t number );

	void delays_picture ( delay_watch& of, int64_t began, int64_t ended );

	void delays_answer ( delay_watch& of, int64_t newest, int64_t trip, int64_t now );

	void delays_settle ( delay_watch& of );

	int64_t delays_sum ( const int64_t* stages, bool picture );

}