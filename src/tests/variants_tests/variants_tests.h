#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "animation/skeletal/shelf/shelf.h"
#include "tests/suite/suite.h"
#include "tests/animator_tests/animator_tests.h"
#include "tests/figures_tests/figures_tests.h"

namespace tests {

	extern const char* const variants_base;
	extern const char* const variants_arms;

	void variants_file ( const stock::text& root, const char* name, const char* words );

	stock::text variants_read ( const stock::text& root, const char* name );

	const animation::machine* variants_kept ( const char* path );

	void machines_share_states_and_swap_clips ( check& report );

	void layers_are_taken_from_another_machine ( check& report );

	void shared_machines_follow_their_source ( check& report );

	void shared_machines_refuse_what_cannot_be ( check& report );

	void swapped_clips_are_written_and_undone ( check& report );

	void variants_tests ( suite& into );

}