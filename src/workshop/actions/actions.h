#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "stock/formats/json/json.h"
#include "workshop/journal/journal.h"
#include "workshop/project/project.h"
#include "play/session/session.h"
#include "workshop/docking/docking.h"
#include "workshop/retracing/retracing.h"
#include "workshop/handling/handling.h"
#include "workshop/brushes/brushes.h"
#include "workshop/versioning/versioning.h"
#include "workshop/referencing/referencing.h"
#include "workshop/targeting/targeting.h"
#include "workshop/keeping/keeping.h"
#include "workshop/takes/takes.h"
#include "world/links/transforms/transforms.h"
#include "code/build/analyzing/analyzing.h"
#include "content/checking/checking.h"
#include "content/intake/intake.h"
#include "content/vaulting/vaulting.h"
#include "gui/nodes/nodes.h"
#include "gui/style/style.h"
#include "films/making/making.h"

#define ACTION_NEEDS_DOCUMENT 0x01u
#define ACTION_NEEDS_SELECTION 0x02u
#define ACTION_NEEDS_STOPPED 0x04u
#define ACTION_NEEDS_PROJECT 0x08u
#define ACTION_NEEDS_PLAYING 0x10u
#define ACTION_NEEDS_PLAY_WORLD 0x20u
#define ACTION_NEEDS_WINDOW 0x40u
#define ACTION_TOOL_PREFIX "lathe_"
#define ACTION_FOUND_MOST 32
#define ACTION_ARGUMENTS_MOST 16
#define ACTIONS_LEVEL 1.0e-6f

namespace workshop {

	struct ship_report;

	struct still_session;

	struct animation_state;

	struct profiling_state;

	struct machine_sheet;

	struct wiring_sheet;

	struct roving_sheet;
	struct deciding_sheet;
	struct enacting_sheet;
	struct paging_sheet;
	struct proving_sheet;

	struct audit_sheet;

	struct directing_sheet;

	struct rehearsal;

	struct mixing_sheet;

	struct toning_sheet;

	struct cutting_sheet;

	struct looking_sheet;

	struct charts_run;

	struct trying_state;

	struct surfacing_sheet;

	struct planting_sheet;

	struct graphing_sheet;

	struct parcel_clash;

	struct rows_sheet;

	struct network_play;
	struct gauging_state;

	struct chopping_sheet;

	struct stepping_sheet;

	struct share_session;

	struct assistant_session;

	struct action_registry;

	typedef bool ( *scene_opener ) ( void* given, const char* path, stock::text& why );

	typedef bool ( *code_builder ) ( void* given, bool fresh, stock::text& why );

	struct hiding_state;

	struct recall_state;

	struct aim_state;

	struct pane_state;

	struct lead_state;

	struct pin_state;

	struct tool_bar;

	struct measure_state;

	struct shelving_state;

	struct scene_camera;

	struct scene_orbit;

	struct bookmark_set;

	struct presetting_state;

	struct tutoring_state;

	struct turning_state;

	struct previewing_state;

	struct handset_state;

	enum class argument_kind : uint8_t {

		TEXT,
		NUMBER,
		WHOLE,
		TRUTH,
		ENTITY,
		CHOICE

	};

	struct action_argument {

		stock::text name;
		argument_kind kind = argument_kind::TEXT;
		stock::text tip;
		stock::text fallback;
		bool required = false;
		double least = -1.0e300;
		double most = 1.0e300;
		bool listed = false;
		stock::list < stock::text > choices;

	};

	struct action_values {

		stock::list < stock::text > names;
		stock::list < stock::text > values;
		stock::list < stock::text > left_out;

		const char* get ( const char* name ) const;

		bool has ( const char* name ) const;

	};

	struct testing_state;

	struct action_context {

