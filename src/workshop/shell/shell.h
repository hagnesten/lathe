#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gui/nodes/nodes.h"
#include "workshop/actions/actions.h"
#include "workshop/calling/calling.h"
#include "workshop/hiding/hiding.h"
#include "workshop/shelving/shelving.h"
#include "workshop/bookmarking/bookmarking.h"
#include "workshop/presetting/presetting.h"
#include "workshop/tutoring/tutoring.h"
#include "workshop/turning/turning.h"
#include "workshop/previewing/previewing.h"
#include "workshop/keyframes/keyframes.h"
#include "play/session/session.h"
#include "workshop/networking/networking.h"
#include "code/live/screen/screen.h"
#include "code/reflect/problems/problems.h"
#include "code/build/checking/checking.h"
#include "workshop/hub/hub.h"
#include "workshop/docking/docking.h"
#include "workshop/shipping/shipping.h"
#include "workshop/listing/listing.h"
#include "workshop/browsing/browsing.h"
#include "workshop/finding/finding.h"
#include "workshop/writing/writing.h"
#include "workshop/coloring/coloring.h"
#include "workshop/suggesting/suggesting.h"
#include "workshop/pacing/pacing.h"
#include "workshop/profiling/profiling.h"
#include "play/delays/delays.h"
#include "workshop/machining/machining.h"
#include "workshop/mixing/mixing.h"
#include "workshop/referencing/referencing.h"
#include "workshop/versioning/versioning.h"
#include "workshop/recovering/recovering.h"
#include "workshop/picking/picking.h"
#include "workshop/ramping/ramping.h"
#include "workshop/labeling/labeling.h"
#include "content/intake/intake.h"
#include "workshop/tuning/tuning.h"
#include "os/files/watching/watching.h"
#include "os/window/monitor_hdr/monitor_hdr.h"

#define SHELL_BAR_HEIGHT 36.0f
#define SHELL_MENU_HEIGHT 28.0f
#define SHELL_TOOLS_HEIGHT 36.0f
#define SHELL_TOOL_GAP 2.0f
#define SHELL_TOOL_SIDE 28.0f
#define SHELL_STATUS_HEIGHT 24.0f
#define SHELL_STATUS_PADDING 0.0f
#define SHELL_STATUS_RULE 14.0f
#define SHELL_LOGO 18.0f
#define SHELL_TIMELINE_WIDTH 320.0f
#define SHELL_MARK_LEAST 2.0f
#define SHELL_LOG_MOST 500
#define SHELL_DRAG_START 6.0f
#define SHELL_GHOST_OFFSET 14.0f
#define SHELL_CURSOR_ARROW 0
#define SHELL_CURSOR_ACROSS 1
#define SHELL_CURSOR_DOWN 2
#define SHELL_CURSOR_TEXT 3
#define SHELL_CARRY_START 5.0f
#define SHELL_CARRY_OFFSET 14.0f
#define SHELL_CARRY_REACH 10.0
#define SHELL_CARRY_LEVEL 0.0001f
#define SHELL_MENU_NONE -1
#define SHELL_FINDER_WIDTH 640.0f
#define SHELL_WORKSPACES_READ 120
#define SHELL_CAPTION_BUTTON 46.0f
#define SHELL_CAPTION_GLYPH 10.0f
#define SHELL_MIDDLE_LEAST 1.5f
#define SHELL_RECENT_MENU 9
#define SHELL_LEAVE_NONE 0
#define SHELL_LEAVE_FILE 1
#define SHELL_LEAVE_PROJECT 2
#define SHELL_LEAVE_WINDOW 3
#define SHELL_PROBLEM_LEVELS 3
#define SHELL_OUTPUT_MOST 4000

namespace workshop {

	struct dock_drag {

		int32_t view = DOCK_NONE;
		float from_x = 0.0f;
		float from_y = 0.0f;
		bool moving = false;

	};

	struct dock_place {

		int32_t group = DOCK_NONE;
		int32_t node = 0;
		dock_box box;

	};

	struct row_drag {

		uint64_t id = 0;
		float from_x = 0.0f;
		float from_y = 0.0f;
		bool moving = false;

	};

	struct row_place {

		uint64_t id = 0;
		int32_t node = 0;
		dock_box box;

	};

	struct file_carry {

		stock::text path;
		float from_x = 0.0f;
		float from_y = 0.0f;
		bool moving = false;

	};

	struct drop_area {

		bool seen = false;
		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;

	};

	struct context_menu {

		bool open = false;
		float x = 0.0f;
		float y = 0.0f;
		uint64_t id = 0;

	};

