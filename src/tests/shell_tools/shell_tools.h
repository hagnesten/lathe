#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "workshop/shell/shell.h"

namespace tests {

	struct shell_bench : journal_bench {

		workshop::action_registry registry;
		workshop::action_context at;
		workshop::shell made;
		stock::list < uint8_t > bytes;
		fonts::face font;

	};

	void shell_bench_start ( shell_bench& bench );

	void shell_bench_open ( shell_bench& bench );

	const gui::node* shell_node ( const workshop::shell& made, gui::node_kind kind, const char* words );

	bool shell_take ( check& report, const gui::node* found, const char* words, gui::node& out );

}