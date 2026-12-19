#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void recovering_keeps_and_finds_unsaved_code ( check& report );

	void recovering_offers_to_restore_or_discard ( check& report );

	void recovering_tests ( suite& into );

}