#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/game/narrating/narrating.h"
#include "tests/interface_tests/interface_tests.h"
#include "tests/suite/suite.h"

namespace tests {

	void narrating_frame ( interface_bench& bench, int32_t order );

	stock::text narrating_said ( const stock::list < gui::narrated >& tree );

	void narrating_reads_every_widget ( check& report );

	void narrating_follows_the_focus ( check& report );

	void narrating_tests ( suite& into );

}