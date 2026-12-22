#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "world/world/world.h"
#include "animation/clips/clips.h"

#define CLIPS_TESTS_TICKS 120
#define CLIPS_TESTS_HASH 0xcb33f6956e9400deull

namespace tests {

	animation::clip_key clips_key ( float time, float value, uint32_t curve );

	world::entity clips_named ( world::world& game, world::entity parent, const char* name );

	world::entity clips_make ( world::world& game, world::entity animator, const animation::clip_data& data );

	void clips_sample_linear_step_and_bezier_exactly ( check& report );

	void clips_round_trip_bytes_and_scenes ( check& report );

	void clips_refuse_damage_with_reasons ( check& report );

	void clips_animator_plays_blends_and_swaps ( check& report );

	void clips_animator_sends_events_on_frames ( check& report );

	void clips_animation_is_the_same_everywhere ( check& report );

	void clips_types_match_the_sdk ( check& report );

	void clips_game_code_drives_animators ( check& report );

	void clips_tests ( suite& into );

}