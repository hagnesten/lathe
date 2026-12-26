#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "graphics/canvas/canvas.h"
#include "graphics/encoding/encoding.h"
#include "gpu/device/device.h"
#include "gpu/surfaces/surfaces.h"
#include "workshop/shell/shell.h"
#include "program/doing/doing.h"
#include "code/live/watch/watch.h"
#include "os/window/window/window.h"
#include "program/feeding/feeding.h"
#include "program/outposts/outposts.h"

#define EDITING_WIDTH 1600
#define EDITING_HEIGHT 900
#define EDITING_ICON_BIG 32
#define EDITING_ICON_SMALL 16
#define EDITING_TWICE 450000000ll
#define EDITING_SAVE_RETRY 60
#define EDITING_TWICE_REACH 4.0f
#define EDITING_ZOOM_SAME 100
#define EDITING_ZOOM_LEAST 50
#define EDITING_ZOOM_MOST 200
#define EDITING_SHOT_SETTLE 20000000000ll
#define EDITING_SHOT_REST 2000000
#define EDITING_STILL_MOST 1800000000000ll
#define EDITING_SOUNDS "*.wav;*.aiff;*.aif;*.flac;*.mp3;*.ogg;*.tone"

namespace program {

	struct editing_spent {

		int64_t playing = 0;
		int64_t building = 0;
		int64_t drawing = 0;
		int64_t slowest = 0;

	};

	struct editing_picture {

		workshop::shell* made = nullptr;
		const workshop::shell_window* area = nullptr;

	};

	struct editing_buttons {

		bool left_fresh = false;
		bool left_late = false;
		bool pan_fresh = false;
		bool pan_late = false;
		bool right_late = false;

	};

	struct editing_hands {

		gui::pointer_state pointer;
		editing_buttons buttons;
		int64_t pressed_at = 0;
		float pressed_x = 0.0f;
		float pressed_y = 0.0f;
		float zoom_wheel = 0.0f;

	};

	struct editing_hdr {

		int32_t range = 0;
		gpu::texture picture;
		int32_t width = 0;
		int32_t height = 0;
		graphics::encoding_drawer encoder;
		bool encoding = false;

	};

	int32_t editing_run ( const stock::list < stock::text >& arguments );

	void editing_stage ( doing_state& state, workshop::shell& made, const stock::list < stock::text >& arguments, bool shot, bool scripted );

	bool editing_controls ( workshop::shell& made, const char* path, stock::writer& out );

	bool editing_arrange ( doing_state& state, workshop::shell& made, const char* workspace, bool window, stock::writer& out );

	void editing_demo ( doing_state& state, workshop::shell& made );

	void editing_pick_key ( const workshop::shell& made, const stock::text& wanted, stock::text& key, int32_t& selected );

	void editing_set ( workshop::shell& made, uint64_t id, const char* field, const char* values );

	bool editing_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void editing_packs ( const workshop::shell& made, graphics::pack_crew& packs );

	void editing_paint ( workshop::shell& made, graphics::canvas& paint );

	void editing_scans ( workshop::shell& made, graphics::canvas& paint );

	void editing_tell ( workshop::shell& made, graphics::canvas& paint );

	void editing_draw ( workshop::shell& made, graphics::canvas& paint, gpu::device on, gpu::commands list, gpu::texture into, int32_t width, int32_t height );

	void editing_settle_frames ( workshop::shell& made, int32_t width, int32_t height );

	void editing_settle_files ( workshop::shell& made, int64_t until );

	int32_t editing_shot ( doing_state& state, workshop::shell& made, const char* path, int32_t width, int32_t height, bool reference, const char* carry, int32_t profile );

	void editing_carry ( doing_state& state, workshop::shell& made, float width, float height, const char* carry );

	void editing_profile_frames ( workshop::shell& made, int32_t width, int32_t height, int32_t frames );

	void editing_say_spent ( const editing_spent& spent, int32_t frames );

	int32_t editing_window ( doing_state& state, workshop::shell& made, int32_t frames, const char* feed_path, int32_t width, int32_t height, bool remembered );

	stock::text editing_project_path ( const doing_state& state );

	workshop::action_result editing_hailed ( void* given, const stock::text& line );

	bool editing_handled ( workshop::shell& made, const os::event& got );

	bool editing_event ( workshop::shell& made, const os::window* shown, const os::event& got, editing_hands& hands, editing_hdr& hdr );

