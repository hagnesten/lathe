#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void sized_integers_wrap_at_their_width ( check& report );

	void sized_integers_convert_and_promote ( check& report );

	void sized_integers_live_in_objects_and_calls ( check& report );

	void sized_integers_work_in_templates ( check& report );

	void sized_integers_are_refused_with_reasons ( check& report );

	void sized_integers_tests ( suite& into );

}