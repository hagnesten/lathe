#include "program/editing/editing.h"
#include "program/commands/commands.h"
#include "animation/skeletal/shelf/shelf.h"
#include "program/capture/capture.h"
#include "program/hailing/hailing.h"
#include "code/build/driver/driver.h"
#include "program/reopening/reopening.h"
#include "program/preferring/preferring.h"
#include "workshop/phrasing/phrasing.h"
#include "program/recording/recording.h"
#include "gui/paint/paint.h"
#include "graphics/offscreen/offscreen.h"
#include "graphics/showing/showing.h"
#include "os/process/control/control.h"
#include "os/process/machine/machine.h"
#include "fonts/builtin/pixel/pixel.h"
#include "fonts/system/system.h"
#include "os/process/launch/launch.h"
#include "os/window/window/window.h"
#include "os/window/window_events/window_events.h"
#include "os/window/window_input/window_input.h"
#include "os/window/dialogs/dialogs.h"
#include "os/time/clock/clock.h"
#include "stock/numbers/parsing/parsing.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/console/console.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "gpu/surfaces/surfaces.h"
#include "gpu/timing/timing.h"
#include "gpu/keeping/keeping.h"
#include "gpu/pipelines/pipelines.h"
#include "tools/profiler/marks/marks.h"
#include "os/devices/pads/pad_reader/pad_reader.h"
#include "input/devices/devices.h"
#include "play/interface/interface.h"
#include "play/enrolling/enrolling.h"
#include "play/keeping/keeping.h"
#include "world/assets/assets.h"
#include "world/lines/lines.h"
#include "play/forming/forming.h"
#include "play/taking/taking.h"
#include "play/graining/graining.h"
#include "play/splats/splats.h"
#include "graphics/splats/stowing/stowing.h"
#include "os/threading/locks/locks.h"
#include "play/carving/carving.h"
#include "play/casting/casting.h"
#include "play/cels/shelf/shelf.h"
#include "play/tilework/tilework.h"
#include "code/live/session/session.h"
#include "workshop/inking/inking.h"
#include "workshop/hub/hub.h"
#include "workshop/starter/starter.h"
#include "workshop/enlisting/enlisting.h"
#include "workshop/errands/errands.h"
#include "workshop/kits/kits.h"
#include "workshop/arranging/arranging.h"
#include "workshop/calling/calling.h"
#include "workshop/browsing/browsing.h"
#include "workshop/exchanging/exchanging.h"
#include "workshop/keying/keying.h"
#include "workshop/naming/naming.h"
#include "workshop/parcels/parcels.h"
#include "content/parcels/parcels.h"
#include "workshop/querying/querying.h"
#include "workshop/retaining/retaining.h"
#include "workshop/emblem/emblem.h"
#include "workshop/views/output/output.h"
#include "workshop/views/content/content.h"
#include "workshop/views/inspector/inspector.h"
#include "workshop/views/motion/motion.h"
#include "fonts/text/spares/spares.h"
#include "os/window/appearance/appearance.h"
#include "gui/audit/audit.h"
#include "os/window/cursors/cursors.h"
#include "os/window/clipboard/clipboard.h"
#include "os/window/monitor_hdr/monitor_hdr.h"
#include "workshop/columning/columning.h"
#include "workshop/display/display.h"
#include "workshop/introducing/introducing.h"
#include "workshop/makers/makers.h"
#include "stock/strings/paths/paths.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

int32_t program::editing_run ( const stock::list < stock::text >& arguments ) {

	doing_state state;
	stock::writer out;
	stock::list < uint8_t > font_bytes;
	stock::list < uint8_t > pixel_bytes;
	stock::list < uint8_t > icon_bytes;
	stock::list < uint8_t > code_bytes;
	fonts::face font;
	fonts::face pixel;
	fonts::face icons;
	fonts::face code_face;
	fonts::spare_fonts spares;
	workshop::shell* made =stock::create < workshop::shell > ( stock::memory_tag::EDITOR );
	const char* scene = option_value ( arguments, "--scene" );
	const char* record = option_value ( arguments, "--record" );
	const char* shot = record ? record : option_value ( arguments, "--shot" );
	int32_t width = CAPTURE_WIDTH;
	int32_t height = CAPTURE_HEIGHT;
	int32_t frames = option_number ( arguments, "--frames", 0 );
	bool used = !shot && frames <= 0;
	bool remembered = used && !option_value ( arguments, "--size" );
	int32_t result = 1;

	state.at.opener = doing_opener;
	state.at.opener_given = &state;
	state.at.registry = &state.registry;

	if ( used )
		state.at.launch = os::launch;

	made->audit = shot && option_given ( arguments, "--audit" );
	made->own_frame = true;
	made->zoom = static_cast < float > ( stock::clamp ( option_number ( arguments, "--zoom", EDITING_ZOOM_SAME ), EDITING_ZOOM_LEAST, EDITING_ZOOM_MOST ) ) / 100.0f;

	if ( !fonts::pixel_font_open ( pixel_bytes, pixel ) || !capture_size ( option_value ( arguments, "--size" ), width, height ) ) {

		out.add ( "usage: lathe --editor [--project file] [--scene file] [--module folder] [--actions file] [--light] [--shot file.png --size WxH --reference] [--record file.png --record-ticks n --record-every n]\n" );
		os::console_write ( out.get ( ), out.size ( ) );
		stock::destroy ( made );

		return 2;

	}

	if ( !shot && !option_value ( arguments, "--size" ) ) {

		width = EDITING_WIDTH;
		height = EDITING_HEIGHT;

	}

	const fonts::face* text = fonts::system_text ( font_bytes, font ) ? &font : &pixel;

	made->icons = fonts::system_icons ( icon_bytes, icons ) ? &icons : nullptr;
	made->code_font = fonts::system_code ( code_bytes, code_face ) ? &code_face : nullptr;
	made->game_font = &pixel;
	font.spares = &spares;
	code_face.spares = &spares;

	bool start = option_given ( arguments, "--start" ) || ( !shot && !scene && !option_value ( arguments, "--project" ) && !option_value ( arguments, "--module" ) );

	if ( start ) {

		if ( state.registry.actions.empty ( ) )
			workshop::actions_builtin ( state.registry );

		workshop::shell_start ( *made, nullptr, state.registry, state.at, text, !option_given ( arguments, "--light" ) );
		editing_theme ( *made, arguments, shot != nullptr );
		editing_recent ( state, *made, editing_recent_file ( arguments, used ), false );
		editing_start_page ( *made );

		const char* search = shot ? option_value ( arguments, "--search" ) : nullptr;

		if ( search )
			made->hub_search = stock::text ( search );

		editing_arrange ( state, *made, nullptr, used, out );
		result = shot ? editing_shot ( state, *made, shot, width, height, option_given ( arguments, "--reference" ), option_value ( arguments, "--carry" ), 0 ) : editing_window ( state, *made, frames, option_value ( arguments, "--feed" ), width, height, remembered );

	} else if ( doing_project ( state, arguments, scene, "editor", out ) ) {

		if ( !state.at.doc ) {

			world::scenes_start ( state.set, 7 );
			state.scene = world::scenes_open ( state.set, "untitled.scene" );
			workshop::journal_open ( state.doc, "untitled.scene", *state.game, state.set, state.scene );
			state.at.doc = &state.doc;

		}

		workshop::shell_start ( *made, state.at.doc, state.registry, state.at, text, !option_given ( arguments, "--light" ) );
		editing_theme ( *made, arguments, shot != nullptr );

		if ( state.at.game && !state.at.game->file.empty ( ) )
			animation::shelf_root ( workshop::browsing_root ( *state.at.game ) );

		stock::text actions = option_value ( arguments, "--actions" ) ? stock::text ( option_value ( arguments, "--actions" ) ) : state.at.game ? workshop::project_path ( state.opened, state.opened.actions ) : stock::text ( );

		if ( !editing_controls ( *made, actions.empty ( ) ? nullptr : actions.get ( ), out ) ) {

			os::console_write ( out.get ( ), out.size ( ) );
			stock::destroy ( made );
			doing_close ( state );

			return 1;

		}

		for ( code::live_module* one : state.live->modules )
			made->modules.push ( one->loaded->entry );

		made->authoring_host = &state.live->host;
		made->authoring_plan = &state.plan;
		editing_recent ( state, *made, editing_recent_file ( arguments, used ), !shot );
		editing_built ( state, *made );

		if ( shot && !scene && !state.at.game )
			editing_demo ( state, *made );

		int32_t ahead = option_number ( arguments, "--play-ticks", 0 );

		if ( shot && ( ahead > 0 || record ) ) {

			workshop::shell_assets ( *made );
			editing_settle_files ( *made, os::clock_now ( ) + EDITING_SHOT_SETTLE );
			workshop::shell_play ( *made, true );
			workshop::shell_play_ticks ( *made, ahead );
			made->play.paused = !record;

		}

		if ( !editing_arrange ( state, *made, option_value ( arguments, "--workspace" ), used, out ) ) {

			os::console_write ( out.get ( ), out.size ( ) );
			stock::destroy ( made );
			doing_close ( state );

			return 2;

		}

		editing_stage ( state, *made, arguments, shot != nullptr, shot || frames > 0 );

		recording_plan plan;

		plan.path = record;
		plan.width = width;
		plan.height = height;
		plan.ticks = option_number ( arguments, "--record-ticks", RECORDING_TICKS );
		plan.every = option_number ( arguments, "--record-every", RECORDING_EVERY );
		plan.tolerance = option_number ( arguments, "--record-tolerance", RECORDING_TOLERANCE );
		plan.reference = option_given ( arguments, "--reference" );
		result = record ? recording_run ( *made, plan ) : shot ? editing_shot ( state, *made, shot, width, height, option_given ( arguments, "--reference" ), option_value ( arguments, "--carry" ), static_cast < int32_t > ( stock::clamp < int64_t > ( option_number ( arguments, "--profile", 0 ), 0, FRAMES_RING_MOST ) ) ) : editing_window ( state, *made, frames, option_value ( arguments, "--feed" ), width, height, remembered );

	} else {

		os::console_write ( out.get ( ), out.size ( ) );

	}

	stock::destroy ( made );
	doing_close ( state );

	return result;

}

void program::editing_stage ( doing_state& state, workshop::shell& made, const stock::list < stock::text >& arguments, bool shot, bool scripted ) {

	const char* view = option_value ( arguments, "--view" );

	if ( view ) {

		made.was_playing = made.play.playing;
		workshop::dock_show ( made.layout, workshop::dock_view_find ( view ) );

	}

	const char* menu = shot ? option_value ( arguments, "--menu" ) : nullptr;
	stock::list < stock::text > menus;

	workshop::shell_menu_names ( made, menus );

	if ( menu ) {

		stock::text asked ( menu );
		int32_t slash = asked.find ( "/" );

		made.menu = menus.find ( slash > 0 ? asked.part ( 0, slash ) : asked );

		if ( slash > 0 )
			made.menu_path = asked.part ( slash + 1, asked.size ( ) - slash - 1 );

	}

	if ( shot && option_given ( arguments, "--ship" ) )
		workshop::shell_act ( made, "game_ship" );

	const char* find = shot ? option_value ( arguments, "--find" ) : nullptr;

	if ( find ) {

		made.finder.open = true;
		made.finder.start = stock::text ( find );

	}

	const char* chosen = shot ? option_value ( arguments, "--select" ) : nullptr;
	const world::world* opened = workshop::shell_world ( made );

	if ( chosen && opened && made.doc )
		made.selected = workshop::naming_find ( *opened, made.doc->scene, chosen );

	const char* tool = shot ? option_value ( arguments, "--tool" ) : nullptr;

	if ( tool )
		workshop::shell_act ( made, stock::writer ( ).add ( "tool_" ).add ( tool ).get ( ) );

	for ( int32_t i = 0; scripted && i + 1 < arguments.count ( ); i++ )
		if ( arguments [ i ] == "--act" )
			workshop::shell_act ( made, arguments [ i + 1 ].get ( ) );

	const char* ramp = shot ? option_value ( arguments, "--gradient" ) : nullptr;
	const char* bend = shot ? option_value ( arguments, "--curve" ) : nullptr;

	if ( ramp && made.selected )
		editing_pick_key ( made, stock::text ( ramp ), made.ramping.key, made.ramping.selected );

	if ( bend && made.selected )
		editing_pick_key ( made, stock::text ( bend ), made.bending.key, made.bending.selected );

	const char* picker = shot ? option_value ( arguments, "--picker" ) : nullptr;

	if ( picker && made.selected ) {

		made.picking.open = true;
		made.picking.key = workshop::views_inspector_picking ( made, picker );

	}

	const char* content = option_value ( arguments, "--content" );

	if ( content && state.at.game ) {

		stock::text place = stock::path_join ( workshop::browsing_root ( *state.at.game ), stock::text ( content ) );
		bool folder = os::file_is_folder ( place );

		made.content.folder = folder ? place : stock::path_parent ( place );

		if ( !folder )
			workshop::views_content_pick ( made, place, workshop::listing_kind_of ( place, false ) );

		workshop::dock_show ( made.layout, static_cast < int32_t > ( workshop::dock_view::CONTENT ) );

	}

}

