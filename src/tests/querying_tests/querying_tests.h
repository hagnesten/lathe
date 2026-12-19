#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void querying_parses_and_matches ( check& report );

	void querying_labels_and_saved_searches_are_kept ( check& report );

	void querying_content_view_searches_the_whole_game ( check& report );

	void querying_tests ( suite& into );

}