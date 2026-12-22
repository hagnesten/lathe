#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void shell_inspector_edits_values ( check& report );

	void shell_inspector_adds_and_removes ( check& report );

	void shell_inspector_checks_and_scrubs ( check& report );

	void shell_inspector_keeps_ranges_and_shows_tips ( check& report );

	void shell_inspector_ends_a_drag_whose_field_goes_away ( check& report );

	void shell_inspector_adds_components_by_their_shown_names ( check& report );

	void shell_inspector_takes_text_without_quotes ( check& report );

	void shell_inspector_keeps_typed_numbers_exact ( check& report );

	void shell_inspector_tests ( suite& into );

}