bool program::editing_arrange ( doing_state& state, workshop::shell& made, const char* workspace, bool window, stock::writer& out ) {

	stock::text last;
	stock::text why;
	workshop::dock_layout kept;

	if ( window && workshop::arranging_folder ( state.at.workspaces ) && !workspace && workshop::arranging_last_file ( last ) && os::file_exists ( last ) && workshop::arranging_load ( last, kept, why ) )
		made.layout = kept;

	if ( window && workshop::keying_file ( state.at.shortcuts ) )
		workshop::keying_load ( state.registry, state.at.shortcuts );

	if ( window && workshop::makers_file ( state.at.makers_kept ) )
		workshop::makers_load ( state.at );

	if ( !workspace )
		return true;

	if ( workshop::dock_workspace_builtin ( workspace, kept ) ) {

		made.layout = kept;

		return true;

	}

	stock::text path;

	if ( window && workshop::arranging_file ( state.at, workspace, path, why ) && workshop::arranging_load ( path, kept, why ) ) {

		made.layout = kept;

		return true;

	}

	out.add ( "no workspace " ).add ( workspace ).add ( ": the built-in ones are " ).add ( workshop::dock_workspace_names ( " and " ) );

	if ( window )
		out.add ( ", and saved ones are in " ).add ( state.at.workspaces );

	out.letter ( '\n' );

	return false;

}

bool program::editing_controls ( workshop::shell& made, const char* path, stock::writer& out ) {

	if ( !path )
		return true;

	stock::list < uint8_t > bytes;
	stock::text why;

	if ( os::file_load ( stock::text ( path ), bytes ) != os::file_error::NONE ) {

		out.add ( "cannot read the action file " ).add ( path ).letter ( '\n' );

		return false;

	}

	if ( !play::play_controls ( made.play, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), why ) ) {

		out.add ( path ).add ( ", " ).add ( why ).letter ( '\n' );

		return false;

	}

	return true;

}

void program::editing_demo ( doing_state& state, workshop::shell& made ) {

	if ( !made.registry || !state.at.doc || state.doc.at > 0 )
		return;

	workshop::shell_act ( made, "entity_create" );

	uint64_t root = made.selected;

	editing_set ( made, root, "position.value", "0 2.5 -4" );
	editing_set ( made, root, "shape_2d.color", "0.95 0.55 0.2 1" );
	workshop::shell_act ( made, "entity_create" );

	uint64_t turned = made.selected;

	editing_set ( made, turned, "rotation_2d.angle", "0.75" );
	editing_set ( made, turned, "position.value", "-4 -1.5 0" );
	editing_set ( made, turned, "shape_2d.color", "0.4 0.85 0.5 1" );
	made.selected = root;
	workshop::shell_act ( made, workshop::action_line ( "entity_create" ).entity ( "parent", root ) );

	uint64_t child = made.selected;

	editing_set ( made, child, "scale.value", "2 2 1" );
	editing_set ( made, child, "position.value", "4 -0.5 0" );
	editing_set ( made, child, "shape_2d.kind", "1" );
	editing_set ( made, child, "shape_2d.color", "0.3 0.6 1 1" );
	made.status = stock::text ( "Ready" );

}

void program::editing_pick_key ( const workshop::shell& made, const stock::text& wanted, stock::text& key, int32_t& selected ) {

	int32_t colon = wanted.find ( ":" );
	int64_t index = 1;

	if ( colon > 0 )
		stock::scan_number ( wanted.get ( ) + colon + 1, wanted.size ( ) - colon - 1, index );

	key = workshop::views_inspector_picking ( made, ( colon > 0 ? wanted.part ( 0, colon ) : wanted ).get ( ) );
	selected = static_cast < int32_t > ( index ) - 1;

}

void program::editing_set ( workshop::shell& made, uint64_t id, const char* field, const char* values ) {

	workshop::shell_act ( made, workshop::action_line ( "field_set" ).entity ( "id", id ).text ( "field", field ).text ( "values", values ) );

}

void program::editing_button ( gui::pointer_state& pointer, editing_buttons& buttons, const os::event& got ) {

	bool pressed = got.kind == os::event_kind::MOUSE_DOWN;
	bool released = got.kind == os::event_kind::MOUSE_UP;
	bool side = got.button == os::mouse_button::RIGHT || got.button == os::mouse_button::MIDDLE;

	if ( got.button == os::mouse_button::MIDDLE && pressed )
		pointer.middle = true;

	if ( got.button == os::mouse_button::LEFT && pressed ) {

		pointer.down = true;
		buttons.left_fresh = true;

	} else if ( got.button == os::mouse_button::LEFT && released ) {

		if ( buttons.left_fresh )
			buttons.left_late = true;
		else
			pointer.down = false;

	} else if ( side && pressed ) {

		pointer.panning = true;
		pointer.right = got.button == os::mouse_button::RIGHT || pointer.right;
		buttons.pan_fresh = true;

	} else if ( side && released && buttons.pan_fresh ) {

		buttons.pan_late = true;
		buttons.right_late = buttons.right_late || got.button == os::mouse_button::RIGHT;

	} else if ( side && released ) {

		pointer.panning = false;
		pointer.right = got.button == os::mouse_button::RIGHT ? false : pointer.right;

	}

}

void program::editing_settle ( gui::pointer_state& pointer, editing_buttons& buttons ) {

	if ( buttons.left_late )
		pointer.down = false;

	if ( buttons.pan_late )
		pointer.panning = false;

	if ( buttons.right_late )
		pointer.right = false;

	buttons = editing_buttons ( );

}

void program::editing_theme ( workshop::shell& made, const stock::list < stock::text >& arguments, bool shot ) {

	stock::text path;
	preference_values kept = preferring_of ( made );

	kept.theme = ARRANGING_THEME_SYSTEM;

	if ( !shot && preferring_file ( path ) )
		preferring_read ( path, kept );

	if ( option_given ( arguments, "--light" ) )
		made.theme_mode = ARRANGING_THEME_LIGHT;
	else if ( option_given ( arguments, "--dark" ) || shot )
		made.theme_mode = ARRANGING_THEME_DARK;
	else
		made.theme_mode = kept.theme;

	made.stats_shown = kept.stats;
	made.frame_cap = kept.frame_cap;
	made.check_off = kept.check_off;
	made.code_editor = kept.code_editor;
	made.content.tile_size = kept.tile_size;
	made.code_paint = kept.code_paint;
	made.editor_paint = kept.editor_paint;

	stock::text why;

	if ( !workshop::phrasing_pick ( kept.language.get ( ), made.phrases, why ) )
		made.status = why;

	made.hdr_range = kept.hdr;
	workshop::columning_split ( kept.columns, made.hierarchy.columns );
	made.system_light = !shot && os::appearance_light ( );
	workshop::shell_theme_apply ( made );

}

void program::editing_chrome ( workshop::shell& made, os::window* shown, bool& quit ) {

	stock::list < int32_t > holes;

	for ( int32_t at : made.caption_nodes ) {

		if ( at < 0 || at >= made.ui.nodes.count ( ) )
			continue;

		const gui::node& one = made.ui.nodes [ at ];

		float scale = workshop::shell_scale ( made );

		holes.push ( static_cast < int32_t > ( stock::floor ( one.x * scale ) ) );
		holes.push ( static_cast < int32_t > ( stock::floor ( one.y * scale ) ) );
		holes.push ( static_cast < int32_t > ( stock::ceil ( one.width * scale ) ) );
		holes.push ( static_cast < int32_t > ( stock::ceil ( one.height * scale ) ) );

	}

	os::window_caption ( shown, static_cast < int32_t > ( stock::round ( SHELL_MENU_HEIGHT * workshop::shell_scale ( made ) ) ), holes.data ( ), holes.count ( ) / 4 );

	if ( made.window_wanted == ARRANGING_WINDOW_MINIMIZE )
		os::window_minimize ( shown );
	else if ( made.window_wanted == ARRANGING_WINDOW_MAXIMIZE && shown->maximized )
		os::window_restore ( shown );
	else if ( made.window_wanted == ARRANGING_WINDOW_MAXIMIZE )
		os::window_maximize ( shown );
	else if ( made.window_wanted == ARRANGING_WINDOW_CLOSE && workshop::shell_ask_leave ( made, SHELL_LEAVE_WINDOW, -1, stock::text ( ) ) )
		quit = true;

	if ( made.window_closing )
		quit = true;

	made.window_wanted = 0;
	made.window_zoomed = shown->maximized;

}

bool program::editing_pick_inside ( const doing_state& state, workshop::shell& made, os::window* shown, const char* title, const char* kinds, const char* pattern, stock::text& out ) {

	stock::list < stock::text > picked;

	if ( !state.at.game )
		return false;

	if ( !os::dialog_supported ( ) ) {

		workshop::shell_say ( made, "type the path in the field; there is no file dialog here" );

		return false;

	}

	stock::text root = stock::path_normalize ( workshop::browsing_root ( *state.at.game ) );

	if ( !shown || !os::dialog_pick ( shown, title, root, kinds, pattern, false, picked ) )
		return false;

	if ( stock::path_within ( stock::path_normalize ( picked [ 0 ] ), root, out ) )
		return true;

	workshop::shell_say ( made, "pick a file inside the game's folder" );

	return false;

}

void program::editing_export_browse ( const doing_state& state, workshop::shell& made, os::window* shown ) {

	stock::text root = workshop::browsing_root ( state.opened );
	stock::text folder = stock::path_join ( root, PARCELS_FOLDER );

	made.export_asked = false;

	if ( os::dialog_supported ( ) && ( !shown || !os::dialog_pick_folder ( shown, "Pick the folder to export to", os::file_is_folder ( folder ) ? folder : root, folder ) ) )
		return;

	workshop::shell_act ( made, stock::writer ( ).add ( "content_export files=" ).add ( workshop::actions_quoted ( workshop::querying_relative ( root, made.content.picked ) ) ).add ( " to=" ).add ( workshop::actions_quoted ( content::parcels_name ( folder, made.content.picked ) ) ).get ( ) );

}

void program::editing_ship_browse ( const doing_state& state, workshop::shell& made, os::window* shown ) {

	bool since = made.ship_browse_asked == workshop::ship_browse::SINCE;
	bool part = made.ship_browse_asked == workshop::ship_browse::PART;
	stock::text root = part && state.at.game ? stock::path_normalize ( workshop::browsing_root ( *state.at.game ) ) : stock::text ( );
	stock::text& field = since ? made.ship_since : made.ship_folder;
	stock::text start = part ? root : field.empty ( ) ? state.opened.folder : code::build_absolute ( field );
	stock::text picked;

	made.ship_browse_asked = workshop::ship_browse::NONE;

	if ( !os::dialog_supported ( ) ) {

		workshop::shell_say ( made, "type the path in the field; there is no folder dialog here" );

		return;

	}

	const char* title = part ? "Pick the folder of the part" : since ? "Pick the folder of an earlier ship" : "Pick the folder to ship to";

	if ( !shown || !os::dialog_pick_folder ( shown, title, start, picked ) )
		return;

	if ( !part ) {

		field = picked;

		return;

	}

	stock::text inside;

	if ( !stock::path_within ( stock::path_normalize ( picked ), root, inside ) )
		workshop::shell_say ( made, "pick a folder inside the game's folder" );
	else
		workshop::shell_act ( made, stock::writer ( ).add ( "part_set folder=" ).add ( workshop::actions_quoted ( inside ) ).add ( made.ship_part.empty ( ) ? "" : " was=" ).add ( made.ship_part ).get ( ) );

}

void program::editing_body_browse ( const doing_state& state, workshop::shell& made, os::window* shown ) {

	world::entity one = workshop::views_motion_figure ( made );
	stock::text relative;

	made.animation.body_browse = false;

	if ( one.valid ( ) && editing_pick_inside ( state, made, shown, "Pick a model to borrow clips from", "Models", content::kinds_patterns_of ( content::asset_kind::MODEL ).get ( ), relative ) )
		workshop::shell_act ( made, workshop::action_line ( "body_borrow" ).entity ( "id", world::scene_key ( *made.doc->in, one ) ).text ( "path", relative ) );

}

void program::editing_outfit_browse ( const doing_state& state, workshop::shell& made, os::window* shown ) {

	stock::text slot = made.animation.outfit_browse;
	stock::text relative;

	made.animation.outfit_browse = stock::text ( );

	if ( editing_pick_inside ( state, made, shown, "Pick a model to wear", "Models", content::kinds_patterns_of ( content::asset_kind::MODEL ).get ( ), relative ) )
		workshop::shell_act ( made, workshop::action_line ( "outfit_piece" ).entity ( "id", made.selected ).text ( "slot", slot ).text ( "model", relative ) );

}

