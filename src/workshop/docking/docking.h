#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/lines/lines.h"

#define DOCK_NONE -1
#define DOCK_VIEWS 56
#define DOCK_WORKSPACES 6
#define DOCK_NEW_SIZE 320.0f
#define DOCK_LEAST 120.0f
#define DOCK_MOST 8192.0f
#define DOCK_DEPTH_MOST 24
#define DOCK_EDGE 0.25f
#define DOCK_WINDOWS_MOST 8
#define DOCK_WINDOW_LEAST 240.0f
#define DOCK_PLACE_MOST 65536.0f

namespace workshop {

	enum class dock_view : int32_t {

		HIERARCHY,
		SCENE,
		GAME,
		CODE,
		CONSOLE,
		INSPECTOR,
		SHIP,
		CONTENT,
		SHORTCUTS,
		ERRORS,
		OUTPUT,
		REFERENCES,
		CHANGES,
		HISTORY,
		SETTINGS,
		ANIMATION,
		TABLE,
		PROFILER,
		LAYERS,
		STATES,
		MACHINE,
		PRESETS,
		TUTORIAL,
		TURNED,
		INTERFACE,
		MIXER,
		NETWORK,
		SHARING,
		ASSISTANT,
		TONE,
		WAVE,
		RIG,
		ROVE,
		MATERIAL,
		GRAPH,
		LOG,
		PHYSICS,
		VIEWER,
		ORDER,
		INPUT,
		CELS,
		CUTS,
		STEPS,
		AHEAD,
		TREE,
		LANGUAGES,
		NOTES,
		TESTS,
		SKETCHES,
		MIND,
		DEEDS,
		TRIALS,
		WINDOWS,
		PAGE,
		CHECKUP,
		CUTSCENE

	};

	enum class dock_side : int32_t {

		MIDDLE,
		LEFT,
		RIGHT,
		TOP,
		BOTTOM

	};

	struct dock_part {

		bool used = true;
		bool split = false;
		bool across = true;
		bool keep_second = false;
		float size = DOCK_NEW_SIZE;
		int32_t first = DOCK_NONE;
		int32_t second = DOCK_NONE;
		int32_t parent = DOCK_NONE;
		stock::list < int32_t > views;
		int32_t shown = 0;

	};

	struct dock_box {

		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;

	};

	struct dock_window {

		int32_t root = DOCK_NONE;
		uint32_t key = 0;
		dock_box place;

	};

	struct dock_layout {

		stock::text name;
		stock::list < dock_part > parts;
		int32_t root = DOCK_NONE;
		stock::list < dock_window > windows;

	};

	struct dock_workspace {

		const char* name = "";
		void ( *build ) ( dock_layout& layout ) = nullptr;

	};

	extern const dock_workspace dock_workspaces [ DOCK_WORKSPACES ];

	dock_side dock_side_at ( const dock_box& box, float head, float x, float y );

	dock_box dock_drop_box ( const dock_box& box, dock_side side );

	bool dock_box_hit ( const dock_box& box, float x, float y );

	const char* dock_view_title ( int32_t view );

	const char* dock_view_key ( int32_t view );

	int32_t dock_view_find ( const char* key );

	const char* dock_side_key ( dock_side side );

	bool dock_side_find ( const char* key, dock_side& out );

	int32_t dock_add ( dock_layout& layout, const dock_part& part );

	int32_t dock_group ( dock_layout& layout, const int32_t* views, int32_t count, int32_t shown );

	int32_t dock_split ( dock_layout& layout, bool across, bool keep_second, float size, int32_t first, int32_t second );

	void dock_workspace_2d ( dock_layout& layout );

	void dock_workspace_code ( dock_layout& layout );

	void dock_workspace_profile ( dock_layout& layout );

	void dock_workspace_3d ( dock_layout& layout );

	void dock_workspace_animate ( dock_layout& layout );

	void dock_workspace_interface ( dock_layout& layout );

	bool dock_workspace_builtin ( const char* name, dock_layout& layout );

	stock::text dock_workspace_names ( const char* last );

	bool dock_where ( const dock_layout& layout, int32_t view, int32_t& group, int32_t& index );

	bool dock_where_main ( const dock_layout& layout, dock_view view, int32_t& group );

	bool dock_is_shown ( const dock_layout& layout, int32_t view );

	int32_t dock_shown ( const dock_layout& layout, int32_t group );

	int32_t dock_open_count ( const dock_layout& layout );

	void dock_show ( dock_layout& layout, int32_t view );

	bool dock_move ( dock_layout& layout, int32_t view, int32_t target, dock_side side, stock::text& why );

	bool dock_detach ( dock_layout& layout, int32_t view, const dock_box& place, stock::text& why );

	bool dock_attach ( dock_layout& layout, int32_t window, stock::text& why );

	void dock_place_window ( dock_layout& layout, int32_t window, const dock_box& place );

	void dock_root_change ( dock_layout& layout, int32_t from, int32_t to );

	int32_t dock_window_of ( const dock_layout& layout, int32_t part );

	bool dock_close ( dock_layout& layout, int32_t view, stock::text& why );

	void dock_take ( dock_layout& layout, int32_t view );

	void dock_drop ( dock_layout& layout, int32_t group );

	void dock_resize ( dock_layout& layout, int32_t split, float size );

	void dock_write ( const dock_layout& layout, stock::lines_writer& out );

	void dock_write_part ( const dock_layout& layout, int32_t at, stock::lines_writer& out );

	bool dock_read ( const char* letters, int32_t size, dock_layout& out, stock::text& why );

	int32_t dock_read_part ( const stock::lines_document& document, int32_t& line, dock_layout& out, int32_t parent, int32_t depth, bool* seen, stock::text& why );

	bool dock_read_window ( const stock::lines_document& document, int32_t& line, dock_layout& out, bool* seen, stock::text& why );

	bool dock_same ( const dock_layout& one, const dock_layout& other );

	bool dock_same_part ( const dock_layout& one, int32_t at, const dock_layout& other, int32_t other_at );

}