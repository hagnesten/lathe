#pragma once

#include "tests/suite/suite.h"
#include "content/importing/importing.h"

#define RULING_TESTS_DAMAGE 3000

namespace tests {

	const content::import_result* ruling_brought ( const stock::list < content::import_result >& done, const char* name );

	void rules_match_names_and_rename ( check& report );

	void rules_are_kept_in_a_file ( check& report );

	void rules_act_on_files_brought_in ( check& report );

	void rules_give_settings_by_name ( check& report );

	void rules_change_with_undo_and_show ( check& report );

	void ruling_tests ( suite& into );

}