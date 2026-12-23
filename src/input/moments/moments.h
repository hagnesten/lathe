#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "input/actions/actions.h"
#include "input/stamps/stamps.h"
#include "sdk/lathe/lathe.h"

#define MOMENTS_CHANGES 16
#define MOMENTS_ONE 65536.0
#define MOMENTS_TURNS 4
#define MOMENTS_TURN_LEAST 0.01f
#define MOMENTS_QUIET 10000000ll
#define MOMENTS_STILL 1000000ll
#define MOMENTS_PITCH 1.5533431f

namespace input {

	struct moment_rules {

		bool on = true;
		int32_t most = MOMENTS_CHANGES;
		press_rules presses;

	};

	struct aim_sample {

		float fraction = 0.0f;
		lathe::vector2 aim;

	};

	struct moment_walk {

		const action_map* map = nullptr;
		action_player* player = nullptr;
		device_state state;
		stock::list < bool > down;
		stock::list < action_timing > timings;
		stock::list < lathe::input_event > events;
		stock::list < aim_sample > path;
		lathe::vector2 move;
		int64_t turned_at = 0;
		int64_t start = 0;
		int64_t length = 0;
		double step = 0.0;
		float reached = 0.0f;

	};

	void moments_state ( const device_frame& now, int64_t at, device_state& out );

	void moments_fill ( const action_map& map, action_player& player, const device_frame& now, const moment_rules& rules, double step, lathe::input& out );

	void moments_fit ( lathe::input& of, const moment_rules& rules );

	void moments_keep ( stock::list < lathe::input_event >& events, const moment_rules& rules, lathe::input& of );

	void moments_store ( const stock::list < lathe::input_event >& events, bool stamped, lathe::input& of );

	void moments_begin ( moment_walk& walk, lathe::input& out );

	void moments_change ( moment_walk& walk, const device_change& one, float fraction );

	void moments_time ( moment_walk& walk, int32_t action, bool raw, int64_t at );

	void moments_due ( moment_walk& walk, int64_t until );

	void moments_end ( moment_walk& walk, lathe::input& out );

	bool moments_timed ( const action& one );

	void moments_steer ( moment_walk& walk, float fraction );

	void moments_turn ( moment_walk& walk, const device_change& one, const change_log& log, float fraction );

	void moments_aim ( lathe::vector2& aim, float yaw, float pitch );

	uint32_t moments_bit ( const action& one );

	void moments_press ( moment_walk& walk, int32_t action, bool down, float fraction );

	void moments_event ( moment_walk& walk, uint32_t action, bool down, float fraction );

	bool moments_steady ( const action& one, const action_value& value );

	uint32_t moments_limit ( stock::list < lathe::input_event >& events, int32_t most );

	void moments_path ( const stock::list < aim_sample >& path, stock::list < lathe::input_event >& events, const lathe::input& ends, int32_t most );

	void moments_flatten ( lathe::input& of );

	void moments_plain ( lathe::input& of );

	float moments_fraction ( int64_t time, int64_t start, int64_t length );

}