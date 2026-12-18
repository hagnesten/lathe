#pragma once

#include "proof/suite/suite.h"
#include "base/atomic/atomic.h"

namespace proof {

	struct sound_tally {

		base::atomic < int64_t > frames;
		base::atomic < int32_t > calls;
		base::atomic < int32_t > odd;
		int32_t channels = 0;

	};

	void sound_feed_silence ( void* given, float* frames, int32_t frame_count, int32_t channels );

	void sound_skipped ( const char* test, const char* why );

	void sound_devices_list_with_names_and_formats ( check& report );

	void sound_output_asks_for_frames_while_running ( check& report );

	void sound_open_refuses_unknown_devices ( check& report );

	void sound_tests ( suite& into );

}