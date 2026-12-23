#pragma once

#include "tests/interface_tests/interface_tests.h"
#include "input/fingers/fingers.h"
#include "play/session/session.h"

#define FINGERS_TESTS_MS 1000000ll
#define FINGERS_TESTS_ACTIONS "lathe actions 1\naction move stick move\naction look stick look\naction fire button 0\naction jump button 1\naction zoom axis 0\nbind move stick left_x left_y\nbind look drag scale 0.01\nbind fire key \"F\"\nbind jump gesture double_tap\nbind zoom fingers spread scale 0.5\n"

namespace tests {

	struct fingers_bench {

		input::finger_state fingers;
		input::device_frame held;

		void land ( uint32_t id, float x, float y, int64_t at );

		void move ( uint32_t id, float x, float y, int64_t at );

		void lift ( uint32_t id, int64_t at );

		int32_t count ( input::gesture which ) const;

		int64_t moment ( input::gesture which ) const;

	};

	struct handling_bench {

		interface_bench shown;
		input::action_map map;
		input::remap_desk desk;
		play::play_state* play = nullptr;
		input::device_frame held;

		~handling_bench ( );

		bool open ( check& report );

		void show ( bool controls );

		bool contact ( os::event_kind kind, uint32_t id, float x, float y, int64_t at );

		bool mouse ( os::event_kind kind, int32_t x, int32_t y, int64_t at );

	};

	void taps_swipes_and_holds_are_told_apart ( check& report );

	void two_fingers_spread_and_turn ( check& report );

	void a_dragging_finger_turns_the_aim_at_its_moment ( check& report );

	void controls_on_the_screen_work_actions ( check& report );

	void a_finger_works_the_interface_and_the_mouse_an_on_screen_control ( check& report );

	void the_screen_tells_its_fingers_and_pen ( check& report );

	void fingers_tests ( suite& into );

}