#pragma once

#include "tests/suite/suite.h"
#include "stock/numbers/random/random.h"

#define SPEECH_FRAMES 60

namespace tests {

	void speech_made ( stock::list < float >& out );

	double speech_apart ( const stock::list < float >& was, const stock::list < float >& heard );

	void odds_come_back_and_likely_bits_cost_little ( check& report );

	void a_forward_transform_and_its_inverse_give_the_sound_back ( check& report );

	void speech_comes_back_close_within_its_bytes ( check& report );

	void lost_speech_fades_and_damaged_speech_stays_bounded ( check& report );

	void speech_tests ( suite& into );

}