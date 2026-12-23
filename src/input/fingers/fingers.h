#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "os/window/window_events/window_events.h"
#include "input/devices/devices.h"

#define FINGERS_NONE -1
#define FINGERS_MOST 16
#define FINGERS_STILL 12.0f
#define FINGERS_NEAR 40.0f
#define FINGERS_SWIPE 48.0f
#define FINGERS_APART_LEAST 8.0f
#define FINGERS_TAP 250000000ll
#define FINGERS_AGAIN 300000000ll
#define FINGERS_SWIFT 300000000ll
#define FINGERS_LONG 500000000ll

namespace input {

	enum class finger_use : uint8_t {

		FREE,
		WIDGET,
		STICK,
		PRESS

	};

	struct finger {

		os::contact now;
		finger_use use = finger_use::FREE;
		int32_t action = 0;
		uint64_t widget = 0;
		float from_x = 0.0f;
		float from_y = 0.0f;
		float reach = 1.0f;
		int64_t since = 0;
		bool strayed = false;
		bool spent = false;
		bool resting = false;

	};

	struct finger_state {

		stock::list < finger > down;
		float unit = 1.0f;
		bool paired = false;
		float apart = 0.0f;
		float angle = 0.0f;
		float turned = 0.0f;
		bool tapped = false;
		int64_t tapped_at = 0;
		float tapped_x = 0.0f;
		float tapped_y = 0.0f;

	};

	void fingers_land ( finger_state& of, const finger& one, int64_t at, device_frame& held );

	void fingers_move ( finger_state& of, const os::contact& now, int64_t at, device_frame& held );

	void fingers_lift ( finger_state& of, uint32_t id, bool taken, int64_t at, device_frame& held );

	void fingers_wait ( finger_state& of, int64_t now, device_frame& held );

	int32_t fingers_find ( const finger_state& of, uint32_t id );

	bool fingers_pair ( const finger_state& of, const finger*& first, const finger*& second );

	void fingers_span ( finger_state& of, int64_t at, device_frame& held );

	void fingers_reach ( const finger& one, float& x, float& y );

	void fingers_stick ( const finger& one, int64_t at, device_frame& held );

	void fingers_swipe ( finger_state& of, finger& one, int64_t at, device_frame& held );

	void fingers_tap ( finger_state& of, const finger& one, int64_t at, device_frame& held );

	void fingers_flick ( gesture which, int64_t at, device_frame& held );

	void fingers_switch ( change_kind kind, int32_t code, bool down, int64_t at, device_frame& held );

	void fingers_slide ( change_kind kind, int32_t code, float value, int64_t at, device_frame& held );

}