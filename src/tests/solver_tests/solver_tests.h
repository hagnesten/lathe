#pragma once

#include "tests/suite/suite.h"
#include "physics/dynamics/space/space.h"

#define SOLVER_STEP ( 1.0f / 60.0f )
#define SOLVER_SCENE_HASH 0xBAA153F9B70E87ABull

namespace tests {

	int32_t solver_add ( physics::space& in, const physics::shape& form, physics::pose place, physics::body_kind kind );

	int32_t solver_ground ( physics::space& in );

	float solver_twist ( stock::quaternion turn );

	void solver_run ( physics::space& in, int32_t ticks );

	void solver_scene ( physics::space& in );

	void solver_crowd ( physics::space& in );

	void solver_a_falling_ball_follows_gravity ( check& report );

	void solver_a_box_stack_settles_and_sleeps ( check& report );

	void solver_a_tall_stack_does_not_lean ( check& report );

	void solver_bounces_follow_restitution ( check& report );

	void solver_friction_holds_and_slides_by_coulomb ( check& report );

	void solver_friction_is_whole_on_bodies_held_to_a_plane ( check& report );

	void solver_ball_and_distance_joints_keep_their_length ( check& report );

	void solver_hinges_stop_at_limits_and_turn_with_motors ( check& report );

	void solver_sliders_and_fixed_joints_hold ( check& report );

	void solver_springs_swing_at_their_frequency ( check& report );

	void solver_islands_wake_when_touched ( check& report );

	void solver_rests_until_something_changes ( check& report );

	void solver_sensors_see_what_already_sleeps ( check& report );

	bool solver_pairs_are_whole ( physics::space& in );

	void solver_pairs_are_whole_whatever_changes ( check& report );

	void solver_kept_pairs_change_no_bits ( check& report );

	void solver_sleepers_give_way_the_tick_they_are_struck ( check& report );

	void solver_events_report_begin_and_end ( check& report );

	void solver_layers_filter_collisions ( check& report );

	void solver_planar_bodies_stay_in_their_plane ( check& report );

	void solver_kinematic_platforms_carry_bodies ( check& report );

	void solver_queries_respect_layers_and_sensors ( check& report );

	void solver_rays_answer_as_if_every_body_were_tried ( check& report );

	void solver_same_scene_gives_same_bits ( check& report );

	void solver_saved_contacts_resume_the_same_step ( check& report );

	void solver_any_number_of_workers_gives_the_same_bits ( check& report );

	void solver_groups_never_share_a_moving_body ( check& report );

	void solver_steady_ticks_take_no_memory ( check& report );

	void solver_thousand_boxes_fall_within_budget ( check& report );

	void solver_tests ( suite& into );

}