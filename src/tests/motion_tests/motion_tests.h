#pragma once

#include "tests/suite/suite.h"
#include "models/model/model.h"
#include "animation/skeletal/skeletons/skeletons.h"

#define MOTION_TEST_JOINTS 60
#define MOTION_TEST_RATE 30
#define MOTION_TEST_SAMPLES 4000

namespace tests {

	models::model_channel motion_channel ( int32_t node, int32_t path, int32_t blend, int32_t parts );

	void motion_key ( models::model_channel& into, float time, const float* value );

	void motion_chain ( int32_t joints, models::model& out );

	void motion_busy_clip ( int32_t joints, float length, models::model_clip& out );

	void motion_samples_moves_turns_and_sizes_by_hand ( check& report );

	void motion_slerp_takes_the_short_way ( check& report );

	void motion_cubic_keys_follow_hermite ( check& report );

	void motion_skeletons_order_and_place_joints ( check& report );

	void motion_poses_round_trip_through_bytes ( check& report );

	void motion_packing_drops_keys_a_line_rebuilds ( check& report );

	void motion_packing_keeps_within_its_stated_error ( check& report );

	void motion_packed_clips_pose_like_their_source ( check& report );

	void motion_still_tracks_are_worked_out_once ( check& report );

	void motion_keys_are_found_however_they_are_spaced ( check& report );

	void motion_tests ( suite& into );

}