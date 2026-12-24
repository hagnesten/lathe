#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "workshop/shell/shell.h"

#define PROFILER_TESTS_SYSTEMS 100
#define PROFILER_TESTS_TICKS 41

namespace tests {

	const gui::node* profiler_viewport ( const workshop::shell& made, gui::viewport_draw draw );

	const gui::node* profiler_node ( const workshop::shell& made, gui::node_kind kind, const char* words, float top, float bottom );

	void profiler_press ( workshop::shell& made, const gui::node* target );

	void profiler_shell_start ( workshop::shell& made, workshop::action_registry& registry, workshop::action_context& at, fonts::face& font, stock::list < uint8_t >& bytes );

	void profiler_view_records_picks_zooms_and_sorts ( check& report );

	void profiler_actions_are_menus_finder_entries_and_tools ( check& report );

	void profiler_words_sit_in_the_middle_of_rows ( check& report );

	void profiler_recording_stays_within_budget ( check& report );

	void profiler_view_tests ( suite& into );

}