		document* doc = nullptr;
		stock::list < uint64_t > selection;
		bool playing = false;
		bool sees_pictures = false;
		stock::text actor;
		const stock::text* person = nullptr;
		project* game = nullptr;
		play::play_state* play = nullptr;
		const stock::list < code::module_entry >* modules = nullptr;
		dock_layout* layout = nullptr;
		dock_past* layout_past = nullptr;
		float* zoom = nullptr;
		handle_choice* handles = nullptr;
		recall_state* recall = nullptr;
		aim_state* aims = nullptr;
		pane_state* panes = nullptr;
		lead_state* leads = nullptr;
		pin_state* pins = nullptr;
		tool_bar* bar = nullptr;
		stock::text bars;
		tile_brush* brush = nullptr;
		weight_brush* weights = nullptr;
		mold_brush* molds = nullptr;
		web_brush* webs = nullptr;
		grain_brush* grains = nullptr;
		cell_brush* cells = nullptr;
		ground_brush* grounds = nullptr;
		animation_state* animation = nullptr;
		profiling_state* profiling = nullptr;
		machine_sheet* machine = nullptr;
		wiring_sheet* wiring = nullptr;
		roving_sheet* roving = nullptr;
		deciding_sheet* deciding = nullptr;
		enacting_sheet* enacting = nullptr;
		paging_sheet* paging = nullptr;
		proving_sheet* proving = nullptr;
		audit_sheet* auditing = nullptr;
		directing_sheet* directing = nullptr;
		rehearsal* rehearsals = nullptr;
		mixing_sheet* mixing = nullptr;
		toning_sheet* toning = nullptr;
		cutting_sheet* cutting = nullptr;
		looking_sheet* looking = nullptr;
		trying_state* trying = nullptr;
		surfacing_sheet* surfacing = nullptr;
		planting_sheet* planting = nullptr;
		graphing_sheet* graphing = nullptr;
		rows_sheet* rows = nullptr;
		stock::text* single = nullptr;
		network_play* network = nullptr;
		gauging_state* gauging = nullptr;
		chopping_sheet* chopping = nullptr;
		stepping_sheet* stepping = nullptr;
		share_session* sharing = nullptr;
		assistant_session* assistant = nullptr;
		int32_t* window_wanted = nullptr;
		int32_t* theme = nullptr;
		stock::list < stock::text >* folded = nullptr;
		stock::list < stock::text >* columns = nullptr;
		stock::list < stock::text >* code_file = nullptr;
		stock::list < int32_t >* code_line = nullptr;
		bool* code_save = nullptr;
		bool* stats_shown = nullptr;
		bool* log_pausing = nullptr;
		int32_t* frame_cap = nullptr;
		int32_t* game_shape = nullptr;
		handset_state* handset = nullptr;
		still_session* still = nullptr;
		stock::list < stock::text >* later = nullptr;
		int32_t* scene_part = nullptr;
		int32_t* hdr_range = nullptr;
		stock::text studio;
		bool ( *launch ) ( const stock::text& program, const stock::text& arguments, stock::text& why ) = nullptr;
		stock::text workspaces;
		ship_report* shipped = nullptr;
		stock::text* content = nullptr;
		stock::text* content_search = nullptr;
		bool* finding = nullptr;
		find_target* reference = nullptr;
		stock::list < play_kept >* kept = nullptr;
		stock::list < play_take >* takes = nullptr;
		bool* import_asked = nullptr;
		parcel_clash* parcel = nullptr;
		bool* script_asked = nullptr;
		int32_t scripts = 0;
		stock::text running;
		content::intake* intake = nullptr;
		content::check_run* checks = nullptr;
		code::analysis_run* analysis = nullptr;
		testing_state* testing = nullptr;
		content::vault_run* vault = nullptr;
		films::making_job* films = nullptr;
		charts_run* charts = nullptr;
		bool* scene_asked = nullptr;
		bool* project_asked = nullptr;
		stock::text* project_wanted = nullptr;
		bool* start_wanted = nullptr;
		stock::text recent;
		changes_state* changes = nullptr;
		const stock::list < text_document >* code_docs = nullptr;
		stock::list < reference_hit >* references = nullptr;
		stock::text* references_name = nullptr;
		bool* check_off = nullptr;
		int32_t* code_editor = nullptr;
		int32_t* tile_size = nullptr;
		code_look* code_paint = nullptr;
		gui::theme_paint* editor_paint = nullptr;
		gui::phrase_book* phrases = nullptr;
		int32_t* settings_page = nullptr;
		stock::text* settings_row = nullptr;
		int32_t* output_source = nullptr;
		int32_t* output_seen = nullptr;
		scene_opener opener = nullptr;
		void* opener_given = nullptr;
		code_builder build = nullptr;
		void* build_given = nullptr;
		stock::text* player_wanted = nullptr;
		hiding_state* hiding = nullptr;
		measure_state* measure = nullptr;
		shelving_state* shelving = nullptr;
		scene_camera* flat_camera = nullptr;
		scene_orbit* orbit = nullptr;
		bookmark_set* bookmarks = nullptr;
		presetting_state* presets = nullptr;
		tutoring_state* tutoring = nullptr;
		turning_state* turning = nullptr;
		previewing_state* previewing = nullptr;
		action_registry* registry = nullptr;
		stock::text shortcuts;
		stock::list < stock::text > makers;
		stock::text makers_kept;

	};

