#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "sound/sources/clip/clip.h"

#define WEAVE_TESTS_RATE 48000

namespace tests {

	bool weave_made ( check& report, const char* lines, const sound::clip* grains, int32_t frames, stock::list < float >& out );

	bool weave_refuse ( const char* lines, const char* why );

	void weave_read_and_write_back ( check& report );

	void weave_refuse_at_their_line ( check& report );

	void weave_sound_their_overtones ( check& report );

	void weave_bend_their_pitch_by_another ( check& report );

	void weave_shape_and_filter ( check& report );

	void weave_lay_grains_over_each_other ( check& report );

	void weave_play_in_a_game ( check& report );

	void weave_tests ( suite& into );

}