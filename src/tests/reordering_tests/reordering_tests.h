#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

namespace tests {

	stock::text reordering_word ( const stock::text& escaped );

	void reordering_cut ( const stock::text& line, char at, stock::list < stock::text >& out );

	int32_t reordering_number ( const stock::text& digits );

	void reordering_knows_the_parts_of_syllables ( check& report );

	void reordering_agrees_with_another_shaper ( check& report );

	void reordering_survives_scrambled_text ( check& report );

	void reordering_tests ( suite& into );

}