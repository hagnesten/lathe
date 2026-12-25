#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "input/devices/devices.h"
#include "input/pressing/pressing.h"
#include "sdk/lathe/lathe.h"

#define ACTIONS_NONE -1
#define ACTIONS_BITS 32
#define ACTIONS_ANY_PAD -1
#define ACTIONS_MILLISECOND 1000000ll
#define ACTIONS_NEVER 0x7FFFFFFFFFFFFFFFll
#define ACTIONS_LONGEST 10000
#define ACTIONS_BINDINGS 32

namespace input {

	enum class action_kind : uint8_t {

		BUTTON,
		AXIS,
		STICK

	};

	enum class action_target : uint8_t {

		NONE,
		MOVE,
		LOOK,
		BUTTON,
		AXIS

	};

	enum class action_way : uint8_t {

		FIXED,
		HOLD,
		PRESS

	};

	enum class bind_source : uint8_t {

		KEY,
		MOUSE,
		PAD_BUTTON,
		PAD_AXIS,
		KEY_PAIR,
		KEY_SQUARE,
		PAD_STICK,
		PAD_SQUARE,
		MOTION,
		PAD_GYRO,
		DRAG,
		GESTURE,
		FINGERS

	};

	struct binding {

		bind_source source = bind_source::KEY;
		int32_t codes [ 4 ] = { };
		int32_t pad = ACTIONS_ANY_PAD;
		float dead = 0.0f;
		float curve = 1.0f;
		float scale = 1.0f;
		float threshold = 0.5f;
		bool flip_y = false;
		bool chorded = false;
		bind_source chord_source = bind_source::KEY;
		int32_t chord = 0;

	};

	struct action {

		stock::text name;
		action_kind kind = action_kind::BUTTON;
		action_target target = action_target::NONE;
		int32_t bit = 0;
		int32_t context = 0;
		int32_t hold = 0;
		int32_t tap = 0;
		bool whole = false;
		bool alone = false;
		int32_t wait = 0;
		action_way way = action_way::FIXED;
		stock::list < binding > bindings;

	};

	struct action_map {

		int32_t players = 1;
		stock::list < stock::text > contexts;
		stock::list < bool > above;
		stock::list < action > actions;

	};

	struct action_timing {

		bool raw = false;
		bool held = false;
		int64_t since = 0;

	};

	struct action_value {

		float x = 0.0f;
		float y = 0.0f;
		bool held = false;
		bool pressed = false;
		bool released = false;
		bool forced = false;
		uint32_t presses = 0;
		uint32_t shown = 0;
		action_timing timing;
		action_timing before;

	};

	struct action_player {

		stock::list < action_value > values;
		stock::list < bool > contexts_on;
		int32_t blocked = ACTIONS_NONE;
		bool uncovered = false;
		stock::list < uint32_t > covered;
		lathe::vector2 aim;
		press_watch watch;
		int64_t sampled = 0;

	};

	void actions_start ( const action_map& map, action_player& player );

	int32_t actions_find ( const action_map& map, const char* name );

	int32_t actions_context_find ( const action_map& map, const char* name );

	bool actions_context ( const action_map& map, action_player& player, const char* name, bool on );

	void actions_sample ( const action_map& map, action_player& player, const device_state& now, int64_t at );

	void actions_time ( const action& one, action_timing& of, bool raw, int64_t at );

	int64_t actions_due ( const action& one, const action_timing& of );

	void actions_fill ( const action_map& map, const action_player& player, lathe::input& out );

	const action_value* actions_value ( const action_map& map, const action_player& player, const char* name );

	press_rules actions_rules ( const action_map& map );

	bool actions_live ( const action& one, const action_player& player );

	bool actions_raw ( const action_map& map, const action_player& player, int32_t which, const device_state& now, float& x, float& y );

	bool actions_read ( const action& one, const device_state& now, uint32_t covered, float& x, float& y );

	bool actions_screen ( action_kind kind, const touch_state& now, int32_t which, bool raw, float& x, float& y );

	void actions_cover ( const action_map& map, action_player& player );

	uint32_t actions_covered ( const action_map& map, const action_player& player, int32_t which );

	bool actions_share ( const binding& a, const binding& b );

	void actions_controls ( const binding& bound, bind_source& kind, int32_t& count );

	bool actions_down ( const binding& bound, const device_state& now );

	float actions_axis ( const binding& bound, const device_state& now );

	void actions_stick ( const binding& bound, const device_state& now, float& x, float& y );

	float actions_pad_axis ( const device_state& now, int32_t pad, int32_t axis );

	bool actions_pad_button ( const device_state& now, int32_t pad, int32_t button );

	bool actions_key ( const device_state& now, int32_t key );

	bool actions_chord_held ( const binding& bound, const device_state& now );

	float actions_shape ( float value, float dead, float curve );

}