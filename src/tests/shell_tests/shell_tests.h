#pragma once

#include "tests/suite/suite.h"
#include "tests/shell_tools/shell_tools.h"
#include "tests/docking_tests/docking_tests.h"
#include "workshop/shell/shell.h"
#include "world/links/transforms/transforms.h"

namespace tests {

	void shell_frame_at ( workshop::shell& made, const gui::node* target, bool down );

	void shell_lists_and_inspects_the_scene ( check& report );

	void shell_text_shows_the_text_cursor ( check& report );

	void shell_buttons_run_actions ( check& report );

	void shell_plays_a_copy_of_the_scene ( check& report );

	void shell_click ( workshop::shell& made, gui::node_kind kind, const char* words );

	float shell_move_x ( const workshop::shell& made );

	void shell_plays_with_the_keyboard ( check& report );

	void shell_frame_point ( workshop::shell& made, float x, float y, bool down );

	void shell_rewinds_on_the_timeline ( check& report );

	void shell_pointer ( workshop::shell& made, float x, float y, bool down, bool panning, float wheel );

	double shell_y ( const world::world& in, uint64_t id );

	void shell_shortcuts_and_the_console ( check& report );

	void shell_pointer_held ( workshop::shell& made, float x, float y, bool down, bool control );

	void shell_code_tab_edits_code ( check& report );

	void shell_asks_to_save_before_leaving ( check& report );

	void shell_docks_views_by_dragging_tabs ( check& report );

	const gui::node* shell_menu_item ( const workshop::shell& made, const char* words );

	void shell_menus_open_groups_beside_them ( check& report );

	void shell_menus_run_actions ( check& report );

	void shell_ship_view_reports ( check& report );

	void shell_scroll_to ( workshop::shell& made, float x, float y, float bottom );

	const gui::node* shell_field ( const workshop::shell& made, const char* words );

	const gui::node* shell_hinted ( const workshop::shell& made, const char* hint );

	bool shell_same_place ( const world::placed_transform& a, const world::placed_transform& b );

	int32_t shell_rows_shown ( const workshop::shell& made );

	int32_t shell_audit_notes ( workshop::shell& made, float width, float height, stock::writer& said );

	void shell_audits_clean ( check& report );

	void shell_frame_timed ( workshop::shell& made, float x, float y, bool down, double time );

	void shell_bar_tips_and_workspaces ( check& report );

	double shell_x ( const world::world& in, uint64_t id );

	void shell_tests ( suite& into );

}