	struct menu_entry {

		stock::text words;
		stock::text keys;
		stock::text line;
		stock::text tip;
		bool ready = false;
		bool asks = false;
		gui::glyph shape = gui::glyph::BLANK;

	};

	struct action_mark {

		const char* name = "";
		gui::glyph shape = gui::glyph::BLANK;

	};

	struct scene_camera {

		double x = 0.0;
		double y = 0.0;
		double scale = 48.0;
		bool framed = false;

	};

	struct scene_drag {

		uint64_t id = 0;
		double grab_x = 0.0;
		double grab_y = 0.0;
		float from_x = 0.0f;
		float from_y = 0.0f;
		bool moved = false;
		int32_t mode = 0;
		double from_wx = 0.0;
		double from_wy = 0.0;
		stock::list < uint64_t > others;
		stock::list < double > starts;

	};

	struct scene_band {

		bool active = false;
		bool adding = false;
		float from_x = 0.0f;
		float from_y = 0.0f;
		float to_x = 0.0f;
		float to_y = 0.0f;

	};

	struct scene_orbit {

		double pivot [ 3 ] = { 0.0, 0.0, 0.0 };
		float yaw = 0.6f;
		float pitch = 0.45f;
		float distance = 12.0f;
		bool framed = false;

	};

	struct space_drag {

		uint64_t id = 0;
		double start [ 3 ] = { 0.0, 0.0, 0.0 };
		double local [ 3 ] = { 0.0, 0.0, 0.0 };
		double height = 0.0;
		float from_x = 0.0f;
		float from_y = 0.0f;
		bool moved = false;

	};

	struct shell;

	struct game_tile {

		shell* made = nullptr;
		match::joined* guest = nullptr;

	};

	struct shell_project {

		document* doc = nullptr;
		stock::list < code::module_entry > modules;
		code::module_host* authoring_host = nullptr;
		world::schedule* authoring_plan = nullptr;
		stock::text assets_seen;
		stock::text scene_seen;
		uint64_t selected = 0;
		stock::list < uint64_t > chosen;
		stock::list < play_kept > kept;
		stock::list < play_take > takes;
		hiding_state hiding;
		bookmark_set bookmarks;
		bool captured = false;
		input::device_frame held;
		play::delay_watch presses;
		scene_camera camera;
		scene_orbit orbit;
		bool scene_3d = false;
		bool scene_mode_set = false;
		scene_band band;
		scene_drag drag;
		space_drag lifting;
		handle_drag handling;
		handle_part handle_hot = handle_part::NONE;
		bool was_panning = false;
		float pan_x = 0.0f;
		float pan_y = 0.0f;
		bool was_orbiting = false;
		bool flying = false;
		double flew_at = 0.0;
		float orbit_x = 0.0f;
		float orbit_y = 0.0f;
		tile_brush brush;
		weight_brush weights;
		animation_state animation;
		machine_sheet machine;
		mixing_sheet mixing;
		turning_state turning;
		previewing_state previewing;
		shelving_state shelving;
		presetting_state presets;
		changes_state changes;
		stock::text state_typed;
		stock::text table_type;
		ship_report shipped;
		stock::text ship_folder;
		stock::text ship_since;
		ship_browse ship_browse_asked = ship_browse::NONE;
		stock::text content_folder;
		stock::text content_listed;
		stock::text content_picked;
		stock::list < listing_entry > content_entries;
		int32_t content_read_at = -1000000;
		stock::list < folder_row > content_tree;
		stock::list < stock::text > content_opened;
		stock::text content_opened_to;
		stock::text content_tree_root;
		int32_t content_tree_at = -1000000;
		stock::text content_search;
		stock::list < listing_entry > content_everything;
		stock::text content_everything_root;
		int32_t content_everything_at = -1000000;
		stock::list < file_labels > content_labels;
		stock::list < saved_search > content_saved;
		int32_t content_labels_at = -1000000;
		stock::text content_log_last;
		tuning_state tuning;
		stock::list < stock::text > defaults_changed;
		stock::group < stock::text > content_unused;
		bool import_asked = false;
		bool script_asked = false;
		bool scrubbing = false;
		color_picking picking;
		ramp_editing ramping;
		stock::list < stock::text > folded_sections;
		stock::text hierarchy_search;
		stock::list < uint64_t > folded;
		uint64_t renaming = 0;
		bool rename_focus = false;
		row_drag row_dragging;
		context_menu context;
		file_carry carrying;
		bool finding = false;
		find_target reference;
		bool finder_shown = false;
		stock::text finder_typed;
		stock::list < stock::text > finder_files;
		stock::text finder_root;
		stock::text finder_start;
		bool scene_asked = false;
		bool scene_shown = false;
		int32_t scene_template = 0;
		stock::text scene_name;
		stock::text settings_browse;
		int32_t history_seen = -1;
		code::problems problems;
		code::problems built_problems;
		int32_t problem_picked = -1;
		stock::text errors_search;
		stock::list < stock::text > output_build;
		stock::text references_name;
		stock::list < reference_hit > references;
		int32_t references_picked = -1;
		code::check_job check;
		code::build_request check_asked;
		stock::text check_clang;
		stock::text check_path;
		int32_t check_version = -1;
		stock::list < text_document > code_docs;
		int32_t code_active = -1;
		stock::text code_seen_path;
		int32_t code_seen_version = -1;
		int64_t code_changed_at = 0;
		suggestion_index code_index;
		bool code_indexed = false;
		bool code_building = false;
		stock::list < suggestion > code_suggested;
		suggestion_ask code_ask;
		int32_t code_pick = 0;
		bool code_suggesting = false;
		stock::list < code_line > code_colors;
		int32_t code_colors_doc = -1;
		int32_t code_colors_version = -1;
		bool code_selecting = false;
		bool code_finding = false;
		stock::text code_find;
		stock::list < stock::text > code_wanted;
		stock::list < int32_t > code_wanted_line;
		bool code_save_wanted = false;
		int32_t code_hovered_problem = -1;
		bool code_reveal = false;
		bool code_find_focus = false;
		int32_t code_popup_first = 0;
		int32_t leaving = SHELL_LEAVE_NONE;
		int32_t leaving_file = -1;
		stock::text leaving_project;
		stock::text recover_folder;
		stock::list < recovered_file > recovered;
		int64_t recover_at = 0;
		int64_t recover_mark = -1;

	};