void program::editing_mixer_browse ( const doing_state& state, workshop::shell& made, os::window* shown ) {

	stock::text line = made.mixing.browse;
	stock::text relative;

	made.mixing.browse = stock::text ( );

	if ( editing_pick_inside ( state, made, shown, "Pick a sound", "Sounds", EDITING_SOUNDS, relative ) )
		workshop::shell_act ( made, stock::writer ( ).add ( line ).add ( workshop::actions_quoted ( relative ) ).get ( ) );

}

void program::editing_rule_browse ( const doing_state& state, workshop::shell& made, os::window* shown ) {

	stock::text line = made.tuning.browse;
	stock::text home = stock::path_normalize ( stock::path_parent ( made.tuning.path ) );
	stock::text picked;
	stock::text relative;

	made.tuning.browse = stock::text ( );

	if ( !state.at.game )
		return;

	if ( !os::dialog_supported ( ) ) {

		workshop::shell_say ( made, "type the folder in the field; there is no folder dialog here" );

		return;

	}

	if ( !shown || !os::dialog_pick_folder ( shown, "Pick the folder these files go to", home, picked ) )
		return;

	if ( stock::path_within ( stock::path_normalize ( picked ), home, relative ) )
		workshop::shell_act ( made, stock::writer ( ).add ( line ).add ( " with=" ).add ( workshop::actions_quoted ( relative ) ).get ( ) );
	else
		workshop::shell_say ( made, "pick a folder inside the one the rule is in" );

}

void program::editing_turned_browse ( const doing_state& state, workshop::shell& made, os::window* shown ) {

	stock::text field = made.turning.browse;
	stock::text relative;

	made.turning.browse = stock::text ( );

	bool sheet = field == "sheet";
	bool model = field == "model";
	const char* title = sheet ? "Pick a turned sheet" : model ? "Pick a model" : "Pick a palette picture";
	const char* kinds = sheet ? "Turned sheets" : model ? "Models" : "Pictures";
	stock::text pattern = sheet ? stock::text ( "*.turned" ) : content::kinds_patterns_of ( model ? content::asset_kind::MODEL : content::asset_kind::PICTURE );

	if ( !editing_pick_inside ( state, made, shown, title, kinds, pattern.get ( ), relative ) )
		return;

	if ( sheet )
		made.turning.path = relative;
	else if ( model )
		made.turning.model = relative;
	else
		made.turning.palette = relative;

}

void program::editing_material_browse ( const doing_state& state, workshop::shell& made, os::window* shown ) {

	stock::text field = made.surfacing.browse;
	stock::text relative;
	stock::writer line;
	bool material = field == "path" || field == "from" || ( field.starts ( "layer" ) && field != "layers" );
	bool shading = field == "shading";
	bool code = field == "code" || shading;
	const char* title = material ? "Pick a material" : code ? "Pick the code" : "Pick a picture";
	const char* kinds = material ? "Materials" : shading ? "Shader code" : code ? "Shader code and graphs" : "Pictures and films";
	stock::text pattern = material ? stock::text ( "*.material" ) : shading ? stock::text ( "*.shade" ) : code ? stock::text ( "*.shade;*.wires" ) : content::kinds_patterns_of ( content::asset_kind::PICTURE, content::asset_kind::FILM );

	made.surfacing.browse = stock::text ( );

	if ( !editing_pick_inside ( state, made, shown, title, kinds, pattern.get ( ), relative ) )
		return;

	if ( field == "path" )
		line.add ( "material_open path=" ).add ( workshop::actions_quoted ( relative ) );
	else if ( field == "from" )
		line.add ( "material_from path=" ).add ( workshop::actions_quoted ( made.surfacing.path ) ).add ( " from=" ).add ( workshop::actions_quoted ( relative ) );
	else if ( code && !shading )
		line.add ( "material_code path=" ).add ( workshop::actions_quoted ( made.surfacing.path ) ).add ( " value=" ).add ( workshop::actions_quoted ( relative ) );
	else
		line.add ( models::material_field_find ( field.get ( ) ) >= 0 ? "material_set path=" : "material_knob path=" ).add ( workshop::actions_quoted ( made.surfacing.path ) ).add ( models::material_field_find ( field.get ( ) ) >= 0 ? " field=" : " name=" ).add ( field ).add ( " value=" ).add ( workshop::actions_quoted ( relative ) );

	workshop::shell_act ( made, line.get ( ) );

}

void program::editing_tree_browse ( const doing_state& state, workshop::shell& made, os::window* shown ) {

	stock::text field = made.planting.browse;
	stock::text relative;
	bool tree = field == "path";

	made.planting.browse = stock::text ( );

	if ( !editing_pick_inside ( state, made, shown, tree ? "Pick a tree" : "Pick a picture", tree ? "Trees" : "Pictures", tree ? "*.tree" : content::kinds_patterns_of ( content::asset_kind::PICTURE ).get ( ), relative ) )
		return;

	if ( tree )
		workshop::shell_act ( made, workshop::action_line ( "tree_open" ).text ( "path", relative ) );
	else
		workshop::shell_act ( made, workshop::action_line ( "tree_set" ).text ( "path", made.planting.path ).text ( "field", field ).text ( "value", stock::path_join ( workshop::browsing_root ( *state.at.game ), relative ) ) );

}

void program::editing_graph_browse ( const doing_state& state, workshop::shell& made, os::window* shown ) {

	stock::text part = made.graphing.browse;
	stock::text relative;
	stock::writer line;
	const models::wire_node* node = models::wires_find ( made.graphing.graph, made.graphing.picked );
	bool code = part == "file" && node && node->kind == "function";
	bool graph = !( part == "picture" ) && !code;

	made.graphing.browse = stock::text ( );

	if ( !editing_pick_inside ( state, made, shown, graph ? "Pick a material graph" : code ? "Pick shader code" : "Pick a picture", graph ? "Material graphs" : code ? "Shader code" : "Pictures and films", graph ? "*.wires" : code ? "*.shade" : content::kinds_patterns_of ( content::asset_kind::PICTURE, content::asset_kind::FILM ).get ( ), relative ) )
		return;

	if ( part == "path" )
		line.add ( "graph_open path=" );
	else
		line.add ( "graph_set path=" ).add ( workshop::actions_quoted ( made.graphing.path ) ).add ( " node=" ).natural ( made.graphing.picked ).add ( " part=" ).add ( part ).add ( " value=" );

	workshop::shell_act ( made, line.add ( workshop::actions_quoted ( relative ) ).get ( ) );

}

void program::editing_maker_browse ( workshop::shell& made, os::window* shown, const stock::text& kind ) {

	stock::list < stock::text > picked;

	if ( !os::dialog_supported ( ) )
		workshop::shell_say ( made, "type the path in the field; there is no file dialog here" );
	else if ( shown && os::dialog_pick ( shown, "Pick the program", stock::text ( ), "Programs", MAKERS_PROGRAMS, false, picked ) )
		workshop::shell_act ( made, workshop::action_line ( "program_set" ).text ( "kind", kind ).text ( "path", stock::path_normalize ( picked [ 0 ] ) ) );

}

void program::editing_keys_browse ( workshop::shell& made, os::window* shown, bool import ) {

	stock::list < stock::text > picked;
	stock::text folder;

	if ( !shown || !os::dialog_supported ( ) ) {

		made.console_wants = stock::text ( import ? "shortcut_import path=" : "shortcut_export path=" );
		workshop::shell_show ( made, workshop::dock_view::CONSOLE );

		return;

	}

	if ( import ) {

		if ( os::dialog_pick ( shown, "Import shortcuts", folder, "Shortcuts", "*.lines", false, picked ) && !picked.empty ( ) )
			workshop::shell_act ( made, workshop::action_line ( "shortcut_import" ).text ( "path", picked [ 0 ] ) );

		return;

	}

	if ( os::dialog_pick_folder ( shown, "Pick the folder to export the shortcuts to", folder, folder ) )
		workshop::shell_act ( made, workshop::action_line ( "shortcut_export" ).text ( "path", folder ) );

}

void program::editing_texts_browse ( workshop::shell& made, os::window* shown, const stock::text& wanted ) {

	stock::list < stock::text > picked;
	stock::text folder;
	bool import = wanted == "import";

	if ( !shown || !os::dialog_supported ( ) ) {

		made.console_wants = stock::text ( import ? "strings_import path=" : "strings_export path=" );
		workshop::shell_show ( made, workshop::dock_view::CONSOLE );

		return;

	}

	if ( import ) {

		if ( os::dialog_pick ( shown, "Import texts", folder, "Translations", "*.po;*.xliff;*.xlf;*.csv", false, picked ) && !picked.empty ( ) )
			workshop::shell_act ( made, workshop::action_line ( "strings_import" ).text ( "path", picked [ 0 ] ) );

		return;

	}

	int32_t dot = wanted.find ( "." );

	if ( dot >= 0 && os::dialog_pick_folder ( shown, "Pick the folder to export the texts to", folder, folder ) )
		workshop::shell_act ( made, workshop::action_line ( "strings_export" ).text ( "path", stock::path_join ( folder, wanted ) ).text ( "language", wanted.part ( 0, dot ) ) );

}

void program::editing_settings_browse ( doing_state& state, workshop::shell& made, os::window* shown ) {

	stock::text field = made.settings_browse;
	stock::list < stock::text > picked;
	stock::text chosen;
	stock::text relative;

	made.settings_browse = stock::text ( );

	if ( field.starts ( MAKERS_BROWSE ) ) {

		editing_maker_browse ( made, shown, field.part ( stock::length ( MAKERS_BROWSE ), field.size ( ) - stock::length ( MAKERS_BROWSE ) ) );

		return;

	}

	if ( field.starts ( KEYING_BROWSE ) ) {

		editing_keys_browse ( made, shown, field == KEYING_BROWSE "import" );

		return;

	}

	if ( field.starts ( EXCHANGING_BROWSE ) ) {

		editing_texts_browse ( made, shown, field.part ( stock::length ( EXCHANGING_BROWSE ), field.size ( ) - stock::length ( EXCHANGING_BROWSE ) ) );

		return;

	}

	if ( !state.at.game )
		return;

	if ( !os::dialog_supported ( ) ) {

		workshop::shell_say ( made, "type the path in the field; there is no file dialog here" );

		return;

	}

	if ( field.starts ( INTRODUCING_BROWSE ) ) {

		stock::text place = field.part ( stock::length ( INTRODUCING_BROWSE ), field.size ( ) - stock::length ( INTRODUCING_BROWSE ) );

		if ( editing_pick_inside ( state, made, shown, "Pick a film", "Films", content::kinds_patterns_of ( content::asset_kind::FILM ).get ( ), relative ) )
			workshop::shell_act ( made, workshop::action_line ( "intro_set" ).text ( "path", relative ).text ( "at", place ) );

		return;

	}

	if ( field == "cache" || field == "vault" ) {

		if ( shown && os::dialog_pick_folder ( shown, field == "cache" ? "Pick the folder the team shares" : "Pick the folder large files are kept in", stock::text ( ), chosen ) )
			workshop::shell_act ( made, workshop::action_line ( "project_set" ).text ( "field", field ).text ( "value", stock::path_normalize ( chosen ) ) );

		return;

	}

	bool scene = field == "scene";
	bool actions = field == "actions";
	bool mixer = field == "mixer";
	const char* title = scene ? "Pick the scene" : actions ? "Pick the action file" : mixer ? "Pick the mixer file" : "Pick a file in the code's folder";
	const char* kinds = scene ? "Scenes" : actions ? "Action files" : mixer ? "Mixer files" : "C++ files";
	const char* pattern = scene ? "*.scene" : actions ? "*.actions" : mixer ? "*.mixer" : "*.cpp;*.h";

	if ( !shown || !os::dialog_pick ( shown, title, state.opened.folder, kinds, pattern, false, picked ) )
		return;

	chosen = stock::path_normalize ( field == "module" ? stock::path_parent ( picked [ 0 ] ) : picked [ 0 ] );

	stock::text home = stock::path_normalize ( state.opened.folder );
	stock::text above = stock::path_parent ( home );

	if ( stock::path_within ( chosen, home, relative ) )
		chosen = relative;
	else if ( stock::path_within ( chosen, above, relative ) )
		chosen = stock::text ( stock::writer ( ).add ( "../" ).add ( relative ).get ( ) );
	else if ( chosen == above )
		chosen = stock::text ( ".." );

	workshop::shell_act ( made, workshop::action_line ( "project_set" ).text ( "field", field ).text ( "value", chosen ) );

}

