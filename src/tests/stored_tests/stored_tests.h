#pragma once

#include "tests/suite/suite.h"

#define STORED_TESTS_ROUNDS 3000

namespace tests {

	void stored_models_come_back_whole ( check& report );

	void stored_models_refuse_damage ( check& report );

	void stored_models_ship_with_their_settings ( check& report );

	void stored_tests ( suite& into );

}