	struct action_result {

		bool fine = false;
		stock::text message;
		stock::text value;
		stock::list < uint8_t > picture;

	};

	typedef bool ( *action_run ) ( action_context& at, const action_values& given, action_result& out );

	struct action_definition {

		stock::text name;
		stock::text title;
		gui::glyph shape = gui::glyph::BLANK;
		stock::text description;
		stock::text menu;
		stock::text shortcut;
		stock::text standard;
		stock::text keywords;
		uint32_t needs = 0;
		bool journaled = true;
		bool taught = false;
		stock::list < action_argument > arguments;
		action_run run = nullptr;
		stock::text many;

	};

	struct action_registry {

		stock::list < action_definition > actions;
		stock::text fault;
		int64_t followed = 0;

	};

	struct argument_row {

		const char* name = nullptr;
		argument_kind kind = argument_kind::TEXT;
		const char* tip = "";
		bool required = false;
		const char* fallback = "";
		const char* choices = "";
		double least = -1.0e300;
		double most = 1.0e300;
		bool listed = false;

	};

	struct action_row {

		const char* name = nullptr;
		const char* title = nullptr;
		gui::glyph shape = gui::glyph::BLANK;
		const char* description = "";
		const char* menu = "";
		const char* shortcut = "";
		const char* keywords = "";
		const char* many = "";
		uint32_t needs = 0;
		bool journaled = true;
		action_run run = nullptr;
		argument_row arguments [ ACTION_ARGUMENTS_MOST ];

	};

	bool actions_register ( action_registry& registry, const action_definition& made, stock::text& why );

	stock::text actions_fault ( const action_registry& registry, const action_definition& made );

	void actions_row ( action_registry& registry, const action_row& row );

	template < int32_t count >
	void actions_rows ( action_registry& registry, const action_row ( &rows ) [ count ] ) {

		for ( const action_row& row : rows )
			actions_row ( registry, row );

	}

	template < typename namer >
	stock::text actions_choices ( int32_t count, namer name ) {

		stock::writer words;

		for ( int32_t i = 0; i < count; i++ )
			words.add ( i ? " " : "" ).add ( name ( i ) );

		return words.take ( );

	}

	const action_definition* actions_find ( const action_registry& registry, const char* name );

	bool actions_parse ( const char* line, stock::text& name, action_values& out, stock::text& why );

	bool actions_check ( const action_definition& one, const action_values& given, action_values& out, stock::text& why );

	bool actions_needs_met ( const action_definition& one, const action_context& at, stock::text& why );

	action_result actions_run ( const action_registry& registry, action_context& at, const char* name, const action_values& given );

	action_result actions_command ( const action_registry& registry, action_context& at, const char* line );

	void actions_schema ( const action_definition& one, stock::json_writer& out );

	void actions_tools ( const action_registry& registry, stock::json_writer& out );

	int32_t actions_search ( const action_registry& registry, const action_context& at, const char* query, bool only_ready, stock::list < const action_definition* >& out );

	bool actions_name_fine ( const char* name );

	void actions_builtin ( action_registry& registry );

	action_argument actions_argument ( const char* name, argument_kind kind, const char* tip, bool required, const char* fallback );

	uint64_t actions_id ( const char* value );

	stock::text actions_quoted ( const stock::text& value );

	bool actions_entity_create ( action_context& at, const action_values& given, action_result& out );

	bool actions_entity_destroy ( action_context& at, const action_values& given, action_result& out );

	bool actions_entity_move ( action_context& at, const action_values& given, action_result& out );

	bool actions_keep_place ( document& doc, uint64_t id, const world::placed_transform& wanted );

	float actions_ratio ( float part, float whole );

	bool actions_component_add ( action_context& at, const action_values& given, action_result& out );

	bool actions_component_remove ( action_context& at, const action_values& given, action_result& out );

	bool actions_field_set ( action_context& at, const action_values& given, action_result& out );

	bool actions_component_json ( action_context& at, const action_values& given, action_result& out );

	bool actions_component_fill ( action_context& at, const action_values& given, action_result& out );

	bool actions_entity_rename ( action_context& at, const action_values& given, action_result& out );

	bool actions_edit_undo ( action_context& at, const action_values& given, action_result& out );

	bool actions_edit_redo ( action_context& at, const action_values& given, action_result& out );

}