void program::editing_profile_browse ( doing_state& state, workshop::shell& made, os::window* shown ) {

	stock::list < stock::text > picked;
	stock::text folder = state.at.game ? state.opened.folder : stock::text ( );

	if ( !shown || !os::dialog_supported ( ) ) {

		made.console_wants = stock::text ( "profiler_open file=" );
		workshop::shell_show ( made, workshop::dock_view::CONSOLE );

		return;

	}

	if ( os::dialog_pick ( shown, "Open a profile capture", folder, "Profile captures", "*.profile", false, picked ) && !picked.empty ( ) )
		workshop::shell_act ( made, workshop::action_line ( "profiler_open" ).text ( "file", picked [ 0 ] ) );

}

void program::editing_recovery ( doing_state& state, workshop::shell& made ) {

	made.recovery.folder = state.at.game ? workshop::recovering_folder ( workshop::browsing_root ( *state.at.game ) ) : stock::text ( );
	made.recovery.mark = -1;
	workshop::recovering_find ( made.recovery.folder, made.recovery.files );

	if ( made.recovery.files.empty ( ) )
		return;

	workshop::shell_show ( made, workshop::dock_view::CODE );
	workshop::shell_say ( made, "found changes that were not saved when Lathe last closed; the Code view offers them back" );

}

void program::editing_built ( doing_state& state, workshop::shell& made ) {

	editing_tables_say ( state, made );

	if ( state.module_folder.empty ( ) && state.built.items.empty ( ) && !state.built_fine )
		return;

	stock::text name = !state.opened.name.empty ( ) ? state.opened.name : stock::path_name ( state.module_folder );

	workshop::shell_built ( made, state.built );

	code::toolset tools;

	if ( state.live && !state.live->modules.empty ( ) && code::tools_find ( code::tool_places_here ( nullptr ), tools ) ) {

		made.code.check_asked = state.live->modules [ 0 ]->request;
		made.code.check_clang = tools.clang;

	}

	workshop::views_output_build ( made, name, state.built_fine, state.built, state.built_took );

}

void program::editing_recent ( doing_state& state, workshop::shell& made, const stock::text& recent, bool remember ) {

	made.hub_recent = recent;
	made.hub_offset = os::calendar_offset ( );
	state.at.recent = recent;

	if ( remember && !recent.empty ( ) && state.at.game )
		workshop::hub_remember ( recent, state.opened.file );

	workshop::hub_find ( recent, made.hub_entries );

}

stock::text program::editing_recent_file ( const stock::list < stock::text >& arguments, bool window ) {

	const char* given = option_value ( arguments, "--recent" );
	stock::text found;

	if ( given )
		return stock::text ( given );

	if ( window && workshop::hub_recent_file ( found ) )
		return found;

	return stock::text ( );

}

void program::editing_start_page ( workshop::shell& made ) {

	stock::text sdk;

	made.hub = true;
	made.hub_search = stock::text ( );
	made.hub_offset = os::calendar_offset ( );
	made.menu = SHELL_MENU_NONE;
	workshop::hub_find ( made.hub_recent, made.hub_entries );

	if ( made.hub_folder.empty ( ) && !workshop::starter_default_folder ( made.hub_folder ) ) {

		code::build_sdk_folder ( sdk );
		made.hub_folder = stock::path_join ( stock::path_parent ( stock::path_parent ( sdk ) ), "projects" );

	}

	workshop::stowing_list ( stock::path_join ( made.hub_folder, STOWING_FOLDER ), made.hub_starters );

	if ( made.hub_kit >= KITS_COUNT + made.hub_starters.count ( ) )
		made.hub_kit = 0;

	made.status = stock::text ( made.at && made.at->game ? "Pick another project, or go back to the open one" : "Pick a project, or make a new one" );

}

bool program::editing_keep_scene ( doing_state& state, workshop::shell& made ) {

	if ( made.leaving.saving && state.at.doc && state.file.empty ( ) ) {

		stock::text path = code::build_absolute ( stock::path_join ( state.opened.folder, "untitled.scene" ) );

		for ( int32_t i = 2; os::file_exists ( path ); i++ )
			path = code::build_absolute ( stock::path_join ( state.opened.folder, stock::writer ( ).add ( "untitled " ).number ( i ).add ( ".scene" ).get ( ) ) );

		state.file = path;
		state.doc.name = path;

	}

	made.leaving.saving = false;
	made.leaving.problem = stock::text ( );
	doing_save ( state, made.leaving.problem );

	return !state.at.doc || !workshop::journal_dirty ( state.doc );

}

bool program::editing_open_choice ( doing_state& state, workshop::shell& made ) {

	stock::list < stock::text > arguments;
	stock::writer out;
	stock::text chosen = made.hub_choice;
	stock::text file;
	stock::text problem;
	workshop::project found;

	made.hub_choice = stock::text ( );

	if ( !workshop::project_locate ( chosen, file, problem ) || !workshop::project_open ( file, found, problem ) ) {

		workshop::shell_say ( made, problem.get ( ) );
		made.status_wrong = true;

		return false;

	}

	if ( state.at.game && found.file == state.opened.file ) {

		made.hub = false;
		workshop::shell_say ( made, stock::text ( stock::writer ( ).add ( found.name ).add ( " is open" ).get ( ) ).get ( ) );

		return false;

	}

	if ( state.at.game || state.at.doc ) {

		editing_keep_scene ( state, made );

		if ( !workshop::shell_ask_leave ( made, SHELL_LEAVE_PROJECT, -1, found.file ) || !workshop::shell_leave_project ( made ) )
			return false;

		doing_reset ( state );

	}

	arguments.push ( stock::text ( "lathe" ) );
	arguments.push ( stock::text ( "--editor" ) );
	arguments.push ( stock::text ( "--project" ) );
	arguments.push ( found.file );

	const fonts::face* font = made.font;
	workshop::dock_layout kept = made.layout;
	int32_t theme = made.theme_mode;

	if ( !doing_project ( state, arguments, nullptr, "editor", out ) ) {

		int32_t end = 0;

		while ( end < out.size ( ) && out.get ( ) [ end ] != '\n' )
			end++;

		workshop::views_output_build ( made, found.name, false, state.built, state.built_took );
		doing_reset ( state );
		workshop::shell_start ( made, nullptr, state.registry, state.at, font, made.dark );
		made.layout = kept;
		made.theme_mode = theme;
		editing_start_page ( made );
		workshop::shell_say ( made, stock::text ( out.get ( ), end ).get ( ) );
		made.status_wrong = true;

		return false;

	}

	stock::writer why;
	stock::text actions = workshop::project_path ( state.opened, state.opened.actions );

	if ( !state.at.shortcuts.empty ( ) )
		workshop::keying_load ( state.registry, state.at.shortcuts );

	workshop::shell_start ( made, state.at.doc, state.registry, state.at, font, made.dark );
	made.layout = kept;
	made.theme_mode = theme;
	made.hub = false;

	if ( !actions.empty ( ) && !editing_controls ( made, actions.get ( ), why ) )
		workshop::shell_say ( made, why.get ( ) );

	made.modules.clear ( );
	code::live_entries ( *state.live, LIVE_NONE, nullptr, made.modules );
	made.authoring_host = &state.live->host;
	made.authoring_plan = &state.plan;
	editing_built ( state, made );
	workshop::shell_say ( made, stock::text ( stock::writer ( ).add ( "opened " ).add ( state.opened.name ).get ( ) ).get ( ) );

	return true;

}

void program::editing_pick_project ( doing_state& state, workshop::shell& made, os::window* shown ) {

	stock::list < stock::text > picked;
	stock::text folder = state.at.game ? stock::path_parent ( workshop::browsing_root ( *state.at.game ) ) : made.hub_folder;

	if ( !os::dialog_supported ( ) ) {

		if ( !made.hub )
			made.start_wanted = true;

		workshop::shell_say ( made, "type a project's file or folder in the start page's search field and press Enter" );

		return;

	}

	if ( shown && os::dialog_pick ( shown, "Open project", folder, "Lathe projects", "*.lathe", false, picked ) )
		made.hub_choice = picked [ 0 ];

}

bool program::editing_watch ( doing_state& state, code::live_watch& watch ) {

	code::toolset tools;

	state.at.build = nullptr;
	state.at.build_given = nullptr;

	if ( !state.live || state.live->modules.empty ( ) || state.module_folder.empty ( ) || !code::tools_find ( code::tool_places_here ( nullptr ), tools ) )
		return false;

	if ( !code::watch_start ( watch, tools, state.live->modules [ 0 ]->request, state.module_folder ) )
		return false;

	state.at.build = editing_build;
	state.at.build_given = &watch;

	return true;

}

bool program::editing_build ( void* given, bool fresh, stock::text& why ) {

	code::watch_force ( *static_cast < code::live_watch* > ( given ), fresh );

	return true;

}

void program::editing_assets ( doing_state& state, workshop::shell& made, graphics::canvas& paint, outposts& posts, os::folder_watch& watch, stock::text& root ) {

	stock::text wanted = made.at && made.at->game ? workshop::browsing_root ( *made.at->game ) : stock::text ( );

	if ( !( wanted == root ) ) {

		watch.stop ( );
		root = wanted;

		if ( !root.empty ( ) )
			watch.start ( root );

	}

	stock::list < os::watch_event > changes;
	stock::list < stock::text > reload;

	if ( !watch.watching ( ) || watch.poll ( changes ) != os::file_error::NONE || ( changes.empty ( ) && made.defaults_changed.empty ( ) && !workshop::shell_taught_waits ( made ) ) )
		return;

	for ( const os::watch_event& one : changes ) {

		stock::text path = stock::path_join ( root, one.path );

		play::perusing_forget ( made.play.keeping.files, path );
		workshop::networking_forget ( made.network, path );

	}

	workshop::shell_files_changed ( made, root, changes, reload );
	editing_tables_gone ( state, made, changes );
	workshop::shell_defaults_changed ( made, reload );
	workshop::shell_taught_changed ( made, reload );

	int32_t done = 0;
	stock::text first;

	for ( const stock::text& one : reload ) {

		animation::shelf_forget ( one.get ( ) );
		play::forming_forget ( one.get ( ) );
		play::taking_forget ( one.get ( ) );
		content::holding_again ( one );
		play::perusing_forget ( made.play.keeping.files, one );
		play::graining_forget ( one );
		play::carving_forget ( one );
		play::tilework_forget ( one );
		play::casting_forget ( one );
		play::cel_forget ( one );

		bool heard = play::hearing_reload ( made.play.playing ? made.play.hearing : made.trying.hearing, one );
		bool shown = play::screening_reload ( made.play.films, one );
		bool rows = editing_tables ( state, made, workshop::querying_relative ( root, one ) );

		bool pictured = graphics::canvas_reload ( paint, one ) > 0;
		bool apart = outposts_reload ( posts, one ) > 0;

		if ( !pictured && !apart && !heard && !shown && !rows )
			continue;

		if ( done == 0 )
			first = stock::path_name ( one );

		done++;

	}

	if ( done == 1 )
		workshop::shell_say ( made, stock::text ( stock::writer ( ).add ( "reloaded " ).add ( first ).get ( ) ).get ( ) );
	else if ( done > 1 )
		workshop::shell_say ( made, stock::text ( stock::writer ( ).add ( "reloaded " ).number ( done ).add ( " files" ).get ( ) ).get ( ) );

}

bool program::editing_tables ( doing_state& state, workshop::shell& made, const stock::text& path ) {

	if ( !state.game || !play::enrolling_reads ( *state.game, path ) )
		return false;

	bool fine = doing_tables ( state, path );

	editing_tables_say ( state, made );

	if ( made.play.playing && made.play.in )
		world::assets_share ( *state.game, *made.play.in );

	workshop::networking_share ( made.network, *state.game );

	return fine;

}

void program::editing_tables_gone ( doing_state& state, workshop::shell& made, const stock::list < os::watch_event >& changes ) {

	for ( const os::watch_event& one : changes ) {

		if ( one.change == os::watch_change::REMOVED )
			editing_tables ( state, made, stock::path_normalize ( one.path ) );

		if ( one.change == os::watch_change::RENAMED )
			editing_tables ( state, made, stock::path_normalize ( one.old_path ) );

	}

}

void program::editing_tables_say ( const doing_state& state, workshop::shell& made ) {

	for ( const play::enroll_note& one : state.tables )
		workshop::shell_say ( made, doing_table_said ( one ).get ( ) );

	if ( !state.tables.empty ( ) )
		made.status_wrong = state.tables.back ( ).failed;

}

