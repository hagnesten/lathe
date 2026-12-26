#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gui/nodes/nodes.h"
#include "gui/languages/phrases/phrases.h"
#include "workshop/actions/actions.h"
#include "workshop/ahead/ahead.h"
#include "workshop/latching/latching.h"
#include "workshop/calling/calling.h"
#include "workshop/hiding/hiding.h"
#include "workshop/shelving/shelving.h"
#include "workshop/bookmarking/bookmarking.h"
#include "workshop/patterning/patterning.h"
#include "workshop/presetting/presetting.h"
#include "workshop/tutoring/tutoring.h"
#include "workshop/turning/turning.h"
#include "workshop/cels/cels.h"
#include "workshop/dicing/dicing.h"
#include "workshop/charts/charts.h"
#include "workshop/lampwork/lampwork.h"
#include "workshop/previewing/previewing.h"
#include "workshop/keyframes/keyframes.h"
#include "play/session/session.h"
#include "workshop/networking/networking.h"
#include "workshop/gauging/gauging.h"
#include "workshop/chopping/chopping.h"
#include "workshop/stepping/stepping.h"
#include "workshop/sharing/session/session.h"
#include "workshop/assisting/assisting.h"
#include "code/live/screen/screen.h"
#include "code/reflect/problems/problems.h"
#include "code/build/checking/checking.h"
#include "workshop/hub/hub.h"
#include "workshop/stowing/stowing.h"
#include "workshop/docking/docking.h"
#include "workshop/shipping/shipping.h"
#include "workshop/weighing/weighing.h"
#include "workshop/listing/listing.h"
#include "workshop/browsing/browsing.h"
#include "workshop/filing/filing.h"
#include "workshop/finding/finding.h"
#include "workshop/writing/writing.h"
#include "workshop/coloring/coloring.h"
#include "workshop/suggesting/suggesting.h"
#include "workshop/pacing/pacing.h"
#include "workshop/handsets/handsets.h"
#include "workshop/stilling/stilling.h"
#include "workshop/parcels/parcels.h"
#include "workshop/profiling/profiling.h"
#include "play/delays/delays.h"
#include "workshop/machining/machining.h"
#include "workshop/wiring/wiring.h"
#include "workshop/roving/roving.h"
#include "workshop/orbits/orbits.h"
#include "workshop/rehearsing/rehearsing.h"
#include "workshop/grips/grips.h"
#include "workshop/bindings/bindings.h"
#include "workshop/sensing/sensing.h"
#include "workshop/mixing/mixing.h"
#include "workshop/toning/toning.h"
#include "workshop/translating/translating.h"
#include "workshop/cutting/cutting.h"
#include "workshop/looking/looking.h"
#include "workshop/trying/trying.h"
#include "workshop/surfacing/surfacing.h"
#include "workshop/planting/planting.h"
#include "workshop/graphing/graphing.h"
#include "workshop/referencing/referencing.h"
#include "workshop/versioning/versioning.h"
#include "workshop/recovering/recovering.h"
#include "workshop/picking/picking.h"
#include "workshop/ramping/ramping.h"
#include "workshop/bending/bending.h"
#include "workshop/labeling/labeling.h"
#include "content/cooking/noting/noting.h"
#include "content/intake/intake.h"
#include "content/teaching/teaching.h"
#include "workshop/rows/rows.h"
#include "workshop/singles/singles.h"
#include "workshop/tuning/tuning.h"
#include "os/files/watching/watching.h"
#include "os/window/monitor_hdr/monitor_hdr.h"
#include "world/ordering/ordering.h"

