#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/numbers/random/random.h"

#define ARENA_WIDTH 1280.0f
#define ARENA_HEIGHT 720.0f
#define ARENA_RATE 60
#define ARENA_SPARKS_MOST 6
#define ARENA_DRIFTERS_MOST 32
#define ARENA_MOTES_MOST 512
#define ARENA_HEAT_MOST 100.0f
#define ARENA_PLAYER_RADIUS 14.0f
#define ARENA_SPARK_RADIUS 8.0f
#define ARENA_PUSH 3200.0f
#define ARENA_KEEP 0.89f
#define ARENA_DASH_SPEED 980.0f
#define ARENA_DASH_KEEP 0.95f
#define ARENA_DASH_COST 4.0f
#define ARENA_SPARK_HEAT 12.0f
#define ARENA_HIT_HEAT 20.0f
#define ARENA_SPARKS_PER_LEVEL 8
#define ARENA_COMBO_MOST 5
#define ARENA_COMBO_TICKS 96
#define ARENA_DASH_TICKS 12
#define ARENA_DASH_WAIT 54
#define ARENA_GUARD_TICKS 90
#define ARENA_WAKE_TICKS 60
#define ARENA_EVENT_SPARK 0x01u
#define ARENA_EVENT_HIT 0x02u
#define ARENA_EVENT_DASH 0x04u
#define ARENA_EVENT_LEVEL 0x08u
#define ARENA_EVENT_OVER 0x10u
#define ARENA_BUTTON_DASH 0x01u

namespace ember {

	enum class mote_tone : uint8_t {

		SPARK,
		HEAT,
		COLD,
		TRAIL

	};

	struct arena_input {

		int8_t move_x = 0;
		int8_t move_y = 0;
		uint8_t buttons = 0;

	};

	struct arena_body {

		float x = 0.0f;
		float y = 0.0f;
		float vx = 0.0f;
		float vy = 0.0f;
		float last_x = 0.0f;
		float last_y = 0.0f;

	};

	struct arena_spark {

		arena_body at;
		int32_t age = 0;
		bool live = false;

	};

	struct arena_drifter {

		arena_body at;
		float radius = 0.0f;
		int32_t age = 0;
		bool live = false;

	};

	struct arena_mote {

		arena_body at;
		int32_t life = 0;
		int32_t span = 0;
		mote_tone tone = mote_tone::SPARK;

	};

	struct arena {

		stock::random_state random;
		arena_body player;
		float heat = ARENA_HEAT_MOST;
		int32_t tick = 0;
		int32_t score = 0;
		int32_t taken = 0;
		int32_t level = 1;
		int32_t combo = 0;
		int32_t combo_left = 0;
		int32_t dash_left = 0;
		int32_t dash_wait = 0;
		int32_t guard = 0;
		int32_t over_tick = -1;
		bool over = false;
		uint8_t held = 0;
		uint32_t events = 0;
		arena_spark sparks [ ARENA_SPARKS_MOST ];
		arena_drifter drifters [ ARENA_DRIFTERS_MOST ];
		arena_mote motes [ ARENA_MOTES_MOST ];
		int32_t mote_next = 0;

	};

	void arena_start ( arena& into, uint64_t seed );

	void arena_step ( arena& state, const arena_input& given );

	float arena_drain ( const arena& state );

	int32_t arena_sparks_wanted ( const arena& state );

	int32_t arena_drifters_wanted ( const arena& state );

	float arena_drifter_speed ( const arena& state );

	void arena_direction ( stock::random_state& random, float& x, float& y );

	void arena_remember ( arena_body& body );

	void arena_place_spark ( arena& state, arena_spark& spark );

	void arena_place_drifter ( arena& state, arena_drifter& drifter );

	void arena_burst ( arena& state, float x, float y, int32_t count, float speed, mote_tone tone );

	void arena_move_player ( arena& state, float move_x, float move_y, bool dash );

	void arena_take_sparks ( arena& state );

	void arena_meet_drifters ( arena& state );

	void arena_move_drifters ( arena& state );

	void arena_refill ( arena& state );

	void arena_move_motes ( arena& state );

	uint64_t arena_hash ( const arena& state );

	bool arena_sane ( const arena& state );

}