void program::editing_swap ( doing_state& state, workshop::shell& made, code::live_watch& watch ) {

	bool fine = false;
	stock::text library;
	code::problems report;
	int64_t took = 0;

	if ( !code::watch_take ( watch, fine, library, report, took ) )
		return;

	workshop::views_output_build ( made, !state.opened.name.empty ( ) ? state.opened.name : stock::path_name ( state.module_folder ), fine, report, took );

	if ( !fine ) {

		stock::writer said;
		stock::writer all;

		code::problems_write ( report, all );

		int32_t end = 0;

		while ( end < all.size ( ) && all.get ( ) [ end ] != '\n' )
			end++;

		said.add ( "the change did not build, so the old code keeps running: " ).add ( all.get ( ), end );
		workshop::shell_say ( made, stock::text ( said.get ( ), said.size ( ) ).get ( ) );
		workshop::shell_built ( made, report );
		made.errors.picked = report.items.empty ( ) ? -1 : 0;
		code::watch_done ( watch );

		return;

	}

	if ( !code::live_swap ( *state.live, 0, library ) ) {

		workshop::shell_say ( made, state.live->problem.get ( ) );
		code::watch_done ( watch );

		return;

	}

	stock::text why;
	bool playing = made.play.playing;

	doing_tables ( state, stock::text ( ) );
	editing_tables_say ( state, made );

	if ( playing && made.play.in )
		world::assets_share ( *state.game, *made.play.in );

	workshop::shell_built ( made, report );
	made.errors.picked = report.items.empty ( ) ? -1 : 0;
	made.code.indexed = false;
	made.modules.clear ( );
	code::live_entries ( *state.live, LIVE_NONE, nullptr, made.modules );

	if ( workshop::errands_follow ( state.registry, why ) && !state.at.shortcuts.empty ( ) )
		workshop::keying_load ( state.registry, state.at.shortcuts );

	if ( !why.empty ( ) )
		workshop::shell_say ( made, why.get ( ) );

	bool online = made.network.running;

	if ( playing && !( online ? workshop::networking_again ( made.network, *made.doc->in, made.modules, why ) : play::play_swap ( made.play, made.modules, why ) ) ) {

		workshop::shell_capture ( made, false );
		play::play_stop ( made.play );
		made.at->playing = false;

	}

	code::live_settle ( *state.live, true );

	stock::writer said;
	stock::text left = workshop::retaining_words ( *state.game );

	said.add ( "built in " ).number ( took / 1000000 ).add ( " ms; the new code runs" );

	if ( playing )
		said.add ( made.play.playing ? online ? ", and the networked game started again with it" : ", and the game plays on with everything kept" : stock::text ( stock::writer ( ).add ( ", but the game stopped: " ).add ( why ).get ( ) ).get ( ) );

	if ( !left.empty ( ) )
		said.add ( "; " ).add ( left );

	workshop::shell_say ( made, stock::text ( said.get ( ), said.size ( ) ).get ( ) );
	code::watch_done ( watch );

	const workshop::starter_kit* player = made.player_wanted.empty ( ) ? nullptr : workshop::kits_find ( made.player_wanted );

	if ( player && made.doc && !made.play.playing && workshop::enlisting_known ( *made.doc, *player ) ) {

		stock::text kind = stock::move ( made.player_wanted );

		made.player_wanted = stock::text ( );
		workshop::shell_act ( made, workshop::action_line ( "player_place" ).text ( "kind", kind ) );

	}

}

bool program::editing_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	editing_picture& picture = *static_cast < editing_picture* > ( given );

	paint.pictures.patient = true;

	if ( picture.area )
		outposts_paint ( *picture.made, *picture.area, paint );
	else
		editing_paint ( *picture.made, paint );

	return true;

}

void program::editing_packs ( const workshop::shell& made, graphics::pack_crew& packs ) {

	graphics::packs_stop ( packs );

	if ( made.at && made.at->game && !made.at->game->file.empty ( ) )
		graphics::packs_start ( packs, stock::path_join ( workshop::browsing_root ( *made.at->game ), PACKS_FOLDER ), made.at->game->pictures, stock::max ( os::processor_count ( ) - 2, 1 ) );

}

void program::editing_paint ( workshop::shell& made, graphics::canvas& paint ) {

	tools::mark_scope painting ( "paint", tools::mark_group::EDITOR );
	float factor = workshop::shell_scale ( made );
	const float scale [ 6 ] = { factor, 0.0f, 0.0f, factor, 0.0f, 0.0f };

	if ( made.at && made.at->game && !made.at->game->file.empty ( ) && paint.content_root.empty ( ) )
		paint.content_root = workshop::browsing_root ( *made.at->game );

	animation::shelf_root ( paint.content_root );
	play::keeping_frame ( );
	editing_scans ( made, paint );

	graphics::canvas_transform_push ( paint, scale );
	gui::paint_all ( made.ui, paint );
	graphics::canvas_transform_pop ( paint );

}

void program::editing_scans ( workshop::shell& made, graphics::canvas& paint ) {

	stock::list < graphics::splat_item > placed;

	if ( made.doc && made.doc->in )
		play::splats_gather ( *made.doc->in, { }, LATHE_LAYERS_ALL, placed );

	if ( !placed.empty ( ) ) {

		paint.meshes.content_root = paint.content_root;
		paint.meshes.priming = paint.priming;

	}

	for ( const graphics::splat_item& one : placed )
		graphics::stowing_ask ( paint.meshes, one.file );

	if ( !paint.meshes.splats )
		return;

	os::lock_hold held ( paint.meshes.splats->guard );

	for ( const graphics::splat_file* one : paint.meshes.splats->files ) {

		int32_t at = 0;

		if ( one->step != graphics::splat_step::READ && one->step != graphics::splat_step::SENT )
			continue;

		while ( at < made.scans.count ( ) && !( made.scans [ at ].file == one->path ) )
			at++;

		if ( at == made.scans.count ( ) )
			made.scans.push ( workshop::scan_seen ( ) );

		made.scans [ at ] = { one->path, one->cloud.low, one->cloud.high, one->count };

	}

}

void program::editing_tell ( workshop::shell& made, graphics::canvas& paint ) {

	stock::text said;

	while ( graphics::notes_next ( paint.meshes.said, said ) )
		workshop::shell_say ( made, said.get ( ) );

}

void program::editing_draw ( workshop::shell& made, graphics::canvas& paint, gpu::device on, gpu::commands list, gpu::texture into, int32_t width, int32_t height ) {

	graphics::canvas_begin ( paint, width, height );
	editing_paint ( made, paint );
	graphics::canvas_upload ( paint, list );
	graphics::showing_draw ( paint, list, into, gui::style_color ( made.look, gui::tone::BACKGROUND ), "editor" );

}

void program::editing_settle_frames ( workshop::shell& made, int32_t width, int32_t height ) {

	gui::pointer_state away;

	for ( int32_t i = 0; i < 2; i++ )
		workshop::shell_frame ( made, static_cast < float > ( width ) / made.zoom, static_cast < float > ( height ) / made.zoom, away );

}

void program::editing_carry ( doing_state& state, workshop::shell& made, float width, float height, const char* carry ) {

	if ( !carry || !state.at.game || !made.scene_drop.seen || !made.tree_drop.seen )
		return;

	gui::pointer_state held;

	held.inside = true;
	held.down = true;
	held.x = made.tree_drop.x + made.look.space;
	held.y = made.tree_drop.y + made.tree_drop.height - made.look.space;
	workshop::shell_frame ( made, width, height, held );
	made.carrying = workshop::file_carry ( );
	made.carrying.path = stock::path_join ( workshop::browsing_root ( *state.at.game ), stock::text ( carry ) );
	made.carrying.moving = true;
	held.x = made.scene_drop.x + made.scene_drop.width * 0.5f;
	held.y = made.scene_drop.y + made.scene_drop.height * 0.5f;
	workshop::shell_frame ( made, width, height, held );
	workshop::shell_frame ( made, width, height, held );

}

void program::editing_profile_frames ( workshop::shell& made, int32_t width, int32_t height, int32_t frames ) {

	gpu::device_options options;
	gui::pointer_state away;
	stock::text why;
	graphics::canvas paint;
	gpu::texture_desc wanted;
	bool paused = made.play.paused;

	options.overlays_off = true;

	gpu::device on = gpu::device_open ( options, why );

	if ( !gpu::device_valid ( on ) ) {

		options.backend = gpu::backend_kind::REFERENCE;
		on = gpu::device_open ( options, why );

	}

	if ( !gpu::device_valid ( on ) )
		return;

	wanted.width = width;
	wanted.height = height;
	wanted.uses = GPU_TEXTURE_COLOR_TARGET;
	wanted.name = "profiled frame";

	gpu::texture target = gpu::texture_make ( on, wanted );

	if ( target.value == 0 || !graphics::canvas_start ( paint, on, gpu::format::RGBA8_UNORM ) ) {

		gpu::texture_destroy ( on, target );
		gpu::device_close ( on );

		return;

	}

	made.play.paused = false;
	workshop::shell_act ( made, workshop::action_line ( "profiler_record" ).number ( "frames", frames ) );

	editing_spent spent;

	for ( int32_t i = 0; i < frames + 2; i++ ) {

		uint64_t ended = 0;
		int64_t draws = 0;
		int64_t triangles = 0;
		int64_t began = os::clock_now ( );

		gpu::frame_counts ( on, ended, draws, triangles );
		workshop::shell_profile_frame ( made, draws, triangles, ended );

		if ( made.play.playing )
			workshop::shell_play_ticks ( made, 1 );

		int64_t played = os::clock_now ( );

		gpu::frame_begin ( on );

		int64_t building = os::clock_now ( );

		workshop::profiling_gpu ( made.profiling, on );
		workshop::shell_frame ( made, static_cast < float > ( width ) / made.zoom, static_cast < float > ( height ) / made.zoom, away );

		int64_t drawing = os::clock_now ( );
		gpu::commands list = gpu::commands_begin ( on );

		editing_draw ( made, paint, on, list, target, width, height );
		gpu::commands_submit ( on, list );

		int64_t drawn = os::clock_now ( );

		gpu::frame_end ( on );

		if ( i < 2 )
			continue;

		spent.playing += played - began;
		spent.building += drawing - building;
		spent.drawing += drawn - drawing;
		spent.slowest = stock::max ( spent.slowest, played - began + drawn - building );

	}

	editing_say_spent ( spent, frames );

	workshop::shell_act ( made, "profiler_pause" );
	made.play.paused = paused;
	workshop::stilling_rest ( made.still );
	workshop::stilling_drop ( made.still, on );
	graphics::canvas_stop ( paint );
	gpu::texture_destroy ( on, target );
	gpu::device_close ( on );

	int32_t count = tools::capture_count ( made.profiling.capture );

	if ( count > 3 )
		workshop::shell_act ( made, workshop::action_line ( "profiler_pick" ).natural ( "frame", tools::capture_at ( made.profiling.capture, count - 3 )->number ) );

	editing_settle_frames ( made, width, height );

}

void program::editing_say_spent ( const editing_spent& spent, int32_t frames ) {

	stock::writer said;
	double share = 1.0 / ( 1.0e6 * static_cast < double > ( stock::max ( frames, 1 ) ) );

	said.number ( frames ).add ( " frames, processor time a frame: play " ).fixed ( static_cast < double > ( spent.playing ) * share, 3 );
	said.add ( " ms, interface " ).fixed ( static_cast < double > ( spent.building ) * share, 3 ).add ( " ms, drawing " ).fixed ( static_cast < double > ( spent.drawing ) * share, 3 );
	said.add ( " ms, slowest frame " ).fixed ( static_cast < double > ( spent.slowest ) / 1.0e6, 3 ).add ( " ms\n" );
	os::console_write ( said.get ( ), said.size ( ) );

}

void program::editing_settle_files ( workshop::shell& made, int64_t until ) {

	while ( ( made.intake.busy || !made.intake.waiting.empty ( ) ) && os::clock_now ( ) < until ) {

		workshop::shell_intake ( made );
		os::clock_rest ( EDITING_SHOT_REST );

	}

}

