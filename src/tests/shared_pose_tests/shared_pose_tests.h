#pragma once

#include "tests/suite/suite.h"
#include "tests/animator_tests/animator_tests.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"

#define SHARED_POSE_TICKS 240
#define SHARED_POSE_AWAY_FROM 60
#define SHARED_POSE_AWAY_TO 110
#define SHARED_POSE_STATE_MOST 32
#define SHARED_POSE_SWING_TICKS 150
#define SHARED_POSE_HASH 0xa3a9f3cbb78a74e2ull

namespace tests {

	extern const char* const shared_pose_machine;

	void shared_pose_stand ( animator_stage& stage );

	void shared_pose_bytes ( const world::world& in, world::entity one, stock::list < uint8_t >& out );

	void shared_pose_place ( const world::world& from, world::world& into, world::entity one );

	void poses_come_from_sent_state_alone ( check& report );

	void clip_fades_come_from_sent_state_alone ( check& report );

	bool shared_pose_swing_open ( check& report, animator_stage& stage );

	void shared_pose_swing ( animator_stage& stage, int32_t tick );

	void gestures_come_from_sent_state_alone ( check& report );

	void gestures_are_sent_when_they_change ( check& report );

	void damaged_gestures_are_refused ( check& report );

	void damaged_states_are_refused ( check& report );

	void ragdoll_poses_are_worked_out_again_from_their_state ( check& report );

	void shared_pose_tests ( suite& into );

}