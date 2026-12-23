#pragma once

#include "tests/suite/suite.h"
#include "tests/online_tests/online_tests.h"
#include "sound/speech/line/line.h"

#define TALKING_TEST_FRAME 5000000ll
#define TALKING_TEST_SENT 200

namespace tests {

	struct talking_party {

		online_bench people [ 3 ];
		online_bench* each [ 3 ] = { };
		int64_t now = 1000000000ll;
		int64_t said = 0;

		bool open ( check& report, double range );

		void talk ( int32_t who, int32_t frames );

		bool hears ( int32_t who ) const;

		void hush ( );

	};

	void talking_tone ( sound::microphone& into, int64_t& at, int32_t frames, double hertz );

	int64_t talking_carry ( sound::speech_line& to, int64_t uneven, int32_t lost_every );

	void a_microphone_at_any_rate_gives_speech_frames ( check& report );

	void speech_waits_as_long_as_its_connection_is_uneven ( check& report );

	void damaged_and_hurried_speech_is_not_passed_on ( check& report );

	void players_hear_whom_the_server_lets_them ( check& report );

	void a_voice_carries_as_far_as_the_project_says ( check& report );

	void a_server_cannot_open_a_voice_for_every_number ( check& report );

	void voices_that_fall_silent_make_room ( check& report );

	void talking_tests ( suite& into );

}