int32_t program::editing_shot ( doing_state& state, workshop::shell& made, const char* path, int32_t width, int32_t height, bool reference, const char* carry, int32_t profile ) {

	gpu::device_options options;
	stock::text why;
	stock::writer out;
	stock::list < uint8_t > pixels;

	options.overlays_off = true;
	options.backend = reference ? gpu::backend_kind::REFERENCE : gpu::backend_kind::VULKAN;

	editing_settle_frames ( made, width, height );

	int64_t until = os::clock_now ( ) + EDITING_SHOT_SETTLE;

	editing_settle_files ( made, until );

	while ( made.analysis.busy && os::clock_now ( ) < until ) {

		workshop::shell_analyzed ( made );
		os::clock_rest ( EDITING_SHOT_REST );

	}

	made.tuning.read_for = stock::text ( );
	editing_settle_frames ( made, width, height );

	for ( int32_t round = 0; round < 3 && ( made.changes.job_kind != VERSIONING_JOB_NONE || !made.changes.queue.empty ( ) ); round++ ) {

		while ( ( made.changes.job_kind != VERSIONING_JOB_NONE || !made.changes.queue.empty ( ) ) && os::clock_now ( ) < until ) {

			workshop::versioning_poll ( made.changes );
			os::clock_rest ( EDITING_SHOT_REST );

		}

		editing_settle_frames ( made, width, height );

	}

	editing_carry ( state, made, static_cast < float > ( width ) / made.zoom, static_cast < float > ( height ) / made.zoom, carry );

	if ( profile > 0 )
		editing_profile_frames ( made, width, height, profile );

	gpu::device on = gpu::device_open ( options, why );
	const float* clear = gui::style_color ( made.look, gui::tone::BACKGROUND );
	editing_picture picture;
	bool drawn = false;

	picture.made = &made;

	if ( gpu::device_valid ( on ) && ( workshop::dock_is_shown ( made.layout, static_cast < int32_t > ( workshop::dock_view::INTERFACE ) ) || workshop::dock_is_shown ( made.layout, static_cast < int32_t > ( workshop::dock_view::VIEWER ) ) ) ) {

		graphics::offscreen_draw ( on, width, height, clear, editing_fill, &picture, pixels, why );
		editing_settle_frames ( made, width, height );

	}

	int64_t traced_until = os::clock_now ( ) + EDITING_STILL_MOST;

	while ( gpu::device_valid ( on ) && made.still.on && !graphics::developing_done ( made.still.order ) && os::clock_now ( ) < traced_until ) {

		if ( !graphics::offscreen_draw ( on, width, height, clear, editing_fill, &picture, pixels, why ) )
			break;

		os::clock_rest ( EDITING_SHOT_REST );

	}

	if ( made.still.on )
		editing_settle_frames ( made, width, height );

	if ( made.audit ) {

		stock::list < gui::audit_note > notes;
		stock::writer said;

		gui::audit_run ( made.ui, notes );
		said.add ( "audit: " ).number ( notes.count ( ) ).add ( notes.count ( ) == 1 ? " note\n" : " notes\n" );

		for ( const gui::audit_note& note : notes ) {

			said.add ( "  " );
			gui::audit_write ( made.ui, note, said );
			said.letter ( '\n' );

		}

		os::console_write ( said.get ( ), said.size ( ) );

	}

	if ( gpu::device_valid ( on ) ) {

		drawn = graphics::offscreen_draw ( on, width, height, clear, editing_fill, &picture, pixels, why, OFFSCREEN_SETTLED );
		workshop::stilling_rest ( made.still );
		workshop::stilling_drop ( made.still, on );
		gpu::device_close ( on );

	}

	if ( !drawn || !capture_save ( path, width, height, pixels ) ) {

		out.add ( "the shot failed: " ).add ( why ).letter ( '\n' );
		os::console_write ( out.get ( ), out.size ( ) );

		return 1;

	}

	out.add ( "wrote " ).add ( path ).add ( ", " ).number ( width ).letter ( 'x' ).number ( height ).letter ( '\n' );
	os::console_write ( out.get ( ), out.size ( ) );

	return 0;

}

void program::editing_probe ( const workshop::shell& made, int64_t frame ) {

	const gui::pointer_state& pointer = made.ui.pointer;
	stock::writer said;

	said.add ( "frame " ).number ( frame ).add ( ": pointer " ).fixed ( pointer.x, 1 ).letter ( ' ' ).fixed ( pointer.y, 1 ).add ( pointer.inside ? " inside" : " outside" ).add ( pointer.down ? " down" : "" ).add ( ", focus " ).natural ( made.ui.focus ).add ( ", status \"" ).add ( made.status ).add ( "\"" );

	for ( const gui::node& one : made.ui.nodes )
		if ( one.hovered || one.pressed || one.focused )
			said.add ( "\n  " ).add ( one.hovered ? "hovered " : "" ).add ( one.pressed ? "pressed " : "" ).add ( one.focused ? "focused " : "" ).add ( "\"" ).add ( one.words ).add ( "\" glow " ).fixed ( one.glow, 2 ).add ( " at " ).fixed ( one.x, 0 ).letter ( ',' ).fixed ( one.y, 0 ).letter ( ' ' ).fixed ( one.width, 0 ).letter ( 'x' ).fixed ( one.height, 0 );

	said.letter ( '\n' );
	os::console_write ( said.get ( ), said.size ( ) );

}

bool program::editing_grab ( workshop::shell& made, gpu::device on, int32_t width, int32_t height, const stock::text& path ) {

	editing_picture picture;
	stock::list < uint8_t > pixels;
	stock::text why;
	stock::writer said;
	const float* clear = gui::style_color ( made.look, gui::tone::BACKGROUND );

	picture.made = &made;

	bool fine = width > 0 && height > 0 && graphics::offscreen_draw ( on, width, height, clear, editing_fill, &picture, pixels, why, OFFSCREEN_SETTLED ) && capture_save ( path.get ( ), width, height, pixels );

	if ( fine )
		said.add ( "grabbed " ).add ( path ).add ( ", " ).number ( width ).letter ( 'x' ).number ( height ).letter ( '\n' );
	else
		said.add ( "the grab failed: " ).add ( why ).letter ( '\n' );

	os::console_write ( said.get ( ), said.size ( ) );

	for ( int32_t i = 0; i < made.windows.count ( ) && fine; i++ ) {

		const workshop::shell_window& one = made.windows [ i ];
		float scale = workshop::shell_scale ( made );
		int32_t across = static_cast < int32_t > ( stock::round ( one.width * scale ) );
		int32_t down = static_cast < int32_t > ( stock::round ( one.height * scale ) );
		stock::text beside = stock::path_join ( stock::path_parent ( path ), stock::writer ( ).add ( stock::path_stem ( path ) ).add ( "-window-" ).natural ( one.key ).letter ( '.' ).add ( stock::path_extension ( path ) ).take ( ) );

		picture.area = &one;
		fine = graphics::offscreen_draw ( on, across, down, clear, editing_fill, &picture, pixels, why ) && capture_save ( beside.get ( ), across, down, pixels );

	}

	return fine;

}

