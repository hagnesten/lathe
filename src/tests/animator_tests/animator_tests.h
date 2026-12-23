#pragma once

#include "tests/suite/suite.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "animation/skeletal/skeletons/skeletons.h"
#include "animation/skeletal/animators/animators.h"
#include "animation/skeletal/shelf/shelf.h"

#define ANIMATOR_TEST_STEP ( 1.0 / 60.0 )
#define ANIMATOR_TEST_HASH 0x6c8f3408228903e0ull

namespace tests {

	struct animator_stage {

		stock::text root;
		world::world game;
		world::schedule plan;
		world::entity hero;
		const animation::shelf_model* model = nullptr;
		int32_t heard = 0;
		uint32_t last_key = 0;

	};

	extern const char* const animator_test_machine;

	extern const char* const animator_layered_machine;

	const animation::shelf_model* animator_shelf ( check& report, const char* machine, stock::text& root );

	world::entity animator_hero ( world::world& in, const double* place, bool machine, const char* clip );

	bool animator_stage_open ( check& report, animator_stage& stage, const char* machine, const char* clip );

	void animator_stage_close ( animator_stage& stage );

	void animator_ticks ( animator_stage& stage, int32_t count );

	void animator_pose ( animator_stage& stage, animation::pose& out );

	void animator_set ( animator_stage& stage, const char* name, float value );

	float animator_get ( animator_stage& stage, const char* name );

	bool animator_layer ( animator_stage& stage, int32_t layer, animation::animator_layer& out );

	float animator_angle ( stock::quaternion turn );

	float animator_turn_gap ( stock::quaternion a, stock::quaternion b );

	void animator_expected ( const animation::shelf_model& model, const char* clip, float time, animation::pose& out );

	uint64_t animator_hash ( animator_stage& stage );

	void animators_play_clips_on_the_tick ( check& report );

	void poses_draw_between_ticks ( check& report );

	void animators_fade_between_clips ( check& report );

	void state_machines_take_transitions_over_ticks ( check& report );

	void state_machines_read_write_and_refuse ( check& report );

	void spreads_weigh_their_points ( check& report );

	void layers_mask_and_add_over_the_base ( check& report );

	void blended_foot_cycles_stay_in_step ( check& report );

	void animators_go_on_after_a_speed_that_is_no_number ( check& report );

	void root_motion_moves_the_entity ( check& report );

	void animator_events_reach_game_systems ( check& report );

	void animators_give_the_same_bits_every_run ( check& report );

	void snapshots_rewind_animators ( check& report );

	void skeletal_types_match_the_sdk ( check& report );

	void animator_tests ( suite& into );

}