	void editing_key ( workshop::shell& made, const os::window* shown, const os::event& got );

	bool editing_held ( const os::window* shown, os::key left, os::key right );

	void editing_advance ( workshop::shell& made, int64_t now, int64_t elapsed, bool whole, int64_t& waiting );

	bool editing_grab ( workshop::shell& made, gpu::device on, int32_t width, int32_t height, const stock::text& path );

	void editing_probe ( const workshop::shell& made, int64_t frame );

	void editing_start_page ( workshop::shell& made );

	void editing_chrome ( workshop::shell& made, os::window* shown, bool& quit );

	void editing_settle ( gui::pointer_state& pointer, editing_buttons& buttons );

	void editing_button ( gui::pointer_state& pointer, editing_buttons& buttons, const os::event& got );

	void editing_theme ( workshop::shell& made, const stock::list < stock::text >& arguments, bool shot );

	void editing_hdr_facts ( workshop::shell& made, const os::window* shown );

	bool editing_hdr_surface ( gpu::device on, gpu::surface& screen, gpu::surface_desc wanted, workshop::shell& made, const os::window* shown, editing_hdr& kept, graphics::canvas& paint );

	bool editing_hdr_frame ( gpu::device on, editing_hdr& kept, gpu::format into, int32_t width, int32_t height );

	void editing_hdr_stop ( gpu::device on, editing_hdr& kept );

	bool editing_keep_scene ( doing_state& state, workshop::shell& made );

	bool editing_open_choice ( doing_state& state, workshop::shell& made );

	void editing_recent ( doing_state& state, workshop::shell& made, const stock::text& recent, bool remember );

	void editing_built ( doing_state& state, workshop::shell& made );

	void editing_recovery ( doing_state& state, workshop::shell& made );

	void editing_maker_browse ( workshop::shell& made, os::window* shown, const stock::text& kind );

	void editing_keys_browse ( workshop::shell& made, os::window* shown, bool import );

	void editing_texts_browse ( workshop::shell& made, os::window* shown, const stock::text& wanted );

	void editing_settings_browse ( doing_state& state, workshop::shell& made, os::window* shown );

	bool editing_pick_inside ( const doing_state& state, workshop::shell& made, os::window* shown, const char* title, const char* kinds, const char* pattern, stock::text& out );

	void editing_export_browse ( const doing_state& state, workshop::shell& made, os::window* shown );

	void editing_ship_browse ( const doing_state& state, workshop::shell& made, os::window* shown );

	void editing_body_browse ( const doing_state& state, workshop::shell& made, os::window* shown );

	void editing_outfit_browse ( const doing_state& state, workshop::shell& made, os::window* shown );

	void editing_mixer_browse ( const doing_state& state, workshop::shell& made, os::window* shown );

	void editing_rule_browse ( const doing_state& state, workshop::shell& made, os::window* shown );

	void editing_turned_browse ( const doing_state& state, workshop::shell& made, os::window* shown );

	void editing_material_browse ( const doing_state& state, workshop::shell& made, os::window* shown );

	void editing_tree_browse ( const doing_state& state, workshop::shell& made, os::window* shown );

	void editing_graph_browse ( const doing_state& state, workshop::shell& made, os::window* shown );

	void editing_profile_browse ( doing_state& state, workshop::shell& made, os::window* shown );

	stock::text editing_recent_file ( const stock::list < stock::text >& arguments, bool window );

	void editing_pick_project ( doing_state& state, workshop::shell& made, os::window* shown );

	bool editing_watch ( doing_state& state, code::live_watch& watch );

	bool editing_build ( void* given, bool fresh, stock::text& why );

	bool editing_tables ( doing_state& state, workshop::shell& made, const stock::text& path );

	void editing_tables_gone ( doing_state& state, workshop::shell& made, const stock::list < os::watch_event >& changes );

	void editing_tables_say ( const doing_state& state, workshop::shell& made );

	void editing_swap ( doing_state& state, workshop::shell& made, code::live_watch& watch );

	void editing_assets ( doing_state& state, workshop::shell& made, graphics::canvas& paint, outposts& posts, os::folder_watch& watch, stock::text& root );

	bool editing_clipboard_read ( void* given, stock::text& out );

	bool editing_clipboard_write ( void* given, const stock::text& words );

	bool editing_clipboard_select ( void* given, const stock::text& words );

	bool editing_clipboard_selection ( void* given, stock::text& out );

}