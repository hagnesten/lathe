#pragma once

#include "tests/suite/suite.h"
#include "animation/skeletal/striding/striding.h"

#define STRIDES_LEGS 8
#define STRIDES_LEG_JOINTS 4
#define STRIDES_STEP 0.0166666675f
#define STRIDES_BODY_HIGH 0.5f

namespace tests {

	struct stride_walk {

		animation::skeleton bones;
		animation::stride_plan plan;
		animation::stride_rule rule;
		animation::stride_body body;
		animation::stride_state state;
		animation::stride_reading reading;
		stock::list < int32_t > landed;
		float slope = 0.0f;
		float ledge = 0.0f;

	};

	void strides_joint ( animation::skeleton& into, const char* name, int32_t parent, stock::vector3 at );

	bool strides_spider ( check& report, stride_walk& out );

	animation::stride_ground strides_ground ( const stride_walk& walk, stock::vector3d at );

	void strides_tick ( stride_walk& walk, stock::vector3 speed, float turn );

	void strides_find_the_legs_and_their_turns ( check& report );

	void strides_keep_standing_feet_where_they_stand ( check& report );

	void strides_come_to_rest_under_the_body ( check& report );

	void strides_lay_the_body_on_the_ground ( check& report );

	void legs_walk_characters_on_the_tick_and_rewind ( check& report );

	void legs_go_back_with_a_character_moved_back ( check& report );

	void legs_walk_the_deck_of_a_flying_ship_as_of_one_at_rest ( check& report );

	void strides_tests ( suite& into );

}