	struct shell : shell_project {

		const action_registry* registry = nullptr;
		action_context* at = nullptr;
		gui::context ui;
		gui::theme look;
		const fonts::face* font = nullptr;
		const fonts::face* icons = nullptr;
		const fonts::face* game_font = nullptr;
		stock::text status;
		bool status_wrong = false;
		bool dark = true;
		int32_t theme_mode = 1;
		bool system_light = false;
		bool own_frame = false;
		bool window_zoomed = false;
		int32_t window_wanted = 0;
		stock::list < int32_t > caption_nodes;
		float zoom = 1.0f;
		float dpi = 1.0f;
		play::play_state play;
		bool was_playing = false;
		network_play network;
		game_tile tiles [ PROJECT_PLAYERS_MOST ];
		code::live_screen screen;
		graphics::scene_keep space_kept;
		handle_choice handles;
		dock_layout layout;
		dock_drag dragging;
		stock::list < dock_place > places;
		stock::list < dock_place > building;
		int32_t marked = DOCK_NONE;
		int32_t cursor = SHELL_CURSOR_ARROW;
		int32_t menu = SHELL_MENU_NONE;
		int32_t menu_before = SHELL_MENU_NONE;
		uint64_t menu_title = 0;
		stock::text console_wants;
		stock::text console_typed;
		stock::list < row_place > rows;
		stock::list < row_place > rows_building;
		int32_t rows_panel = -1;
		dock_box rows_box;
		drop_area scene_drop;
		drop_area tree_drop;
		stock::list < float > tab_needs;
		stock::list < int64_t > tab_views;
		stock::list < uint8_t > tab_compact;
		bool audit = false;
		stock::list < stock::text > workspace_names;
		stock::text shortcuts_search;
		stock::text shortcut_picked;
		int32_t workspace_read_at = -1000000;
		stock::list < stock::text > log;
		int32_t log_seen = 0;
		bool errors_hidden [ SHELL_PROBLEM_LEVELS ] = { false, false, false };
		int32_t output_source = 0;
		int32_t output_seen = -1;
		int32_t settings_page = 0;
		float settings_room = 0.0f;
		tutoring_state tutoring;
		bool check_off = false;
		bool hub = false;
		stock::list < hub_entry > hub_entries;
		stock::text hub_choice;
		stock::text hub_folder;
		stock::text hub_name;
		stock::text hub_search;
		stock::text hub_recent;
		int64_t hub_offset = 0;
		bool project_asked = false;
		bool start_wanted = false;
		const fonts::face* code_font = nullptr;
		stock::text code_clip;
		float code_box [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		uint64_t code_editor = 0;
		bool window_closing = false;
		bool stats_shown = false;
		int32_t frame_cap = 0;
		int32_t game_shape = 0;
		int32_t hdr_range = 0;
		int32_t hdr_shown = 0;
		bool hdr_known = false;
		os::monitor_hdr hdr_facts;
		profiling_state profiling;
		content::intake intake;

	};