#define SHELL_BAR_HEIGHT 36.0f
#define SHELL_MENU_HEIGHT 28.0f
#define SHELL_TOOLS_HEIGHT 36.0f
#define SHELL_TOOL_GAP 2.0f
#define SHELL_TOOL_SIDE 28.0f
#define SHELL_STATUS_HEIGHT 24.0f
#define SHELL_STATUS_PADDING 0.0f
#define SHELL_STATUS_RULE 14.0f
#define SHELL_LOGO 18.0f
#define SHELL_MENU_MOST 24
#define SHELL_TIMELINE_WIDTH 320.0f
#define SHELL_MARK_LEAST 2.0f
#define SHELL_LOG_MOST 500
#define SHELL_DRAG_START 6.0f
#define SHELL_WINDOW_APART 65536.0f
#define SHELL_WINDOW_WIDTH 720.0f
#define SHELL_WINDOW_HEIGHT 560.0f
#define SHELL_GHOST_OFFSET 14.0f
#define SHELL_CURSOR_ARROW 0
#define SHELL_CURSOR_ACROSS 1
#define SHELL_CURSOR_DOWN 2
#define SHELL_CURSOR_TEXT 3
#define SHELL_CURSOR_MOVE 4
#define SHELL_CURSOR_HAND 5
#define SHELL_CURSOR_SLANT_DOWN 6
#define SHELL_CURSOR_SLANT_UP 7
#define SHELL_CURSOR_AIM 8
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
#define SHELL_NEVER -1000000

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

	struct shell_window {

		uint32_t key = 0;
		int32_t node = 0;
		int32_t desktop_x = 0;
		int32_t desktop_y = 0;
		float x = 0.0f;
		float width = 0.0f;
		float height = 0.0f;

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

	struct item_drag {

		stock::text key;
		int32_t from = -1;
		float from_x = 0.0f;
		float from_y = 0.0f;
		bool moving = false;

	};

	struct item_place {

		stock::text key;
		int32_t slot = 0;
		int32_t node = 0;
		dock_box box;
		float top = 0.0f;
		float bottom = 0.0f;

	};

	struct list_page {

		stock::text key;
		int32_t first = 0;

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
		stock::text group;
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

		int32_t axis = 0;
		int32_t cursor = 0;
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

	struct contour_drag {

		uint64_t id = 0;
		int32_t index = -1;
		bool between = false;
		bool moved = false;
		float from_x = 0.0f;
		float from_y = 0.0f;

	};

	struct scene_band {

		bool active = false;
		bool adding = false;
		float from_x = 0.0f;
		float from_y = 0.0f;
		float to_x = 0.0f;
		float to_y = 0.0f;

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

	struct scene_view {

		scene_camera camera;
		scene_orbit orbit;
		bool space = false;
		bool chosen = false;
		scene_band band;
		scene_drag drag;
		uint64_t hover = 0;
		contour_drag contour;
		space_drag lifting;
		handle_drag handling;
		handle_part hot = handle_part::NONE;
		bool over = false;
		bool cornering = false;
		measure_state measure;
		double corner [ 3 ] = { 0.0, 0.0, 0.0 };
		grip_drag gripping;
		int32_t grip_hot = -1;
		bool panning = false;
		float pan_x = 0.0f;
		float pan_y = 0.0f;
		bool orbiting = false;
		float orbit_x = 0.0f;
		float orbit_y = 0.0f;
		bool flying = false;
		double flew_at = 0.0;
		tile_brush brush;
		weight_brush weights;
		mold_brush molds;
		grain_brush grains;
		cell_brush cells;

	};

	struct content_view {
		stock::text folder;
		stock::text listed;
		stock::text picked;
		stock::list < listing_entry > entries;
		int32_t read_at = SHELL_NEVER;
		stock::list < folder_row > tree;
		stock::list < stock::text > opened;
		stock::text opened_to;
		stock::text tree_root;
		int32_t tree_at = SHELL_NEVER;
		stock::text search;
		stock::list < listing_entry > everything;
		stock::text everything_root;
		int32_t everything_at = SHELL_NEVER;
		stock::list < file_labels > labels;
		stock::list < saved_search > saved;
		int32_t labels_at = SHELL_NEVER;
		stock::text log_last;
		stock::group < stock::text > unused;
		stock::table < stock::text, stock::list < content::asset_setting > > notes;
		file_menu files;
		int32_t over_at = SHELL_NEVER;
		int32_t tile_size = BROWSING_TILES_USUAL;

	};

	struct code_menu {

		bool open = false;
		bool shown = false;
		float x = 0.0f;
		float y = 0.0f;

	};

	struct code_stop {

		stock::text path;
		text_spot at;

	};

	struct code_view {

		code_menu menu;
		stock::list < code_stop > trail;
		bool pointed = false;
		int32_t asked = -1;
		stock::list < text_document > docs;
		int32_t active = -1;
		uint64_t editor = 0;
		float box [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		bool selecting = false;
		bool reveal = false;
		int32_t hovered_problem = -1;
		stock::list < stock::text > wanted;
		stock::list < int32_t > wanted_line;
		bool save_wanted = false;
		bool finding = false;
		bool find_focus = false;
		stock::text find;
		stock::list < code_line > colors;
		int32_t colors_doc = -1;
		int32_t colors_version = -1;
		suggestion_index index;
		bool indexed = false;
		bool building = false;
		stock::list < suggestion > suggested;
		suggestion_ask ask;
		int32_t pick = 0;
		bool suggesting = false;
		int32_t popup_first = 0;
		stock::text seen_path;
		int32_t seen_version = -1;
		int64_t changed_at = 0;
		code::check_job check;
		code::build_request check_asked;
		stock::text check_clang;
		stock::text check_path;
		int32_t check_version = -1;

	};

	struct scene_menu {

		bool open = false;
		bool shown = false;
		float x = 0.0f;
		float y = 0.0f;
		uint32_t scene = 0;

	};

	struct hierarchy_view {

		stock::text search;
		stock::list < uint64_t > folded;
		stock::list < uint32_t > scenes_folded;
		scene_menu scenes;
		stock::list < stock::text > columns;
		uint64_t renaming = 0;
		bool rename_focus = false;
		row_drag dragging;

	};

	struct adding_hit {

		stock::text type;
		stock::text words;
		int32_t rank = 0;
		int32_t near = 0;

	};

	struct adding_mark {

		const char* part = nullptr;
		gui::glyph shape = gui::glyph::BOX;

	};

	struct adding_view {

		bool open = false;
		bool steered = false;
		bool placed = false;
		bool above = false;
		int32_t at = 0;
		int64_t seen = -1;
		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;
		stock::text query;
		stock::text best;

	};

	struct tabbing_view {

		bool open = false;
		bool shown = false;
		bool listing = false;
		bool was_middle = false;
		int32_t view = DOCK_NONE;
		int32_t group = DOCK_NONE;
		int32_t closing = DOCK_NONE;
		float x = 0.0f;
		float y = 0.0f;

	};

	struct finder_view {

		bool open = false;
		bool shown = false;
		find_target target;
		stock::text typed;
		stock::list < stock::text > files;
		stock::text root;
		stock::text start;

	};

	struct new_scene_view {

		bool asked = false;
		bool shown = false;
		int32_t chosen = 0;
		stock::text name;

	};

	struct errors_view {

		code::problems problems;
		code::problems built;
		int32_t picked = -1;
		stock::text search;

	};

	struct log_view {

		stock::text search;
		bool hidden [ TELLING_LEVELS ] = { false, false, false, false };
		int32_t side = 0;
		int64_t picked = 0;
		bool pausing = false;

	};

	struct references_view {

		stock::text name;
		stock::list < reference_hit > hits;
		stock::list < stock::text > colored;
		stock::list < code_line > colors;
		int32_t picked = -1;

	};

	struct leaving_view {

		int32_t what = SHELL_LEAVE_NONE;
		int32_t file = -1;
		stock::text project;
		stock::text problem;
		bool saving = false;

	};

	struct recovery_state {

		stock::text folder;
		stock::list < recovered_file > files;
		int64_t saved_at = 0;
		int64_t mark = -1;

	};

	struct order_sheet {

		world::schedule known;
		stock::list < world::order_row > rows [ SCHEDULE_PHASES ];
		stock::list < stock::text > after [ SCHEDULE_PHASES ];
		stock::list < stock::text > types;
		stock::list < uint8_t > shut;
		stock::text search;
		stock::text picked;
		uint32_t folded = 0;
		int64_t read = 0;
		bool played = false;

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
		float game_fit [ 4 ] = { };
		float game_scale = 1.0f;
		play::delay_watch presses;
		scene_view scene;
		animation_state animation;
		machine_sheet machine;
		wiring_sheet wiring;
		roving_sheet roving;
		stock::list < uint64_t > shaped;
		stock::text stance;
		surfacing_sheet surfacing;
		planting_sheet planting;
		graphing_sheet graphing;
		mixing_sheet mixing;
		bindings_sheet bindings;
		sensing_sheet sensing;
		turning_state turning;
		cels_view cels;
		cels_seen celled;
		dicing_view dicing;
		lamp_check lampwork;
		previewing_state previewing;
		shelving_state shelving;
		presetting_state presets;
		pattern_shown pattern;
		changes_state changes;
		stock::text state_typed;
		stock::text table_type;
		rows_sheet table_file;
		language_sheet languages;
		stock::text single_wanted;
		ship_report shipped;
		weighed_state weighed;
		stock::text ship_folder;
		stock::text ship_since;
		ship_browse ship_browse_asked = ship_browse::NONE;
		stock::text ship_part;
		content_view content;
		parcel_clash parcel;
		stock::table < stock::text, content::vault_state > vault_states;
		stock::text vault_told;
		tuning_state tuning;
		stock::list < stock::text > defaults_changed;
		stock::list < content::taught_reader > taught;
		stock::list < stock::text > taught_changed;
		int32_t taught_at = 0;
		bool import_asked = false;
		bool export_asked = false;
		bool script_asked = false;
		bool scrubbing = false;
		color_picking picking;
		ramp_editing ramping;
		curve_editing bending;
		stock::list < stock::text > folded_sections;
		stock::list < stock::text > opened_lists;
		stock::list < list_page > list_pages;
		stock::list < item_place > items;
		stock::list < item_place > items_building;
		item_drag item_dragging;
		hierarchy_view hierarchy;
		context_menu context;
		file_carry carrying;
		finder_view finder;
		code_look code_paint;
		gui::theme_paint editor_paint;
		gui::theme_paint editor_painted;
		gui::phrase_book phrases;
		stock::list < gui::language_table > editor_languages;
		bool editor_languages_seen = false;
		adding_view adding;
		tabbing_view tabbing;
		new_scene_view new_scene;
		stock::text settings_browse;
		int32_t history_seen = -1;
		errors_view errors;
		log_view logbook;
		stock::list < stock::text > output_build;
		stock::list < stock::text > output_checks;
		stock::list < stock::text > output_flawed;
		stock::list < content::check_finding > output_found;
		references_view references;
		code_view code;
		leaving_view leaving;
		recovery_state recovery;

	};

	struct shell;

	struct wheel_view {

		float color [ 3 ] = { };
		float usual = 0.0f;
		float edge [ 4 ] = { };
		float ground [ 4 ] = { };

	};

	struct grade_wheels {

		bool open = false;
		int32_t active = 0;
		wheel_view views [ 3 ];

	};

	struct white_aim {

		uint64_t id = 0;
		float x = 0.0f;
		float y = 0.0f;
		float light [ 3 ] = { };
		bool pressed = false;
		bool found = false;
		bool missed = false;

	};

	struct game_tile {

		shell* made = nullptr;
		match::joined* guest = nullptr;

	};

	struct scan_seen {

		stock::name file;
		stock::vector3 low;
		stock::vector3 high;
		int64_t count = 0;

	};

	struct shell : shell_project {

		const action_registry* registry = nullptr;
		action_context* at = nullptr;
		films::making_job films;
		charts_run charts;
		single_sheet single;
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
		tools::budget_watch budgeting;
		bool was_playing = false;
		network_play network;
		gauging_state gauging;
		chopping_sheet chopping;
		stepping_sheet stepping;
		share_session sharing;
		stock::text sharing_name;
		stock::text sharing_typed;
		int64_t sharing_seen = 0;
		assistant_session assistant;
		stock::text assistant_typed;
		int64_t assistant_seen = 0;
		game_tile tiles [ PROJECT_PLAYERS_MOST ];
		white_aim whitening;
		grade_wheels wheels;
		code::live_screen screen;
		graphics::scene_keep space_kept;
		rehearsal rehearsals [ REHEARSALS ];
		handle_choice handles;
		latch_shelf latches;
		stock::list < scan_seen > scans;
		dock_layout layout;
		dock_past layout_past;
		dock_drag dragging;
		stock::list < shell_window > windows;
		bool windows_apart = true;
		int32_t desktop_x = 0;
		int32_t desktop_y = 0;
		stock::list < dock_place > places;
		stock::list < dock_place > building;
		int32_t marked = DOCK_NONE;
		int32_t cursor = SHELL_CURSOR_ARROW;
		int32_t menu = SHELL_MENU_NONE;
		int32_t menu_before = SHELL_MENU_NONE;
		uint64_t menu_title = 0;
		int32_t menu_shown = SHELL_MENU_NONE;
		stock::text menu_path;
		float menu_pointer = 0.0f;
		bool menu_toward = false;
		stock::text console_wants;
		stock::text console_typed;
		stock::list < stock::text > console_past;
		int32_t console_back = 0;
		stock::list < row_place > rows;
		stock::list < row_place > rows_building;
		int32_t rows_panel = -1;
		dock_box rows_box;
		drop_area scene_drop;
		drop_area tree_drop;
		drop_area viewer_drop;
		stock::list < float > tab_needs;
		stock::list < int64_t > tab_views;
		stock::list < uint8_t > tab_compact;
		bool audit = false;
		stock::list < stock::text > workspace_names;
		stock::text shortcuts_search;
		stock::text shortcuts_keys;
		stock::list < stock::text > shortcuts_folded;
		stock::text shortcut_picked;
		int32_t workspace_read_at = SHELL_NEVER;
		stock::list < stock::text > log;
		int32_t log_seen = 0;
		bool errors_hidden [ SHELL_PROBLEM_LEVELS ] = { false, false, false };
		order_sheet order;
		ahead_sheet ahead;
		stock::list < stock::text > output_imports;
		stock::list < stock::text > output_files;
		stock::list < content::noted_file > output_notes;
		int64_t output_noted = 0;
		int32_t output_counts [ 4 ] = { };
		int32_t output_source = 0;
		int32_t output_seen = -1;
		int32_t settings_page = 0;
		stock::text settings_row;
		float settings_room = 0.0f;
		tutoring_state tutoring;
		bool check_off = false;
		int32_t code_editor = 0;
		bool hub = false;
		stock::list < hub_entry > hub_entries;
		stock::text hub_choice;
		stock::text hub_folder;
		stock::text hub_name;
		stock::text hub_search;
		stock::text hub_recent;
		int64_t hub_offset = 0;
		int32_t hub_kit = 0;
		stock::list < stowed_starter > hub_starters;
		bool project_asked = false;
		bool start_wanted = false;
		stock::text player_wanted;
		const fonts::face* code_font = nullptr;
		stock::text code_clip;
		bool window_closing = false;
		bool stats_shown = false;
		int32_t frame_cap = 0;
		int32_t game_shape = 0;
		handset_state handset;
		still_session still;
		stock::list < stock::text > later;
		int32_t scene_part = 0;
		int32_t hdr_range = 0;
		int32_t hdr_shown = 0;
		bool hdr_known = false;
		os::monitor_hdr hdr_facts;
		profiling_state profiling;
		toning_sheet toning;
		cutting_sheet cutting;
		looking_sheet looking;
		looking_cinema cinema;
		trying_state trying;
		content::intake intake;
		content::check_run checks;
		code::analysis_run analysis;
		content::vault_run vault;

	};

	play::play_state& shell_steered ( shell& made );

	void shell_online_asked ( void* given, const lathe::online_request& request );

	void shell_start ( shell& made, document* doc, const action_registry& registry, action_context& at, const fonts::face* font, bool dark );

	void shell_sharing ( shell& made );

	void shell_frame ( shell& made, float width, float height, const gui::pointer_state& pointer );

	int32_t shell_dock ( shell& made, int32_t part, int32_t depth );

	int32_t shell_group ( shell& made, int32_t group );

	void shell_tabs_fit ( shell& made, int32_t group, int32_t strip, const stock::list < int32_t >& tabs, const stock::list < int32_t >& views, int32_t shown );

	bool shell_drop_fine ( const shell& made, int32_t group, dock_side side );

	void shell_view ( shell& made, int32_t view );

	void shell_drag ( shell& made );

	void shell_detach ( shell& made, int32_t view, float x, float y );

	void shell_windows ( shell& made );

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

	gui::glyph shell_action_glyph ( const action_definition& one, const stock::text& choice );

	void shell_menu_titles ( shell& made );

	void shell_menu_drop ( shell& made );

	bool shell_menu_below ( const menu_entry& one, const stock::text& path, stock::text& child );

	stock::text shell_menu_inside ( const stock::text& path, const stock::text& child );

	int32_t shell_menu_level ( shell& made, const stock::list < menu_entry >& entries, const stock::text& path, float left, float x, float top );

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

	void shell_patterns ( shell& made );

	action_result shell_act ( shell& made, const char* line );

	void shell_act ( shell& made, const action_line& line );

	void shell_act_later ( shell& made );

	void shell_dropped ( shell& made, const stock::list < stock::text >& files );

	bool shell_taught_waits ( const shell& made );

	void shell_taught_changed ( shell& made, stock::list < stock::text >& reload );

	void shell_defaults_changed ( shell& made, stock::list < stock::text >& reload );

	void shell_assets ( shell& made );

	void shell_intake ( shell& made );

	void shell_checked ( shell& made );

	void shell_analyzed ( shell& made );

	void shell_vault_start ( shell& made );

	void shell_vault ( shell& made );

	void shell_films ( shell& made );

	void shell_charts ( shell& made );

	void shell_brought ( shell& made );

	void shell_files_changed ( shell& made, const stock::text& root, const stock::list < os::watch_event >& changes, stock::list < stock::text >& reload );

	world::world* shell_world ( const shell& made );

	void shell_play ( shell& made, bool on );

	void shell_players ( shell& made, const project& game );

	bool shell_hears ( shell& made );

	bool shell_looks ( shell& made );

	void shell_play_ticks ( shell& made, int32_t ticks );

	bool shell_pauses ( shell& made, int64_t wrong );

	void shell_budgets ( shell& made );

	void shell_marks_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void shell_presses ( shell& made, int64_t until, int64_t began );

	bool shell_profile_frame ( shell& made, int64_t draws, int64_t triangles, uint64_t gpu_frame );

	void shell_capture ( shell& made, bool on );

	bool shell_shortcut ( shell& made, const char* chord );

	void shell_say ( shell& made, const char* words );

	stock::text shell_sentence ( const stock::text& words );

}