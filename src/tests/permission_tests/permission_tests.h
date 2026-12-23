#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void members_are_reached_where_they_may_be ( check& report );

	void friends_reach_private_members ( check& report );

	void private_members_are_refused ( check& report );

	void protected_members_need_the_own_class ( check& report );

	void private_functions_are_refused ( check& report );

	void private_types_serve_their_own_class ( check& report );

	void bases_and_members_are_made_as_the_class ( check& report );

	void private_types_are_refused ( check& report );

	void permission_tests ( suite& into );

}