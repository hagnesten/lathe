#pragma once

#include "tests/suite/suite.h"
#include "stock/threading/atomic/atomic.h"

namespace tests {

	struct sound_tally {

		stock::atomic < int64_t > frames;
		stock::atomic < int32_t > calls;
		stock::atomic < int32_t > odd;
		int32_t channels = 0;

	};

	void sound_feed_silence ( void* given, float* frames, int32_t frame_count, int32_t channels );

	void sound_count_heard ( void* given, const float* frames, int32_t frame_count, int32_t channels );

	void sound_skipped ( const char* test, const char* why );

	void sound_devices_list_with_names_and_formats ( check& report );

	void sound_output_asks_for_frames_while_running ( check& report );

	void sound_input_hears_a_loopback_while_running ( check& report );

	void sound_streams_play_to_a_null_server ( check& report );

	void sound_open_refuses_unknown_devices ( check& report );

	void sound_tests ( suite& into );

}