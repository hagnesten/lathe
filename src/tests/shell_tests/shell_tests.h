#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/docking_tests/docking_tests.h"
#include "workshop/shell/shell.h"
#include "world/links/transforms/transforms.h"

namespace tests {

	const gui::node* shell_node ( const workshop::shell& made, gui::node_kind kind, const char* words );

	void shell_frame_at ( workshop::shell& made, const gui::node* target, bool down );

	void shell_lists_and_inspects_the_scene ( check& report );

	void shell_text_shows_the_text_cursor ( check& report );

	void shell_buttons_run_actions ( check& report );

	void shell_inspector_edits_values ( check& report );

	void shell_plays_a_copy_of_the_scene ( check& report );

	void shell_click ( workshop::shell& made, gui::node_kind kind, const char* words );

	void shell_inspector_adds_and_removes ( check& report );

	float shell_move_x ( const workshop::shell& made );

	void shell_plays_with_the_keyboard ( check& report );

	void shell_frame_point ( workshop::shell& made, float x, float y, bool down );

	void shell_rewinds_on_the_timeline ( check& report );

	void shell_pointer ( workshop::shell& made, float x, float y, bool down, bool panning, float wheel );

	double shell_y ( const world::world& in, uint64_t id );

	void shell_scene_view_selects_and_moves ( check& report );

	void shell_shortcuts_and_the_console ( check& report );

	void shell_pointer_held ( workshop::shell& made, float x, float y, bool down, bool control );

	void shell_scene_view_turns_and_sizes ( check& report );

	void shell_scene_view_picks_what_it_draws ( check& report );

	void shell_scene_view_grid_ends_far_out ( check& report );

	void shell_code_tab_edits_code ( check& report );

	void shell_start_page_opens_and_makes_projects ( check& report );

	void shell_start_page_makes_a_project_on_enter ( check& report );

	void shell_start_page_groups_searches_and_pins ( check& report );

	void shell_file_menu_opens_projects ( check& report );

	void shell_asks_to_save_before_leaving ( check& report );

	void shell_docks_views_by_dragging_tabs ( check& report );

	const gui::node* shell_menu_item ( const workshop::shell& made, const char* words );

	void shell_menus_run_actions ( check& report );

	void shell_ship_view_reports ( check& report );

	const gui::node* shell_field ( const workshop::shell& made, const char* words );

	const gui::node* shell_hinted ( const workshop::shell& made, const char* hint );

	void shell_inspector_checks_and_scrubs ( check& report );

	void shell_inspector_keeps_typed_numbers_exact ( check& report );

	void shell_inspector_adds_components_by_their_shown_names ( check& report );

	void shell_inspector_takes_text_without_quotes ( check& report );

	bool shell_same_place ( const world::placed_transform& a, const world::placed_transform& b );

	void shell_moving_under_a_parent_keeps_the_place ( check& report );

	void shell_inspector_ends_a_drag_whose_field_goes_away ( check& report );

	int32_t shell_rows_shown ( const workshop::shell& made );

	void shell_hierarchy_searches_renames_and_drags ( check& report );

	void shell_hierarchy_reorders_children_at_row_edges ( check& report );

	int32_t shell_audit_notes ( workshop::shell& made, float width, float height, stock::writer& said );

	void shell_audits_clean ( check& report );

	void shell_frame_timed ( workshop::shell& made, float x, float y, bool down, double time );

	void shell_bar_tips_and_workspaces ( check& report );

	double shell_x ( const world::world& in, uint64_t id );

	void shell_tests ( suite& into );

}