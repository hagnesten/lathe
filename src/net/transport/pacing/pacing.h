#pragma once

#include "stock/essentials/integers/integers.h"

#define PACING_BURST_SECONDS 0.05
#define PACING_BURST_LEAST 2400.0
#define PACING_JUDGE_LEAST 100000000ll
#define PACING_CUT 0.7
#define PACING_GROW 0.03
#define PACING_LOSS_CUT 0.1
#define PACING_LOST_LEAST 3

namespace net {

	struct pace_state {

		double tokens = 0.0;
		int64_t refilled = 0;
		int32_t rate = 0;
		int64_t judged = 0;
		int32_t window_lost = 0;
		int32_t window_acked = 0;
		bool limited = false;
		int64_t cut_at = 0;
		int32_t cuts = 0;
		int32_t grows = 0;

	};

	void pace_start ( pace_state& of, int32_t rate, int64_t now );

	void pace_refill ( pace_state& of, int64_t now );

	bool pace_can ( const pace_state& of, int32_t bytes );

	void pace_spend ( pace_state& of, int32_t bytes );

	void pace_outcome ( pace_state& of, bool lost, int64_t sent );

	void pace_judge ( pace_state& of, int64_t now, int64_t rtt, int32_t least, int32_t most );

}