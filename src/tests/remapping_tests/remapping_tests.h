#pragma once

#include "tests/interface_tests/interface_tests.h"
#include "input/remapping/remapping.h"

#define REMAPPING_ACTIONS "lathe actions 1\naction move stick move\naction dash button 0\naction use button 1\naction look stick look\nbind move keys \"A\" \"D\" \"W\" \"S\"\nbind move stick left_x left_y dead 0.2 flip_y\nbind dash key \"Space\"\nbind dash pad south\nbind use key \"E\"\nbind use pad west\nbind look motion scale 0.002\nbind look stick right_x right_y dead 0.2\n"

namespace tests {

	struct remapping_bench {

		input::action_map map;
		input::remap_desk desk;
		input::device_frame frame;
		int64_t now = 1000000;

		bool open ( check& report );

		void tap ( input::change_kind kind, int32_t code );

		void key ( const char* name );

		void rest ( );

		stock::text bound ( const char* action, bool pad, int32_t index );

		void wait ( const char* action, bool pad, int32_t index );

	};

	void remapping_frame ( interface_bench& bench, float x, float y, bool down );

	void remapping_click ( interface_bench& bench, const char* words );

	void a_pressed_control_takes_the_place_of_another ( check& report );

	void a_control_in_use_is_swapped_or_left_alone ( check& report );

	void escape_and_the_other_device_stop_the_waiting ( check& report );

	void changed_controls_are_kept_as_differences ( check& report );

	void damaged_controls_files_change_nothing ( check& report );

	void the_controls_list_binds_by_mouse_and_keys ( check& report );

	void a_key_pressed_for_a_binding_stays_out_of_the_game ( check& report );

	void players_choose_to_hold_or_to_press ( check& report );

	void remapping_tests ( suite& into );

}