#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void a_wrong_guess_names_the_field_the_server_had_otherwise ( check& report );

	void a_value_is_as_far_off_as_its_field_says ( check& report );

	void the_network_view_lists_and_picks_guesses ( check& report );

	void the_network_view_shows_who_is_hidden_and_by_what ( check& report );

	void the_network_view_lists_guessed_events ( check& report );

	void tracing_tests ( suite& into );

}