int32_t program::editing_window ( doing_state& state, workshop::shell& made, int32_t frames, const char* feed_path, int32_t width, int32_t height, bool remembered ) {

	stock::text why;
	stock::text kept_path;
	stock::list < uint8_t > kept;
	gpu::device_options wanted;

	if ( frames <= 0 && gpu::keeping_path ( "Lathe", kept_path ) && gpu::keeping_read ( kept_path, kept ) )
		wanted.kept = &kept;

	gpu::device on = gpu::device_open ( wanted, why );

	if ( !gpu::device_valid ( on ) ) {

		stock::writer out;

		out.add ( "no GPU device: " ).add ( why ).letter ( '\n' );
		os::console_write ( out.get ( ), out.size ( ) );

		return 1;

	}

	os::window_options shape;

	shape.title = "Lathe";
	shape.width = width;
	shape.height = height;
	shape.activate = frames <= 0;
	shape.focusable = frames <= 0;
	shape.behind = frames > 0;
	shape.own_frame = true;

	window_frame placed;
	reopening_state reopening;
	stock::text frame_path;
	stock::list < os::monitor > monitors;

	if ( remembered && reopening_file ( frame_path ) && reopening_read ( frame_path, placed ) ) {

		os::monitors_list ( monitors );
		placed = reopening_fit ( placed, monitors );
		shape.x = placed.x;
		shape.y = placed.y;
		shape.width = placed.width;
		shape.height = placed.height;

	}

	os::window* shown = os::window_open ( shape );

	if ( shown && placed.maximized )
		os::window_maximize ( shown );

	reopening_start ( reopening, placed, made.layout, os::clock_now ( ) );

	os::window_native native = os::window_native_handle ( shown );
	stock::list < uint32_t > big_icon;
	stock::list < uint32_t > small_icon;
	bool framed_dark = !made.dark;
	preference_values preferred = preferring_of ( made );

	workshop::emblem_pixels ( EDITING_ICON_BIG, big_icon );
	workshop::emblem_pixels ( EDITING_ICON_SMALL, small_icon );
	os::window_set_icon ( shown, big_icon.data ( ), EDITING_ICON_BIG, small_icon.data ( ), EDITING_ICON_SMALL );
	made.own_frame = true;

	if ( frames <= 0 ) {

		made.ui.clipboard.read = editing_clipboard_read;
		made.ui.clipboard.write = editing_clipboard_write;
		made.ui.clipboard.select = editing_clipboard_select;
		made.ui.clipboard.selection = editing_clipboard_selection;
		made.ui.clipboard.given = shown;
		made.play.aloud = true;

	}

	gpu::surface_desc surface_wanted;

	surface_wanted.module = native.module;
	surface_wanted.window = native.handle;
	surface_wanted.mode = gpu::present_mode::MAILBOX;

	gpu::surface screen;
	graphics::canvas paint;
	editing_hands hands;
	gui::pointer_state& pointer = hands.pointer;
	editing_hdr hdr;
	stock::text settings;

	paint.pictures.background = frames <= 0;

	if ( frames > 0 )
		made.hdr_range = 0;

	if ( frames <= 0 && os::folder_settings ( "Lathe", settings ) == os::file_error::NONE ) {

		made.assistant.file = stock::path_join ( settings, ASSISTING_FILE );
		workshop::assisting_read ( made.assistant );

	}

	editing_hdr_facts ( made, shown );
	hdr.range = -1;

	bool quit = !editing_hdr_surface ( on, screen, surface_wanted, made, shown, hdr, paint );
	bool blind = quit;

	if ( blind ) {

		stock::text said ( "lathe: the graphics driver cannot draw in a window on this display\n" );

		os::console_error ( said.get ( ), said.size ( ) );

	}

	os::pad_reader pads;
	os::pad_readings read;
	graphics::pack_crew packs;
	graphics::prime_crew priming;
	bool primes = frames <= 0 && graphics::priming_start ( priming );

	made.surfacing.bench.apart = primes;
	made.graphing.bench.apart = primes;

	code::live_watch watch;
	bool watching = frames <= 0 && editing_watch ( state, watch );

	if ( frames <= 0 && made.play.controlled )
		os::pads_reading_start ( pads );

	editing_recovery ( state, made );

	if ( frames <= 0 )
		editing_packs ( made, packs );

	os::folder_watch assets_watch;
	stock::text assets_root;
	hail_door door;
	stock::text hails;

	if ( frames <= 0 && hailing_folder ( hails ) && !hailing_open ( door, hails, editing_project_path ( state ), why ) )
		workshop::shell_say ( made, why.get ( ) );

	int64_t drawn = 0;
	int64_t save_after = 0;
	stock::text save_failed;
	int64_t previous = os::clock_now ( );
	int64_t paced = previous;
	int64_t waiting = 0;
	int32_t cursor = SHELL_CURSOR_ARROW;
	stock::list < feed_step > feed;
	int32_t feed_x = 0;
	int32_t feed_y = 0;
	int32_t last_width = 0;
	int32_t last_height = 0;

	made.dpi = shown ? shown->scale : 1.0f;

	outposts posts;
	uint32_t feed_key = 0;

	if ( feed_path && !feeding_read ( stock::text ( feed_path ), feed, why ) ) {

		stock::writer said;

		said.add ( why ).letter ( '\n' );
		os::console_write ( said.get ( ), said.size ( ) );
		quit = true;

	}

	while ( !quit ) {

		uint64_t counted_frame = 0;
		int64_t counted_draws = 0;
		int64_t counted_triangles = 0;

		gpu::frame_counts ( on, counted_frame, counted_draws, counted_triangles );
		workshop::shell_profile_frame ( made, counted_draws, counted_triangles, counted_frame );

		for ( const feed_step& step : feed )
			if ( step.frame == drawn && step.kind == FEEDING_WINDOW )
				feed_key = static_cast < uint32_t > ( step.x );
			else if ( step.frame == drawn && step.kind != FEEDING_GRAB )
				feeding_push ( outposts_keyed ( posts, feed_key, shown ), step, feed_x, feed_y );

		bool pumping = tools::marks_on ( );

		if ( pumping )
			tools::marks_begin ( "window events", tools::mark_group::EDITOR );

		os::window_pump ( );

		os::event got;

		while ( os::event_next ( got ) ) {

			if ( !feed.empty ( ) && !got.fed && feeding_input ( got ) )
				continue;

			if ( outposts_event ( posts, made, shown, pointer.down || pointer.panning, got ) )
				continue;

			quit = editing_event ( made, outposts_focused ( posts, shown ), got, hands, hdr ) || quit;

		}

		if ( pumping )
			tools::marks_end ( );

		if ( quit )
			break;

		if ( made.profiling.browsing ) {

			made.profiling.browsing = false;

			if ( feed.empty ( ) )
				editing_profile_browse ( state, made, shown );

		}

		if ( made.import_asked ) {

			stock::list < stock::text > picked;

			made.import_asked = false;

			if ( shown && feed.empty ( ) && os::dialog_pick ( shown, "Import files", made.content.folder, "Everything Lathe imports", stock::writer ( ).add ( content::kinds_patterns ( ) ).add ( ";*" PARCELS_ENDING ).get ( ), true, picked ) )
				workshop::shell_dropped ( made, picked );

		}

		if ( made.export_asked && feed.empty ( ) )
			editing_export_browse ( state, made, shown );

		if ( made.script_asked ) {

			stock::list < stock::text > picked;

			made.script_asked = false;

			if ( shown && feed.empty ( ) && os::dialog_pick ( shown, "Run script", made.content.folder, "Scripts of editor actions", "*.steps", true, picked ) )
				for ( const stock::text& one : picked )
					workshop::shell_act ( made, workshop::action_line ( "script_run" ).text ( "path", one ) );

		}

		if ( !made.settings_browse.empty ( ) && feed.empty ( ) )
			editing_settings_browse ( state, made, shown );

		if ( made.ship_browse_asked != workshop::ship_browse::NONE && feed.empty ( ) )
			editing_ship_browse ( state, made, shown );

		if ( !made.mixing.browse.empty ( ) && feed.empty ( ) )
			editing_mixer_browse ( state, made, shown );

		if ( !made.tuning.browse.empty ( ) && feed.empty ( ) )
			editing_rule_browse ( state, made, shown );

		if ( !made.turning.browse.empty ( ) && feed.empty ( ) )
			editing_turned_browse ( state, made, shown );

		if ( !made.surfacing.browse.empty ( ) && feed.empty ( ) )
			editing_material_browse ( state, made, shown );

		if ( !made.planting.browse.empty ( ) && feed.empty ( ) )
			editing_tree_browse ( state, made, shown );

		if ( !made.graphing.browse.empty ( ) && feed.empty ( ) )
			editing_graph_browse ( state, made, shown );

		if ( made.animation.body_browse && feed.empty ( ) )
			editing_body_browse ( state, made, shown );

		if ( !made.animation.outfit_browse.empty ( ) && feed.empty ( ) )
			editing_outfit_browse ( state, made, shown );

		if ( made.project_asked ) {

			made.project_asked = false;

			if ( feed.empty ( ) )
				editing_pick_project ( state, made, shown );

		}

		if ( made.start_wanted ) {

			made.start_wanted = false;

			if ( !made.hub ) {

				if ( made.play.playing )
					workshop::shell_play ( made, false );

				workshop::shell_capture ( made, false );
				editing_start_page ( made );

			}

		}

		if ( hands.zoom_wheel != 0.0f && made.code.pointed ) {

			made.code_paint.text = workshop::inking_size ( made.code_paint.text + hands.zoom_wheel );
			made.code.reveal = true;
			hands.zoom_wheel = 0.0f;

		}

		for ( ; hands.zoom_wheel >= 1.0f; hands.zoom_wheel -= 1.0f )
			workshop::shell_act ( made, "zoom_in" );

		for ( ; hands.zoom_wheel <= -1.0f; hands.zoom_wheel += 1.0f )
			workshop::shell_act ( made, "zoom_out" );

		if ( !made.hub_choice.empty ( ) && editing_open_choice ( state, made ) ) {

			editing_recent ( state, made, made.hub_recent, true );
			hailing_project ( door, editing_project_path ( state ) );

			if ( watching )
				code::watch_stop ( watch );

			watching = frames <= 0 && editing_watch ( state, watch );
			editing_recovery ( state, made );

			if ( frames <= 0 )
				editing_packs ( made, packs );

			if ( frames <= 0 && made.play.controlled )
				os::pads_reading_start ( pads );

		}

		int64_t now = os::clock_now ( );
		os::window* near = outposts_focused ( posts, shown );
		os::window* playing = outposts_showing ( posts, made, static_cast < int32_t > ( workshop::dock_view::GAME ), shown );
		bool looks = frames <= 0 && feed.empty ( ) && workshop::shell_looks ( made );

		os::pads_reading_take ( pads, read );

		if ( made.captured )
			input::devices_sample ( near, read, now, made.held );

		if ( made.handset.touch )
			made.held.mouse [ static_cast < int32_t > ( os::mouse_button::LEFT ) ] = false;

		if ( made.play.playing )
			play::handling_settle ( workshop::shell_steered ( made ), now, made.held );

		if ( made.sensing.on ) {

			os::pads_reading_start ( pads );
			input::devices_sample ( near, read, now, made.sensing.seen );
			workshop::sensing_take ( made.sensing, now );
			made.sensing.on = false;

		}

		play::play_state& steered = workshop::shell_steered ( made );

		play::gripping_send ( steered.gripping, pads, made.held, !made.captured || !steered.playing || steered.paused, now );
		os::window_capture_mouse ( shown, looks && playing == shown );

		for ( outpost* one : posts.open )
			os::window_capture_mouse ( one->shown, looks && playing == one->shown );

		play::delays_read ( made.presses, made.held.changes, now );

		if ( watching )
			editing_swap ( state, made, watch );

		made.code.building = watching && code::watch_building ( watch );

		if ( frames <= 0 )
			editing_assets ( state, made, paint, posts, assets_watch, assets_root );

		stock::text outside;

		if ( frames <= 0 && !doing_look ( state, os::clock_now ( ), outside ) ) {

			workshop::shell_say ( made, outside.get ( ) );
			made.status_wrong = true;

		}

		if ( !state.adopted.empty ( ) ) {

			workshop::shell_say ( made, state.adopted.get ( ) );
			state.adopted = stock::text ( );

		}

		hailing_poll ( door, now, editing_hailed, &made );
		editing_advance ( made, now, feeding_elapsed ( !feed.empty ( ), play::timing_interval ( made.play.time ), now, previous ), frames > 0, waiting );
		previous = now;

		if ( hdr.range != made.hdr_range && !editing_hdr_surface ( on, screen, surface_wanted, made, shown, hdr, paint ) )
			break;

		outposts_follow ( posts, made, on, frames > 0 );
		made.desktop_x = shown ? shown->x : 0;
		made.desktop_y = shown ? shown->y : 0;

		int64_t drawing_from = os::clock_now ( );

		gpu::frame_begin ( on );
		workshop::profiling_gpu ( made.profiling, on );

		gpu::texture image = gpu::surface_acquire ( on, screen );

		if ( image.value != 0 || ( !posts.open.empty ( ) && last_width > 0 ) ) {

			int32_t width = image.value != 0 ? gpu::surface_width ( on, screen ) : last_width;
			int32_t height = image.value != 0 ? gpu::surface_height ( on, screen ) : last_height;
			gpu::commands list = gpu::commands_begin ( on );

			last_width = width;
			last_height = height;
			pointer.control = editing_held ( near, os::key::CONTROL_LEFT, os::key::CONTROL_RIGHT );
			pointer.alt = editing_held ( near, os::key::ALT_LEFT, os::key::ALT_RIGHT );
			pointer.shift = editing_held ( near, os::key::SHIFT_LEFT, os::key::SHIFT_RIGHT );
			pointer.letters = 0;
			pointer.time = feed.empty ( ) ? static_cast < double > ( now ) / 1.0e9 : 1.0 + static_cast < double > ( drawn ) / 60.0;

			for ( int32_t letter = 0; letter < 26 && made.ui.focus == 0 && !made.captured; letter++ )
				if ( os::key_down ( near, static_cast < os::key > ( static_cast < int32_t > ( os::key::A ) + letter ) ) )
					pointer.letters |= 1u << letter;

			gui::pointer_state seen = pointer;

			seen.x = pointer.x / workshop::shell_scale ( made );
			seen.y = pointer.y / workshop::shell_scale ( made );
			workshop::shell_frame ( made, static_cast < float > ( width ) / workshop::shell_scale ( made ), static_cast < float > ( height ) / workshop::shell_scale ( made ), seen );
			pointer.wheel = 0.0f;
			pointer.wheel_across = 0.0f;
			pointer.twice = false;
			pointer.middle = false;
			editing_settle ( pointer, hands.buttons );

			if ( made.window_closing && made.leaving.saving && !editing_keep_scene ( state, made ) ) {

				made.window_closing = false;
				workshop::shell_ask_leave ( made, SHELL_LEAVE_WINDOW, -1, stock::text ( ) );

			}

			editing_chrome ( made, shown, quit );

			if ( made.dark != framed_dark ) {

				framed_dark = made.dark;
				os::window_frame_look ( shown, made.dark, gui::style_color ( made.look, gui::tone::BORDER ) );

			}

			stock::text appearance;
			preference_values chosen = preferring_of ( made );

			if ( !( chosen == preferred ) && frames <= 0 && preferring_file ( appearance ) )
				preferring_keep ( appearance, chosen );

			preferred = chosen;

			if ( frames <= 0 && shown && reopening_settled ( reopening, remembered ? reopening_of ( *shown, reopening.seen ) : reopening.seen, made.layout, pointer.down, os::clock_now ( ) ) && !reopening_save ( reopening, !made.hub || made.doc, why ) )
				workshop::shell_say ( made, why.get ( ) );

			if ( made.cursor != cursor ) {

				cursor = made.cursor;
				os::window_set_cursor ( shown, outposts_cursor ( cursor ) );

			}

			if ( image.value != 0 ) {

				gpu::color_range range = gpu::surface_range ( on, screen );
				bool encoded = range != gpu::color_range::STANDARD && editing_hdr_frame ( on, hdr, gpu::surface_format ( on, screen ), width, height );

				paint.packs = &packs;
				paint.priming = primes ? &priming : nullptr;
				editing_draw ( made, paint, on, list, encoded ? hdr.picture : image, width, height );
				editing_tell ( made, paint );

				if ( encoded )
					graphics::encoding_draw ( hdr.encoder, list, hdr.picture, image, width, height, range, made.hdr_facts.white );

			}

			outposts_draw ( posts, made, on, list );

			for ( outpost* one : posts.open )
				editing_tell ( made, one->paint );

			gpu::commands_submit ( on, list );

		}

		bool presenting = tools::marks_on ( );

		if ( presenting )
			tools::marks_begin ( "present", tools::mark_group::EDITOR );

		gpu::frame_end ( on );

		if ( presenting )
			tools::marks_end ( );

		workshop::shell_act_later ( made );
		play::delays_picture ( made.presses, drawing_from, os::clock_now ( ) );

		if ( made.frame_cap > 0 && feed.empty ( ) ) {

			bool resting = tools::marks_on ( );

			if ( resting )
				tools::marks_begin ( "wait for the frame cap", tools::mark_group::WAIT );

			paced = workshop::pacing_next ( paced, os::clock_now ( ), made.frame_cap );
			os::clock_rest_until ( paced );

			if ( resting )
				tools::marks_end ( );

		} else {

			paced = os::clock_now ( );

		}

		for ( const feed_step& step : feed ) {

			if ( step.frame == drawn && step.kind == FEEDING_GRAB )
				editing_grab ( made, on, last_width, last_height, step.words );

			if ( step.frame == drawn && step.kind == FEEDING_PROBE )
				editing_probe ( made, drawn );

		}

		drawn++;

		stock::text saved;

		if ( drawn >= save_after && !doing_save ( state, saved ) ) {

			save_after = drawn + EDITING_SAVE_RETRY;

			if ( !( saved == save_failed ) )
				workshop::shell_say ( made, saved.get ( ) );

			save_failed = saved;
			made.leaving.problem = saved;

		} else if ( drawn >= save_after ) {

			save_failed = stock::text ( );
			made.leaving.problem = stock::text ( );

		}

		if ( frames > 0 && drawn >= frames )
			quit = true;

	}

	stock::text last;

	if ( remembered && shown ) {

		reopening.seen = reopening_of ( *shown, reopening.seen );
		reopening_save ( reopening, false, why );

	}

	if ( frames <= 0 && ( !made.hub || made.doc ) && workshop::arranging_last_file ( last ) && !workshop::arranging_keep ( last, made.layout, why ) ) {

		stock::writer said;

		said.add ( why ).letter ( '\n' );
		os::console_write ( said.get ( ), said.size ( ) );

	}

	workshop::assisting_end ( made.assistant, made.sharing, os::clock_now ( ) );
	workshop::sharing_finish ( made.sharing );
	state.at.build = nullptr;
	state.at.build_given = nullptr;
	code::watch_stop ( watch );
	os::pads_reading_stop ( pads );
	gpu::wait_idle ( on );
	graphics::packs_stop ( packs );
	graphics::priming_stop ( priming );
	workshop::compiling_stop ( made.surfacing.bench );
	workshop::compiling_stop ( made.graphing.bench );
	workshop::stilling_rest ( made.still );
	workshop::stilling_drop ( made.still, on );
	outposts_stop ( posts, on );
	graphics::canvas_stop ( paint );
	editing_hdr_stop ( on, hdr );

	if ( screen.value )
		gpu::surface_destroy ( on, screen );

	os::window_close ( shown );

	if ( !kept_path.empty ( ) && gpu::pipelines_made ( on ) > gpu::pipelines_found ( on ) )
		gpu::keeping_write ( on, kept_path );

	gpu::device_close ( on );
	content::holding_stop ( );

	return blind ? 1 : 0;

}

stock::text program::editing_project_path ( const doing_state& state ) {

	return state.opened.file.empty ( ) ? stock::text ( ) : code::build_absolute ( state.opened.file );

}

