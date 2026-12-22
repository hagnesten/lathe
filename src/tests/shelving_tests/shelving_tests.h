#pragma once

#include "tests/suite/suite.h"
#include "workshop/shelving/shelving.h"

namespace tests {

	void comparing_finds_added_removed_and_changed ( check& report );

	void comparing_names_what_moved ( check& report );

	void shelving_puts_places_back ( check& report );

	void shelving_saves_compares_and_restores ( check& report );

	void shelving_view_lists_compares_and_restores ( check& report );

	void shelving_tests ( suite& into );

}