	void shell_online_asked ( void* given, const lathe::online_request& request );

	void shell_start ( shell& made, document* doc, const action_registry& registry, action_context& at, const fonts::face* font, bool dark );

	void shell_frame ( shell& made, float width, float height, const gui::pointer_state& pointer );

	int32_t shell_dock ( shell& made, int32_t part, int32_t depth );

	int32_t shell_group ( shell& made, int32_t group );

	void shell_tabs_fit ( shell& made, int32_t group, int32_t strip, const stock::list < int32_t >& tabs, const stock::list < int32_t >& views, int32_t shown );

	bool shell_drop_fine ( const shell& made, int32_t group, dock_side side );

	void shell_view ( shell& made, int32_t view );

	void shell_drag ( shell& made );

	void shell_drop_marks ( shell& made );

	void shell_carry ( shell& made );

	bool shell_carry_drop ( shell& made, float px, float py );

	bool shell_place_at ( const shell& made, float x, float y, dock_place& out );

	void shell_places ( shell& made );

	void shell_show ( shell& made, dock_view view );

	void shell_bar ( shell& made );

	void shell_caption ( shell& made );

	void shell_tools_edit ( shell& made );

	void shell_tools_play ( shell& made );

	void shell_tools_game ( shell& made );

	void shell_theme_apply ( shell& made );

	float shell_scale ( const shell& made );

	bool shell_caption_button ( shell& made, const char* words, const char* action, gui::glyph shape, bool closing );

	bool shell_button ( shell& made, const char* words, const char* action );

	bool shell_tool ( shell& made, const char* words, const char* action, gui::glyph shape, gui::tone ink );

	bool shell_icon_tool ( shell& made, const char* words, const char* action, gui::glyph shape, gui::tone ink, bool ready = true );

	gui::glyph shell_view_glyph ( int32_t view );

	float shell_list_height ( const shell& made, float top, int32_t rows, float padding, bool& scrolls );

	stock::text shell_tip ( const shell& made, const char* action );

	void shell_workspaces ( shell& made );

	void shell_menu_names ( const shell& made, stock::list < stock::text >& out );

	void shell_menu_entries ( const shell& made, const stock::text& top, stock::list < menu_entry >& out );

	gui::glyph shell_action_glyph ( const stock::text& name, const stock::text& choice );

	void shell_menu_titles ( shell& made );

	void shell_menu_drop ( shell& made );

	void shell_menu_pick ( shell& made, const menu_entry& entry );

	void shell_context_menu ( shell& made );

	void shell_finder ( shell& made );

	void shell_finder_pick ( shell& made, const find_hit& hit );

	void shell_reference_pick ( shell& made, const find_hit& hit );

	void shell_row_marks ( shell& made );

	void shell_rows ( shell& made );

	void shell_status ( shell& made );

	void shell_text_cursor ( shell& made );

	bool shell_leave_project ( shell& made );

	void shell_built ( shell& made, const code::problems& report );

	bool shell_unsaved ( const shell& made, int32_t only );

	bool shell_ask_leave ( shell& made, int32_t what, int32_t file, const stock::text& project );

	void shell_leave_answer ( shell& made, bool save, bool go );

	void shell_status_part ( shell& made, const char* key, const char* words, gui::glyph shape );

	void shell_act ( shell& made, const char* line );

	void shell_act ( shell& made, const action_line& line );

	void shell_dropped ( shell& made, const stock::list < stock::text >& files );

	void shell_defaults_changed ( shell& made, stock::list < stock::text >& reload );

	void shell_assets ( shell& made );

	void shell_intake ( shell& made );

	void shell_brought ( shell& made );

	void shell_files_changed ( shell& made, const stock::text& root, const stock::list < os::watch_event >& changes, stock::list < stock::text >& reload );

	const world::world* shell_world ( const shell& made );

	void shell_play ( shell& made, bool on );

	void shell_players ( shell& made, const project& game );

	void shell_play_ticks ( shell& made, int32_t ticks );

	void shell_marks_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void shell_presses ( shell& made, int64_t until, int64_t began );

	bool shell_profile_frame ( shell& made, int64_t draws, int64_t triangles, uint64_t gpu_frame );

	void shell_capture ( shell& made, bool on );

	bool shell_shortcut ( shell& made, const char* chord );

	void shell_say ( shell& made, const char* words );

}