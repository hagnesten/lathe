#pragma once

#include "tests/suite/suite.h"
#include "workshop/bookmarking/bookmarking.h"

namespace tests {

	void bookmarking_reads_digits_as_bookmarks ( check& report );

	void bookmarking_keeps_views_and_goes_back ( check& report );

	void bookmarking_tests ( suite& into );

}