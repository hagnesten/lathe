#pragma once

#include "tests/suite/suite.h"
#include "workshop/shell/shell.h"

#define PANES_SETTLE SUITE_PATIENCE
#define PANES_LATE_TRIES 100
#define PANES_CODE_WIDTH 440
#define PANES_CODE_HEIGHT 260

namespace tests {

	bool panes_code_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void panes_settle ( workshop::shell& made );

	bool panes_git ( check& report, workshop::changes_state& state, const char* first, const char* second = nullptr, const char* third = nullptr, const char* fourth = nullptr );

	void referencing_finds_names_outside_comments_and_text ( check& report );

	void versioning_reads_status_and_diffs ( check& report );

	void versioning_runs_git_in_a_repository ( check& report );

	void errors_view_filters_and_opens ( check& report );

	void log_view_filters_and_reads ( check& report );

	void log_view_pauses_on_errors ( check& report );

	void output_view_writes_builds_and_opens_lines ( check& report );

	void references_action_and_view_find_uses ( check& report );

	void code_view_draws_suggestions_and_hints ( check& report );

	void changes_view_stages_and_commits ( check& report );

	void order_view_says_why_systems_wait ( check& report );

	void panes_tests ( suite& into );

}