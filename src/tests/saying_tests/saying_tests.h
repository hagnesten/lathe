#pragma once

#include "tests/suite/suite.h"

namespace tests {

	stock::text saying_heard ( const char* word );

	double saying_strength ( const float* samples, int32_t count, double hertz, double rate );

	void saying_spells_words_as_they_sound ( check& report );

	void saying_knows_every_sound_it_names ( check& report );

	void saying_reads_numbers_and_marks ( check& report );

	void saying_vowels_ring_where_they_should ( check& report );

	void saying_a_sentence_makes_a_clip ( check& report );

	void saying_refuses_what_it_cannot_say ( check& report );

	void saying_plays_in_a_game ( check& report );

	void saying_tests ( suite& into );

}