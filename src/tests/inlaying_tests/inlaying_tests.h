#pragma once

#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "tests/suite/suite.h"

#define INLAYING_WAIT 60000000000ll

namespace tests {

	bool inlaying_module ( check& report, const char* name, const char* code, stock::text& root, stock::text& library );

	void inlaying_puts_code_into_the_program ( check& report );

	void inlaying_moves_every_address ( check& report );

	void inlaying_says_what_it_cannot_join ( check& report );

	void inlaying_survives_damage ( check& report );

	void inlaying_replaces_an_older_ship ( check& report );

	void inlaying_tests ( suite& into );

}