workshop::action_result program::editing_hailed ( void* given, const stock::text& line ) {

	workshop::shell& made = *static_cast < workshop::shell* > ( given );
	stock::text actor = made.at->actor;

	made.at->actor = stock::text ( "command line" );

	workshop::action_result done = workshop::shell_act ( made, line.get ( ) );

	made.at->actor = actor;

	return done;

}

bool program::editing_handled ( workshop::shell& made, const os::event& got ) {

	play::play_state& steered = workshop::shell_steered ( made );
	const float* fit = made.game_fit;
	os::event seen = got;
	bool starts = got.kind == os::event_kind::CONTACT_DOWN || got.kind == os::event_kind::MOUSE_DOWN;
	bool contact = got.kind >= os::event_kind::CONTACT_DOWN && got.kind <= os::event_kind::CONTACT_CANCELED;
	float x = contact ? got.touch.x : static_cast < float > ( got.x );
	float y = contact ? got.touch.y : static_cast < float > ( got.y );
	bool inside = x >= fit [ 0 ] && y >= fit [ 1 ] && x < fit [ 0 ] + fit [ 2 ] && y < fit [ 1 ] + fit [ 3 ];

	if ( starts && ( !inside || made.ui.popup_id != 0 || ( !contact && workshop::shell_looks ( made ) ) ) )
		return false;

	seen.touch.x = ( x - fit [ 0 ] ) / made.game_scale;
	seen.touch.y = ( y - fit [ 1 ] ) / made.game_scale;
	seen.x = static_cast < int32_t > ( seen.touch.x );
	seen.y = static_cast < int32_t > ( seen.touch.y );
	steered.handling.fingers.unit = made.handset.device == HANDSETS_NONE ? made.dpi / made.game_scale : workshop::handsets_of ( made.handset ).density;
	workshop::handsets_finger ( made.handset, seen );

	return play::handling_event ( steered, seen, false, made.held );

}

bool program::editing_event ( workshop::shell& made, const os::window* shown, const os::event& got, editing_hands& hands, editing_hdr& hdr ) {

	gui::pointer_state& pointer = hands.pointer;

	bool handled = made.play.playing && !made.previewing.active && editing_handled ( made, got );

	if ( made.captured && made.play.playing && !handled ) {

		input::stamps_note ( made.held.changes, got );
		play::interface_key ( made.previewing.active ? made.previewing.stage : made.play.stage, got );

	}

	if ( made.sensing.on )
		input::stamps_note ( made.sensing.seen.changes, got );

	if ( got.kind == os::event_kind::CLOSE_REQUESTED )
		return workshop::shell_ask_leave ( made, SHELL_LEAVE_WINDOW, -1, stock::text ( ) );

	if ( got.kind == os::event_kind::FOCUS_LOST && workshop::shell_looks ( made ) )
		workshop::shell_capture ( made, false );

	if ( got.kind == os::event_kind::APPEARANCE_CHANGED ) {

		made.system_light = os::appearance_light ( );

	} else if ( got.kind == os::event_kind::DPI_CHANGED || got.kind == os::event_kind::MONITOR_CHANGED || got.kind == os::event_kind::MONITORS_CHANGED ) {

		if ( got.kind != os::event_kind::MONITORS_CHANGED )
			made.dpi = got.scale > 0.0f ? got.scale : made.dpi;

		if ( got.kind != os::event_kind::DPI_CHANGED ) {

			editing_hdr_facts ( made, shown );
			hdr.range = made.hdr_range != 0 ? -1 : hdr.range;

		}

	} else if ( got.kind == os::event_kind::MOUSE_MOVED || got.kind == os::event_kind::MOUSE_DOWN || got.kind == os::event_kind::MOUSE_UP ) {

		pointer.x = static_cast < float > ( got.x );
		pointer.y = static_cast < float > ( got.y );
		pointer.inside = true;

		if ( got.button == os::mouse_button::LEFT && got.kind == os::event_kind::MOUSE_DOWN ) {

			int64_t at = os::clock_now ( );

			pointer.twice = at - hands.pressed_at < EDITING_TWICE && stock::abs ( pointer.x - hands.pressed_x ) <= EDITING_TWICE_REACH && stock::abs ( pointer.y - hands.pressed_y ) <= EDITING_TWICE_REACH;
			hands.pressed_at = pointer.twice ? 0 : at;
			hands.pressed_x = pointer.x;
			hands.pressed_y = pointer.y;

		}

		editing_button ( pointer, hands.buttons, got );

	} else if ( got.kind == os::event_kind::MOUSE_WHEEL ) {

		if ( editing_held ( shown, os::key::CONTROL_LEFT, os::key::CONTROL_RIGHT ) )
			hands.zoom_wheel += got.delta_y;
		else
			pointer.wheel += got.delta_y;

		pointer.wheel_across += got.delta_x;

	} else if ( got.kind == os::event_kind::MOUSE_LEFT ) {

		pointer.inside = false;

	} else if ( got.kind == os::event_kind::FILES_DROPPED ) {

		stock::list < stock::text > dropped;

		os::event_texts ( got, dropped );
		workshop::shell_dropped ( made, dropped );

	} else if ( made.captured ) {

		if ( got.kind == os::event_kind::KEY_DOWN && got.pressed == os::key::ESCAPE )
			workshop::shell_capture ( made, false );

	} else if ( got.kind == os::event_kind::TEXT ) {

		const char* letters = os::event_text ( got );

		if ( letters && static_cast < uint8_t > ( letters [ 0 ] ) >= 32 && letters [ 0 ] != 127 )
			made.ui.keys.typed = stock::writer ( ).add ( made.ui.keys.typed ).add ( letters ).take ( );

	} else if ( got.kind == os::event_kind::KEY_DOWN ) {

		editing_key ( made, shown, got );

	}

	return false;

}

void program::editing_key ( workshop::shell& made, const os::window* shown, const os::event& got ) {

	gui::keyboard_state& keys = made.ui.keys;
	stock::writer chord;

	keys.backspace = keys.backspace || got.pressed == os::key::BACKSPACE;
	keys.erase = keys.erase || got.pressed == os::key::DELETE;
	keys.enter = keys.enter || got.pressed == os::key::ENTER || got.pressed == os::key::NUMPAD_ENTER;
	keys.escape = keys.escape || got.pressed == os::key::ESCAPE;
	keys.left = keys.left || got.pressed == os::key::LEFT;
	keys.right = keys.right || got.pressed == os::key::RIGHT;
	keys.up = keys.up || got.pressed == os::key::UP;
	keys.down = keys.down || got.pressed == os::key::DOWN;
	keys.home = keys.home || got.pressed == os::key::HOME;
	keys.end = keys.end || got.pressed == os::key::END;
	keys.tab = keys.tab || got.pressed == os::key::TAB;
	keys.pressed = stock::text ( os::key_name ( got.pressed ) );

	if ( got.pressed >= os::key::CONTROL_LEFT && got.pressed <= os::key::META_RIGHT )
		return;

	if ( ( got.modifiers & WINDOW_MODIFIER_CONTROL ) != 0 || editing_held ( shown, os::key::CONTROL_LEFT, os::key::CONTROL_RIGHT ) )
		chord.add ( "Ctrl+" );

	if ( ( got.modifiers & WINDOW_MODIFIER_SHIFT ) != 0 || editing_held ( shown, os::key::SHIFT_LEFT, os::key::SHIFT_RIGHT ) )
		chord.add ( "Shift+" );

	if ( ( got.modifiers & WINDOW_MODIFIER_ALT ) != 0 || editing_held ( shown, os::key::ALT_LEFT, os::key::ALT_RIGHT ) )
		chord.add ( "Alt+" );

	chord.add ( os::key_name ( got.pressed ) );
	keys.chord = stock::text ( chord.get ( ) );
	keys.chords.push ( keys.chord );

	if ( made.ui.focus == 0 && !got.repeat )
		workshop::shell_shortcut ( made, chord.get ( ) );

}

bool program::editing_held ( const os::window* shown, os::key left, os::key right ) {

	return os::key_down ( shown, left ) || os::key_down ( shown, right );

}

void program::editing_advance ( workshop::shell& made, int64_t now, int64_t elapsed, bool whole, int64_t& waiting ) {

	if ( !made.play.playing || made.play.paused ) {

		waiting = 0;
		made.held.changes.count = 0;
		input::stamps_window ( made.held.changes, 0, 0 );
		play::play_blend ( made.play, 0, 0 );

		return;

	}

	const world::world* paced = made.network.running ? made.network.served->play.in : made.play.in;
	int64_t interval = play::timing_interval_now ( made.play.time, paced );

	waiting += play::hearing_elapsed ( made.play.hearing, made.play.time.by_sound, elapsed );

	for ( int32_t step = 0; waiting >= interval && step < made.play.time.catch_up; step++ ) {

		int64_t start = os::clock_now ( );

		input::stamps_window ( made.held.changes, now - waiting, interval );
		workshop::shell_play_ticks ( made, 1 );
		waiting -= interval;
		workshop::shell_presses ( made, now - waiting, start );
		input::stamps_prune ( made.held.changes, workshop::networking_unread ( made.network, now - waiting ) );
		interval = play::timing_interval_now ( made.play.time, paced );

	}

	if ( waiting >= interval )
		waiting = 0;

	input::stamps_window ( made.held.changes, now - waiting, whole ? 0 : waiting );
	play::play_blend ( made.play, whole ? interval : waiting, interval );
	made.network.waited = whole ? 0 : waiting;

}

void program::editing_hdr_facts ( workshop::shell& made, const os::window* shown ) {

	stock::text why;

	made.hdr_known = shown && os::monitor_hdr_read ( shown->monitor_id, made.hdr_facts, why );

}

bool program::editing_hdr_surface ( gpu::device on, gpu::surface& screen, gpu::surface_desc wanted, workshop::shell& made, const os::window* shown, editing_hdr& kept, graphics::canvas& paint ) {

	if ( screen.value ) {

		gpu::wait_idle ( on );
		gpu::surface_destroy ( on, screen );
		screen = gpu::surface ( );

	}

	wanted.range = static_cast < gpu::color_range > ( stock::clamp ( made.hdr_range, 0, DISPLAY_RANGES - 1 ) );
	screen = gpu::surface_make ( on, wanted );
	kept.range = made.hdr_range;

	if ( !screen.value )
		return false;

	gpu::color_range got = gpu::surface_range ( on, screen );
	gpu::format drawn = got != gpu::color_range::STANDARD ? gpu::format::BGRA8_UNORM : gpu::surface_format ( on, screen );

	made.hdr_shown = static_cast < int32_t > ( got );

	if ( got != gpu::color_range::STANDARD )
		gpu::surface_metadata ( on, screen, gpu::hdr_metadata_for ( made.hdr_facts ) );

	if ( paint.on.value && paint.format == drawn )
		return true;

	if ( paint.on.value ) {

		gpu::wait_idle ( on );
		graphics::canvas_stop ( paint );

	}

	return graphics::canvas_start ( paint, on, drawn );

}

bool program::editing_hdr_frame ( gpu::device on, editing_hdr& kept, gpu::format into, int32_t width, int32_t height ) {

	if ( kept.encoding && kept.encoder.target != into ) {

		gpu::wait_idle ( on );
		graphics::encoding_end ( kept.encoder );
		kept.encoding = false;

	}

	if ( !kept.encoding )
		kept.encoding = graphics::encoding_begin ( kept.encoder, on, into );

	if ( !kept.encoding )
		return false;

	if ( kept.picture.value && kept.width == width && kept.height == height )
		return true;

	gpu::texture_desc desc;

	gpu::texture_destroy ( on, kept.picture );
	desc.pixels = gpu::format::BGRA8_UNORM;
	desc.width = width;
	desc.height = height;
	desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
	desc.name = "editor before hdr";
	kept.picture = gpu::texture_make ( on, desc );
	kept.width = kept.picture.value ? width : 0;
	kept.height = kept.picture.value ? height : 0;

	return kept.picture.value != 0;

}

void program::editing_hdr_stop ( gpu::device on, editing_hdr& kept ) {

	if ( kept.encoding )
		graphics::encoding_end ( kept.encoder );

	gpu::texture_destroy ( on, kept.picture );
	kept = editing_hdr ( );

}

bool program::editing_clipboard_read ( void* given, stock::text& out ) {

	return os::clipboard_read ( static_cast < os::window* > ( given ), out );

}

bool program::editing_clipboard_write ( void* given, const stock::text& words ) {

	return os::clipboard_write ( static_cast < os::window* > ( given ), words );

}

bool program::editing_clipboard_select ( void* given, const stock::text& words ) {

	return os::clipboard_select ( static_cast < os::window* > ( given ), words );

}

bool program::editing_clipboard_selection ( void* given, stock::text& out ) {

	return os::clipboard_read_selection ( static_cast < os::window* > ( given ), out );

}