#pragma once

#include "tests/suite/suite.h"
#include "sound/mixing/mixer/mixer.h"

namespace tests {

	struct mixer_queue_trial {

		sound::command_queue* queue = nullptr;
		int32_t count = 0;

	};

	void levels_match_known_values ( check& report );

	void pan_law_keeps_power_constant ( check& report );

	void mixer_one_sine_equals_two_at_half_gain ( check& report );

	void mixer_voice_is_silent_before_its_start_sample ( check& report );

	void mixer_pan_keeps_output_power ( check& report );

	void mixer_loops_without_a_seam ( check& report );

	void mixer_fades_move_in_bounded_steps ( check& report );

	void mixer_pause_holds_the_position_and_resume_continues ( check& report );

	void mixer_seek_moves_to_the_frame ( check& report );

	void mixer_silent_voice_returns_at_the_right_position ( check& report );

	void mixer_bus_plays_only_so_many_at_once ( check& report );

	void mixer_limiter_holds_the_peak ( check& report );

	void mixer_buses_apply_gain_mute_solo_and_sends ( check& report );

	void mixer_refuses_send_cycles_and_bad_voices ( check& report );

	void mixer_pitch_moves_through_the_clip_faster ( check& report );

	void mixer_speed_keeps_the_pitch ( check& report );

	void mixer_mix_never_allocates ( check& report );

	void mixer_queue_feed ( void* given );

	void mixer_queue_keeps_order_across_threads ( check& report );

	void resampler_round_trip_keeps_a_sweep_clean ( check& report );

	void mixer_cost_is_measured ( check& report );

	void mixer_tests ( suite& into );

}