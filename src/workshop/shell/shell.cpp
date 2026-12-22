#include "workshop/shell/shell.h"
#include "animation/reaching/reaching.h"
#include "workshop/views/hierarchy/hierarchy.h"
#include "workshop/views/animation/animation.h"
#include "workshop/views/profiler/profiler.h"
#include "tools/profiler/marks/marks.h"
#include "workshop/views/inspector/inspector.h"
#include "workshop/views/game/game.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "content/kinds/kinds.h"
#include "animation/skeletal/shelf/shelf.h"
#include "content/naming/naming.h"
#include "world/assets/assets.h"
#include "workshop/views/console/console.h"
#include "workshop/views/code/code.h"
#include "workshop/views/start/start.h"
#include "workshop/views/leaving/leaving.h"
#include "workshop/views/new_scene/new_scene.h"
#include "workshop/choosing/choosing.h"
#include "workshop/views/table/table.h"
#include "workshop/views/layers/layers.h"
#include "workshop/views/states/states.h"
#include "workshop/views/presets/presets.h"
#include "workshop/views/tutorial/tutorial.h"
#include "workshop/views/turned/turned.h"
#include "workshop/views/interface/interface.h"
#include "workshop/views/joints/joints.h"
#include "workshop/views/picking/picking.h"
#include "workshop/views/machine/machine.h"
#include "workshop/views/mixer/mixer.h"
#include "workshop/views/errors/errors.h"
#include "workshop/views/output/output.h"
#include "workshop/views/references/references.h"
#include "workshop/views/network/network.h"
#include "workshop/views/changes/changes.h"
#include "workshop/views/history/history.h"
#include "workshop/views/settings/settings.h"
#include "workshop/views/ship/ship.h"
#include "workshop/views/content/content.h"
#include "workshop/views/shortcuts/shortcuts.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/scenes/scenes.h"
#include "workshop/browsing/browsing.h"
#include "workshop/imports/imports.h"
#include "workshop/arranging/arranging.h"
#include "workshop/keying/keying.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "os/files/folders/folders.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/slider/slider.h"
#include "gui/widgets/tab/tab.h"
#include "gui/widgets/grip/grip.h"
#include "gui/widgets/menu/menu.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/layout/layout.h"
#include "gui/paint/paint.h"
#include "stock/math/scalar/scalar.h"
#include "os/time/clock/clock.h"
#include "stock/strings/writer/writer.h"
#include "stock/strings/paths/paths.h"

void workshop::shell_online_asked ( void* given, const lathe::online_request& ) {

	static_cast < shell* > ( given )->status = stock::text ( "The game asked to host, join or leave, which only a shipped game does; pick a number of players beside Play to play it online here" );

}

void workshop::shell_start ( shell& made, document* doc, const action_registry& registry, action_context& at, const fonts::face* font, bool dark ) {

	made.doc = doc;
	made.registry = &registry;
	made.at = &at;
	made.font = font;
	made.dark = dark;
	made.look = dark ? gui::style_dark ( ) : gui::style_light ( );
	made.theme_mode = dark ? ARRANGING_THEME_DARK : ARRANGING_THEME_LIGHT;
	made.status = stock::text ( doc ? "Ready" : "No scene is open" );
	made.play.host.output.party = &made;
	made.play.host.output.online_ask = shell_online_asked;
	at.play = &made.play;
	at.network = &made.network;
	at.modules = &made.modules;
	at.layout = &made.layout;
	at.zoom = &made.zoom;
	at.handles = &made.handles;
	at.brush = &made.brush;
	at.weights = &made.weights;
	at.animation = &made.animation;
	at.profiling = &made.profiling;
	at.machine = &made.machine;
	at.mixing = &made.mixing;
	at.window_wanted = &made.window_wanted;
	at.theme = &made.theme_mode;
	at.folded = &made.folded_sections;
	at.code_file = &made.code_wanted;
	at.code_line = &made.code_wanted_line;
	at.code_save = &made.code_save_wanted;
	at.stats_shown = &made.stats_shown;
	at.frame_cap = &made.frame_cap;
	at.game_shape = &made.game_shape;
	at.hdr_range = &made.hdr_range;
	at.shipped = &made.shipped;
	at.content = &made.content_folder;
	at.content_search = &made.content_search;
	at.finding = &made.finding;
	at.reference = &made.reference;
	at.kept = &made.kept;
	at.takes = &made.takes;
	at.scene_asked = &made.scene_asked;
	at.import_asked = &made.import_asked;
	at.script_asked = &made.script_asked;
	at.intake = &made.intake;
	at.project_asked = &made.project_asked;
	at.project_wanted = &made.hub_choice;
	at.start_wanted = &made.start_wanted;
	at.changes = &made.changes;
	at.code_docs = &made.code_docs;
	at.references = &made.references;
	at.references_name = &made.references_name;
	at.check_off = &made.check_off;
	at.settings_page = &made.settings_page;
	at.hiding = &made.hiding;
	at.shelving = &made.shelving;
	at.flat_camera = &made.camera;
	at.orbit = &made.orbit;
	at.bookmarks = &made.bookmarks;
	at.presets = &made.presets;
	at.tutoring = &made.tutoring;
	at.turning = &made.turning;
	at.previewing = &made.previewing;

	if ( at.game )
		hiding_read ( at.game->folder, made.hiding );
	made.scene_seen = doc ? doc->name : stock::text ( );
	dock_workspace_2d ( made.layout );

}

void workshop::shell_frame ( shell& made, float width, float height, const gui::pointer_state& pointer ) {

	tools::mark_scope shelling ( "shell", tools::mark_group::EDITOR );
	gui::context& ui = made.ui;

	ui.icons = made.icons;
	shell_theme_apply ( made );

	if ( made.play.playing != made.was_playing ) {

		shell_show ( made, made.play.playing ? dock_view::GAME : dock_view::SCENE );
		made.was_playing = made.play.playing;

	}

	if ( !made.code_wanted.empty ( ) )
		shell_show ( made, dock_view::CODE );

	if ( made.changes.job_kind != VERSIONING_JOB_NONE || !made.changes.queue.empty ( ) )
		versioning_poll ( made.changes );

	views_code_check ( made );
	mixing_listen ( made.mixing, made.play );

	if ( made.doc && made.doc->in && !made.play.playing )
		animation::reaching_solve_all ( *made.doc->in );

	if ( made.code_save_wanted ) {

		made.code_save_wanted = false;

		if ( made.code_active < 0 )
			shell_say ( made, "no code file is open to save" );
		else
			views_code_save ( made, made.code_active );

	}

	if ( made.at && made.at->game && !( made.at->game->file == made.assets_seen ) ) {

		made.assets_seen = made.at->game->file;
		shell_assets ( made );

	}

	shell_intake ( made );

	if ( made.doc && !( made.doc->name == made.scene_seen ) ) {

		made.scene_seen = made.doc->name;
		made.selected = 0;
		made.renaming = 0;
		made.context.open = false;
		made.camera.framed = false;
		made.orbit.framed = false;
		made.scene_mode_set = false;

	}

	gui::nodes_begin ( ui, made.look, made.font, width, height, pointer );

	if ( made.hub ) {

		int32_t bar = gui::row ( ui, "bar", made.look.space );

		made.cursor = SHELL_CURSOR_ARROW;
		made.caption_nodes.clear ( );
		ui.nodes [ bar ].inset = made.own_frame ? 0.0f : made.look.space + made.look.space_small;
		gui::size ( ui, bar, 0.0f, made.own_frame ? SHELL_MENU_HEIGHT : SHELL_BAR_HEIGHT );
		gui::align ( ui, bar, gui::node_align::CENTER );

		if ( made.own_frame ) {

			gui::size ( ui, gui::column ( ui, "before logo" ), made.look.space_small, 0.0f );
			gui::end ( ui );

		}

		gui::icon ( ui, "logo", gui::glyph::LOGO, SHELL_LOGO, gui::tone::ACCENT );
		gui::label ( ui, "Start", gui::tone::TEXT_DIM );

		if ( made.own_frame ) {

			gui::space ( ui, "middle", 1.0f );
			gui::row ( ui, "caption", 0.0f );
			shell_caption_button ( made, "Minimize", "window_minimize", gui::glyph::MINIMIZE, false );
			shell_caption_button ( made, made.window_zoomed ? "Restore" : "Maximize", "window_maximize", made.window_zoomed ? gui::glyph::RESTORE : gui::glyph::MAXIMIZE, false );
			shell_caption_button ( made, "Close", "window_close", gui::glyph::CLOSE_WINDOW, true );
			gui::end ( ui );

		}

		gui::end ( ui );
		views_start ( made );
		shell_status ( made );
		views_leaving ( made );
		gui::nodes_end ( ui );
		made.places.clear ( );
		ui.keys = gui::keyboard_state ( );
		shell_text_cursor ( made );

		return;

	}

	bool started = ui.pointer.down && !ui.was_down;

	made.cursor = SHELL_CURSOR_ARROW;
	made.menu_before = made.menu;

	if ( made.menu != SHELL_MENU_NONE && ( ui.keys.escape || ( started && !gui::nodes_over_block ( ui ) ) ) )
		made.menu = SHELL_MENU_NONE;

	if ( made.context.open && ( ui.keys.escape || ( ( started || ( ui.pointer.right && !ui.was_right ) ) && !gui::nodes_over_block ( ui ) ) ) )
		made.context.open = false;

	if ( made.finding && made.finder_shown && ( ui.keys.escape || ( started && !gui::nodes_over_block ( ui ) ) ) ) {

		made.finding = false;
		made.reference.active = false;
		made.finder_shown = false;
		ui.focus = 0;

	}

	choosing_settle ( made );
	made.rows_building.clear ( );
	made.rows_panel = -1;
	made.scene_drop.seen = false;
	made.tree_drop.seen = false;

	shell_drag ( made );
	shell_bar ( made );

	int32_t middle = gui::row ( ui, "middle", 0.0f, made.look.space_small );

	gui::grow ( ui, middle, 1.0f );
	made.building.clear ( );

	if ( made.layout.root != DOCK_NONE )
		gui::grow ( ui, shell_dock ( made, made.layout.root, 0 ), 1.0f );

	gui::end ( ui );
	shell_status ( made );
	shell_menu_drop ( made );
	shell_context_menu ( made );
	shell_finder ( made );
	views_new_scene ( made );
	views_leaving ( made );
	shell_drop_marks ( made );
	shell_row_marks ( made );
	shell_carry ( made );
	gui::floating ( ui );
	gui::nodes_end ( ui );
	shell_places ( made );
	shell_rows ( made );
	ui.keys = gui::keyboard_state ( );
	shell_text_cursor ( made );

}

bool workshop::shell_leave_project ( shell& made ) {

	for ( int32_t i = 0; i < made.code_docs.count ( ); i++ )
		if ( writing_dirty ( made.code_docs [ i ] ) && !views_code_save ( made, i ) )
			return false;

	if ( made.play.playing )
		shell_play ( made, false );

	shell_capture ( made, false );
	made.selected = 0;
	made.renaming = 0;
	made.context.open = false;
	made.menu = SHELL_MENU_NONE;
	made.finding = false;
	made.reference.active = false;
	made.finder_shown = false;
	made.code_docs.clear ( );
	made.code_active = -1;
	made.code_colors.clear ( );
	made.code_colors_doc = -1;
	made.code_colors_version = -1;
	made.code_index = suggestion_index ( );
	made.code_indexed = false;
	made.code_suggested.clear ( );
	made.code_suggesting = false;
	made.code_wanted.clear ( );
	made.code_wanted_line.clear ( );
	made.code_finding = false;
	made.leaving = SHELL_LEAVE_NONE;
	made.content_folder = stock::text ( );
	made.content_listed = stock::text ( );
	made.content_picked = stock::text ( );
	made.content_entries.clear ( );
	made.content_read_at = -1000000;
	made.content_tree.clear ( );
	made.content_opened.clear ( );
	made.content_opened_to = stock::text ( );
	made.content_tree_root = stock::text ( );
	made.content_tree_at = -1000000;
	made.content_search = stock::text ( );
	made.content_everything.clear ( );
	made.content_everything_root = stock::text ( );
	made.content_everything_at = -1000000;
	made.content_labels.clear ( );
	made.content_saved.clear ( );
	made.content_labels_at = -1000000;
	made.content_log_last = stock::text ( );
	made.content_unused.clear ( );
	made.defaults_changed.clear ( );
	made.hierarchy_search = stock::text ( );
	made.folded.clear ( );
	made.problems = code::problems ( );
	made.built_problems = code::problems ( );
	made.check.run.close ( );
	made.check.running = false;
	made.check_clang = stock::text ( );
	made.check_path = stock::text ( );
	made.check_version = -1;
	made.problem_picked = -1;
	made.references.clear ( );
	made.references_name = stock::text ( );
	made.references_picked = -1;
	made.changes = changes_state ( );
	made.recover_folder = stock::text ( );
	made.recovered.clear ( );
	made.recover_mark = -1;
	made.previewing.picked = stock::text ( );
	made.previewing.folded.clear ( );
	made.shipped = ship_report ( );
	made.ship_folder = stock::text ( );
	made.ship_since = stock::text ( );
	made.ship_browse_asked = ship_browse::NONE;
	content::intake_drop ( made.intake );
	made.tuning = tuning_state ( );
	made.assets_seen = stock::text ( );
	made.scene_seen = stock::text ( );
	made.camera = scene_camera ( );
	made.orbit = scene_orbit ( );
	made.machine = machine_sheet ( );
	made.animation = animation_state ( );
	made.scene_mode_set = false;
	made.modules.clear ( );
	made.authoring_host = nullptr;
	made.authoring_plan = nullptr;
	made.doc = nullptr;
	made.ui.focus = 0;

	return true;

}

void workshop::shell_built ( shell& made, const code::problems& report ) {

	made.built_problems = report;
	made.problems = report;
	made.problem_picked = -1;
	made.check_path = stock::text ( );
	made.check_version = -1;

}

bool workshop::shell_unsaved ( const shell& made, int32_t only ) {

	for ( int32_t i = 0; i < made.code_docs.count ( ); i++ )
		if ( ( only < 0 || only == i ) && writing_dirty ( made.code_docs [ i ] ) )
			return true;

	return false;

}

bool workshop::shell_ask_leave ( shell& made, int32_t what, int32_t file, const stock::text& project ) {

	if ( !shell_unsaved ( made, what == SHELL_LEAVE_FILE ? file : -1 ) )
		return true;

	made.leaving = what;
	made.leaving_file = file;
	made.leaving_project = project;
	made.menu = SHELL_MENU_NONE;
	made.context.open = false;
	made.finding = false;
	made.reference.active = false;
	made.code_suggesting = false;
	made.ui.focus = 0;

	return false;

}

void workshop::shell_leave_answer ( shell& made, bool save, bool go ) {

	int32_t what = made.leaving;
	int32_t file = made.leaving_file;
	stock::text project = made.leaving_project;

	made.leaving = SHELL_LEAVE_NONE;
	made.leaving_file = -1;
	made.leaving_project = stock::text ( );

	if ( !go ) {

		shell_say ( made, "nothing was closed" );

		return;

	}

	for ( int32_t i = 0; save && i < made.code_docs.count ( ); i++ )
		if ( ( what != SHELL_LEAVE_FILE || i == file ) && writing_dirty ( made.code_docs [ i ] ) && !views_code_save ( made, i ) )
			return;

	if ( what == SHELL_LEAVE_FILE ) {

		views_code_drop ( made, file );

		return;

	}

	if ( !save ) {

		for ( const text_document& doc : made.code_docs )
			recovering_drop ( made.recover_folder, doc.path );

		made.code_docs.clear ( );
		made.code_active = -1;
		made.code_colors_doc = -1;
		made.code_suggesting = false;

	}

	if ( what == SHELL_LEAVE_PROJECT )
		made.hub_choice = project;
	else if ( what == SHELL_LEAVE_WINDOW )
		made.window_closing = true;

}

void workshop::shell_text_cursor ( shell& made ) {

	gui::context& ui = made.ui;

	if ( made.cursor != SHELL_CURSOR_ARROW || !ui.pointer.inside )
		return;

	int32_t top = -1;

	for ( int32_t i = 0; i < ui.nodes.count ( ); i++ ) {

		const gui::node& one = ui.nodes [ i ];

		if ( one.width > 0.0f && one.height > 0.0f && ui.pointer.x >= one.x && ui.pointer.x < one.x + one.width && ui.pointer.y >= one.y && ui.pointer.y < one.y + one.height && ui.pointer.x >= one.clip_x && ui.pointer.x < one.clip_right && ui.pointer.y >= one.clip_y && ui.pointer.y < one.clip_bottom )
			top = i;

	}

	bool field = top >= 0 && ( ui.nodes [ top ].kind == gui::node_kind::FIELD || ( ui.nodes [ top ].parent != NODES_NONE && ui.nodes [ ui.nodes [ top ].parent ].kind == gui::node_kind::FIELD ) );

	if ( field )
		made.cursor = SHELL_CURSOR_TEXT;

}

int32_t workshop::shell_dock ( shell& made, int32_t part, int32_t depth ) {

	gui::context& ui = made.ui;
	dock_part here = made.layout.parts [ part ];

	if ( !here.split )
		return shell_group ( made, part );

	stock::writer key;

	key.add ( "part " ).number ( part );

	int32_t box = here.across ? gui::row ( ui, key.get ( ) ) : gui::column ( ui, key.get ( ) );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ box ].id );
	float room = before ? ( here.across ? before->width : before->height ) - made.look.space_small - DOCK_LEAST : DOCK_MOST;
	float total = room + DOCK_LEAST;
	float wanted = depth <= 1 && total - here.size < DOCK_LEAST * SHELL_MIDDLE_LEAST ? stock::max ( DOCK_LEAST, total - DOCK_LEAST * SHELL_MIDDLE_LEAST ) : here.size;
	float kept = stock::max ( 0.0f, stock::min ( wanted, room ) );
	int32_t first = shell_dock ( made, here.first, depth + 1 );
	int32_t grip = ui.nodes.count ( );
	bool dragged = gui::grip ( ui, "grip", here.across );

	if ( ( ui.nodes [ grip ].hovered && made.dragging.view == DOCK_NONE ) || dragged )
		made.cursor = here.across ? SHELL_CURSOR_ACROSS : SHELL_CURSOR_DOWN;

	int32_t second = shell_dock ( made, here.second, depth + 1 );
	int32_t fixed = here.keep_second ? second : first;

	gui::grow ( ui, here.keep_second ? first : second, 1.0f );
	gui::size ( ui, fixed, here.across ? kept : 0.0f, here.across ? 0.0f : kept );

	if ( dragged && before ) {

		float pointer = here.across ? ui.pointer.x : ui.pointer.y;
		float start = here.across ? before->x : before->y;
		float length = here.across ? before->width : before->height;
		float half = made.look.space_small * 0.5f;

		dock_resize ( made.layout, part, here.keep_second ? start + length - pointer - half : pointer - start - half );

	}

	gui::end ( ui );

	return box;

}

int32_t workshop::shell_group ( shell& made, int32_t group ) {

	gui::context& ui = made.ui;
	stock::writer key;

	key.add ( "part " ).number ( group );

	int32_t box = gui::column ( ui, key.get ( ) );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ box ].id );
	bool started = ui.pointer.down && !ui.was_down;
	stock::list < int32_t > views = made.layout.parts [ group ].views;
	int32_t shown = dock_shown ( made.layout, group );
	dock_place place;

	place.group = group;
	place.node = box;
	made.building.push ( place );

	if ( started && before && gui::nodes_hit ( ui.pointer, *before ) )
		made.marked = group;

	int32_t strip = gui::row ( ui, "tabs", made.look.space_small );
	stock::list < int32_t > tabs;

	for ( int32_t view : views ) {

		stock::writer title;
		int32_t at = ui.nodes.count ( );

		tabs.push ( at );

		title.add ( dock_view_title ( view ) );

		if ( view == static_cast < int32_t > ( dock_view::CODE ) && made.problems.errors > 0 )
			title.add ( " (" ).number ( made.problems.errors ).letter ( ')' );

		if ( gui::tab ( ui, dock_view_key ( view ), title.get ( ), view == shown, group == made.marked ) )
			dock_show ( made.layout, view );

		gui::with_icon ( ui, at, shell_view_glyph ( view ) );

		if ( made.tutoring.active && made.tutoring.at < made.tutoring.running.steps.count ( ) && dock_view_find ( made.tutoring.running.steps [ made.tutoring.at ].view.get ( ) ) == view ) {

			ui.nodes [ at ].ink = gui::tone::ACCENT;
			ui.nodes [ at ].fill = gui::tone::ACCENT_SOFT;

		}

		if ( started && ui.nodes [ at ].hovered ) {

			made.dragging = dock_drag ( );
			made.dragging.view = view;
			made.dragging.from_x = ui.pointer.x;
			made.dragging.from_y = ui.pointer.y;

		}

	}

	shell_tabs_fit ( made, group, strip, tabs, views, shown );
	gui::end ( ui );
	shell_view ( made, shown );
	gui::end ( ui );

	return box;

}

void workshop::shell_tabs_fit ( shell& made, int32_t group, int32_t strip, const stock::list < int32_t >& tabs, const stock::list < int32_t >& views, int32_t shown ) {

	gui::context& ui = made.ui;
	int64_t signature = 0;

	while ( made.tab_needs.count ( ) <= group ) {

		made.tab_needs.push ( 0.0f );
		made.tab_views.push ( 0 );
		made.tab_compact.push ( 0 );

	}

	for ( int32_t view : views )
		signature = signature * 31 + view + 1;

	if ( made.tab_views [ group ] != signature ) {

		made.tab_views [ group ] = signature;
		made.tab_needs [ group ] = 0.0f;
		made.tab_compact [ group ] = 0;

	}

	const gui::node* row = gui::nodes_before ( ui, ui.nodes [ strip ].id );

	if ( !made.tab_compact [ group ] && row ) {

		float needed = 0.0f;
		bool known = true;

		for ( int32_t i = 0; i < tabs.count ( ) && known; i++ ) {

			const gui::node* before = gui::nodes_before ( ui, ui.nodes [ tabs [ i ] ].id );

			known = before != nullptr && !before->icon_only;
			needed += known ? before->measured_width + ( i > 0 ? ui.nodes [ strip ].gap : 0.0f ) : 0.0f;

		}

		if ( known )
			made.tab_needs [ group ] = needed;

	}

	bool compact = row && made.tab_needs [ group ] > row->width + 0.5f;

	made.tab_compact [ group ] = compact ? 1 : 0;

	for ( int32_t i = 0; compact && i < tabs.count ( ); i++ ) {

		if ( views [ i ] == shown )
			continue;

		gui::icon_only ( ui, tabs [ i ] );
		ui.nodes [ tabs [ i ] ].tip = ui.nodes [ tabs [ i ] ].words;

	}

}

void workshop::shell_view ( shell& made, int32_t view ) {

	tools::mark_scope viewing ( dock_view_title ( view ), tools::mark_group::EDITOR );

	if ( view == static_cast < int32_t > ( dock_view::HIERARCHY ) )
		views_hierarchy ( made );
	else if ( view == static_cast < int32_t > ( dock_view::SCENE ) )
		views_scene ( made );
	else if ( view == static_cast < int32_t > ( dock_view::GAME ) )
		views_game ( made );
	else if ( view == static_cast < int32_t > ( dock_view::CODE ) )
		views_code ( made );
	else if ( view == static_cast < int32_t > ( dock_view::CONSOLE ) )
		views_console ( made );
	else if ( view == static_cast < int32_t > ( dock_view::INSPECTOR ) )
		views_inspector ( made );
	else if ( view == static_cast < int32_t > ( dock_view::SHIP ) )
		views_ship ( made );
	else if ( view == static_cast < int32_t > ( dock_view::CONTENT ) )
		views_content ( made );
	else if ( view == static_cast < int32_t > ( dock_view::SHORTCUTS ) )
		views_shortcuts ( made );
	else if ( view == static_cast < int32_t > ( dock_view::ERRORS ) )
		views_errors ( made );
	else if ( view == static_cast < int32_t > ( dock_view::OUTPUT ) )
		views_output ( made );
	else if ( view == static_cast < int32_t > ( dock_view::REFERENCES ) )
		views_references ( made );
	else if ( view == static_cast < int32_t > ( dock_view::CHANGES ) )
		views_changes ( made );
	else if ( view == static_cast < int32_t > ( dock_view::HISTORY ) )
		views_history ( made );
	else if ( view == static_cast < int32_t > ( dock_view::SETTINGS ) )
		views_settings ( made );
	else if ( view == static_cast < int32_t > ( dock_view::ANIMATION ) )
		views_animation ( made );
	else if ( view == static_cast < int32_t > ( dock_view::TABLE ) )
		views_table ( made );
	else if ( view == static_cast < int32_t > ( dock_view::PROFILER ) )
		views_profiler ( made );
	else if ( view == static_cast < int32_t > ( dock_view::LAYERS ) )
		views_layers ( made );
	else if ( view == static_cast < int32_t > ( dock_view::STATES ) )
		views_states ( made );
	else if ( view == static_cast < int32_t > ( dock_view::PRESETS ) )
		views_presets ( made );
	else if ( view == static_cast < int32_t > ( dock_view::TUTORIAL ) )
		views_tutorial ( made );
	else if ( view == static_cast < int32_t > ( dock_view::TURNED ) )
		views_turned ( made );
	else if ( view == static_cast < int32_t > ( dock_view::INTERFACE ) )
		views_interface ( made );
	else if ( view == static_cast < int32_t > ( dock_view::NETWORK ) )
		views_network ( made );
	else if ( view == static_cast < int32_t > ( dock_view::MACHINE ) )
		views_machine ( made );
	else if ( view == static_cast < int32_t > ( dock_view::MIXER ) )
		views_mixer ( made );

}

void workshop::shell_drag ( shell& made ) {

	gui::context& ui = made.ui;
	dock_drag& drag = made.dragging;

	if ( drag.view == DOCK_NONE )
		return;

	if ( ui.pointer.down ) {

		float across = ui.pointer.x - drag.from_x;
		float down = ui.pointer.y - drag.from_y;

		if ( across * across + down * down >= SHELL_DRAG_START * SHELL_DRAG_START )
			drag.moving = true;

		return;

	}

	dock_place place;

	if ( drag.moving && shell_place_at ( made, ui.pointer.x, ui.pointer.y, place ) ) {

		dock_side side = dock_side_at ( place.box, made.look.control_height, ui.pointer.x, ui.pointer.y );

		if ( shell_drop_fine ( made, place.group, side ) ) {

			stock::writer line;

			line.add ( "view_move view=" ).add ( dock_view_key ( drag.view ) ).add ( " to=" ).add ( dock_view_key ( dock_shown ( made.layout, place.group ) ) ).add ( " side=" ).add ( dock_side_key ( side ) );
			shell_act ( made, line.get ( ) );

		}

	}

	made.dragging = dock_drag ( );

}

bool workshop::shell_drop_fine ( const shell& made, int32_t group, dock_side side ) {

	int32_t from = DOCK_NONE;
	int32_t index = 0;

	if ( !dock_where ( made.layout, made.dragging.view, from, index ) || from != group )
		return true;

	return side != dock_side::MIDDLE && made.layout.parts [ from ].views.count ( ) > 1;

}

void workshop::shell_drop_marks ( shell& made ) {

	gui::context& ui = made.ui;
	dock_place place;

	if ( !made.dragging.moving )
		return;

	if ( shell_place_at ( made, ui.pointer.x, ui.pointer.y, place ) ) {

		dock_side side = dock_side_at ( place.box, made.look.control_height, ui.pointer.x, ui.pointer.y );

		if ( shell_drop_fine ( made, place.group, side ) ) {

			dock_box shown = dock_drop_box ( place.box, side );

			gui::overlay ( ui, "drop", shown.x, shown.y, shown.width, shown.height, gui::tone::ACCENT_SOFT );
			gui::end ( ui );

		}

	}

	int32_t ghost = gui::overlay ( ui, "ghost", ui.pointer.x + SHELL_GHOST_OFFSET, ui.pointer.y + SHELL_GHOST_OFFSET, 0.0f, 0.0f, gui::tone::RAISED );

	ui.nodes [ ghost ].padding = made.look.space_small;
	ui.nodes [ ghost ].inset = made.look.space_small;
	gui::label ( ui, dock_view_title ( made.dragging.view ) );
	gui::end ( ui );

}

bool workshop::shell_place_at ( const shell& made, float x, float y, dock_place& out ) {

	for ( const dock_place& one : made.places ) {

		if ( dock_box_hit ( one.box, x, y ) ) {

			out = one;

			return true;

		}

	}

	return false;

}

void workshop::shell_places ( shell& made ) {

	made.places.clear ( );

	for ( dock_place place : made.building ) {

		const gui::node& one = made.ui.nodes [ place.node ];

		place.box.x = one.x;
		place.box.y = one.y;
		place.box.width = one.width;
		place.box.height = one.height;
		made.places.push ( place );

	}

	made.building.clear ( );

}

void workshop::shell_show ( shell& made, dock_view view ) {

	dock_show ( made.layout, static_cast < int32_t > ( view ) );

}

float workshop::shell_scale ( const shell& made ) {

	return made.zoom * ( made.dpi > 0.0f ? made.dpi : 1.0f );

}

void workshop::shell_theme_apply ( shell& made ) {

	bool dark = made.theme_mode == ARRANGING_THEME_DARK || ( made.theme_mode == ARRANGING_THEME_SYSTEM && !made.system_light );

	if ( dark == made.dark )
		return;

	made.dark = dark;
	made.look = dark ? gui::style_dark ( ) : gui::style_light ( );

}

bool workshop::shell_caption_button ( shell& made, const char* words, const char* action, gui::glyph shape, bool closing ) {

	gui::context& ui = made.ui;
	int32_t at = ui.nodes.count ( );
	bool clicked = gui::button ( ui, words );
	gui::node& one = ui.nodes [ at ];

	gui::with_icon ( ui, at, shape );
	gui::icon_only ( ui, at );
	gui::flat ( ui, at );
	gui::tip ( ui, at, shell_tip ( made, action ).get ( ) );
	one.want_width = SHELL_CAPTION_BUTTON;
	one.want_height = SHELL_MENU_HEIGHT;
	one.icon_size = SHELL_CAPTION_GLYPH;
	one.square = true;

	if ( closing ) {

		one.hover_fill = gui::tone::DANGER;
		one.hover_ink = gui::tone::ACCENT_TEXT;

	}

	made.caption_nodes.push ( at );

	if ( clicked )
		shell_act ( made, action );

	return clicked;

}

void workshop::shell_bar ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t bar = gui::row ( ui, "bar" );

	made.caption_nodes.clear ( );
	ui.nodes [ bar ].inset = made.own_frame ? 0.0f : made.look.space + made.look.space_small;
	gui::size ( ui, bar, 0.0f, SHELL_MENU_HEIGHT );
	gui::align ( ui, bar, gui::node_align::CENTER );

	if ( made.own_frame ) {

		gui::size ( ui, gui::column ( ui, "before logo" ), made.look.space + made.look.space_small, 0.0f );
		gui::end ( ui );

	}

	gui::icon ( ui, "logo", gui::glyph::LOGO, SHELL_LOGO, gui::tone::ACCENT );
	gui::size ( ui, gui::column ( ui, "after logo" ), made.look.space_small, 0.0f );
	gui::end ( ui );
	shell_menu_titles ( made );
	gui::space ( ui, "middle", 1.0f );

	if ( made.at && made.at->game ) {

		int32_t name = gui::label ( ui, made.at->game->name.get ( ), gui::tone::TEXT_DIM );

		gui::keep_start ( ui, name );
		gui::icon ( ui, "between", gui::glyph::RIGHT, PAINT_ARROW, gui::tone::TEXT_DIM );
		ui.nodes [ name ].inset = made.look.space_small;

	}

	int32_t title = gui::label ( ui, made.doc ? stock::path_name ( stock::path_normalize ( made.doc->name ) ).get ( ) : "", gui::tone::TEXT_DIM );

	ui.nodes [ title ].cut_middle = true;
	ui.nodes [ title ].inset = made.look.space_small;

	if ( made.own_frame ) {

		gui::size ( ui, gui::column ( ui, "before buttons" ), made.look.space, 0.0f );
		gui::end ( ui );
		shell_caption_button ( made, "Minimize", "window_minimize", gui::glyph::MINIMIZE, false );
		shell_caption_button ( made, made.window_zoomed ? "Restore" : "Maximize", "window_maximize", made.window_zoomed ? gui::glyph::RESTORE : gui::glyph::MAXIMIZE, false );
		shell_caption_button ( made, "Close", "window_close", gui::glyph::CLOSE_WINDOW, true );

	}

	gui::end ( ui );

	int32_t tools = gui::row ( ui, "tools" );

	ui.nodes [ tools ].inset = made.look.space_small;
	gui::size ( ui, tools, 0.0f, SHELL_TOOLS_HEIGHT );
	gui::align ( ui, tools, gui::node_align::CENTER );

	int32_t left = gui::row ( ui, "left", SHELL_TOOL_GAP );

	gui::align ( ui, left, gui::node_align::CENTER );
	gui::grow ( ui, left, 1.0f );
	ui.nodes [ left ].want_width = 1.0f;

	if ( made.play.playing ) {

		const play::play_past& past = made.play.past;

		if ( made.play.remembering && past.last > past.first ) {

			int32_t place = ui.nodes.count ( );
			double picked = 0.0;

			if ( gui::slider ( ui, "timeline", static_cast < double > ( made.play.ticks ), static_cast < double > ( past.first ), static_cast < double > ( past.last ), picked ) ) {

				int64_t tick = stock::round_to_int64 ( picked );

				if ( tick != made.play.ticks )
					shell_act ( made, stock::text ( stock::writer ( ).add ( "play_rewind tick=" ).number ( tick ).get ( ) ).get ( ) );

			}

			gui::size ( ui, place, SHELL_TIMELINE_WIDTH, 0.0f );
			ui.nodes [ place ].draw = shell_marks_draw;
			ui.nodes [ place ].given = &made;

		}

	} else {

		if ( shell_tool ( made, "Create", "entity_create", gui::glyph::ADD, gui::tone::NONE ) ) {

			stock::writer line;

			line.add ( "entity_create" );

			if ( made.selected )
				line.add ( " parent=@" ).natural ( made.selected );

			shell_act ( made, line.get ( ) );

		}

		if ( shell_icon_tool ( made, "Undo", "edit_undo", gui::glyph::UNDO, gui::tone::NONE ) )
			shell_act ( made, "edit_undo" );

		if ( shell_icon_tool ( made, "Redo", "edit_redo", gui::glyph::REDO, gui::tone::NONE ) )
			shell_act ( made, "edit_redo" );

	}

	gui::end ( ui );

	int32_t middle = gui::row ( ui, "play", SHELL_TOOL_GAP, SHELL_TOOL_GAP );

	gui::align ( ui, middle, gui::node_align::CENTER );
	ui.nodes [ middle ].fill = gui::tone::RAISED;
	ui.nodes [ middle ].radius = made.look.radius;

	if ( made.play.playing ) {

		if ( shell_icon_tool ( made, "Stop", "play_stop", gui::glyph::STOP, gui::tone::ACCENT ) )
			shell_play ( made, false );

		if ( shell_icon_tool ( made, made.play.paused ? "Resume" : "Pause", "play_pause", made.play.paused ? gui::glyph::PLAY : gui::glyph::PAUSE, gui::tone::NONE ) )
			shell_act ( made, made.play.paused ? "play_pause paused=false" : "play_pause" );

	} else {

		if ( made.at && made.at->game )
			shell_players ( made, *made.at->game );

		if ( shell_icon_tool ( made, "Play", "play_start", gui::glyph::PLAY, gui::tone::ACCENT ) )
			shell_play ( made, true );

		shell_icon_tool ( made, "Pause", "play_pause", gui::glyph::PAUSE, gui::tone::NONE, false );

	}

	if ( shell_icon_tool ( made, "Step", "play_step", gui::glyph::STEP, gui::tone::NONE, made.play.playing && made.play.paused ) )
		shell_act ( made, "play_step" );

	gui::end ( ui );

	int32_t right = gui::row ( ui, "right", SHELL_TOOL_GAP );

	gui::align ( ui, right, gui::node_align::CENTER );
	gui::grow ( ui, right, 1.0f );
	ui.nodes [ right ].want_width = 1.0f;
	gui::grow ( ui, gui::column ( ui, "space" ), 1.0f );
	gui::end ( ui );

	if ( made.at && made.at->game && made.at->build && shell_tool ( made, made.code_building ? "Building" : "Build", "game_build", gui::glyph::CODE, gui::tone::NONE ) )
		shell_act ( made, "game_build" );

	if ( !made.play.playing && made.at && made.at->game && shell_tool ( made, "Ship", "game_ship", gui::glyph::SHIP, gui::tone::NONE ) ) {

		shell_show ( made, dock_view::SHIP );
		shell_act ( made, "game_ship" );

	}

	if ( !made.hub )
		shell_workspaces ( made );

	gui::end ( ui );
	gui::end ( ui );

}

void workshop::shell_players ( shell& made, const project& game ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > counts;
	int32_t picked = -1;
	int32_t at = ui.nodes.count ( );

	for ( int32_t i = 1; i <= PROJECT_PLAYERS_MOST; i++ )
		counts.push ( stock::text ( stock::writer ( ).number ( i ).add ( i == 1 ? " player" : " players" ).get ( ) ) );

	if ( gui::choice ( ui, "players", counts [ game.players - 1 ].get ( ), counts, picked ) && picked >= 0 && picked < PROJECT_PLAYERS_MOST )
		shell_act ( made, stock::text ( stock::writer ( ).add ( "project_set field=players value=" ).number ( picked + 1 ).get ( ) ).get ( ) );

	gui::tip ( ui, at, "How many players Play starts; two or more join a server run beside them" );

}

bool workshop::shell_icon_tool ( shell& made, const char* words, const char* action, gui::glyph shape, gui::tone ink, bool ready ) {

	int32_t at = made.ui.nodes.count ( );
	bool clicked = shell_tool ( made, words, action, shape, ready ? ink : gui::tone::TEXT_DIM );
	gui::node& one = made.ui.nodes [ at ];

	gui::icon_only ( made.ui, at );
	one.padding = made.look.space_small;
	one.want_width = SHELL_TOOL_SIDE;
	one.want_height = SHELL_TOOL_SIDE;

	if ( ready )
		return clicked;

	one.ink = gui::tone::TEXT_DIM;
	one.hovered = false;
	one.pressed = false;

	return false;

}

float workshop::shell_list_height ( const shell& made, float top, int32_t rows, float padding, bool& scrolls ) {

	float wanted = static_cast < float > ( rows ) * made.look.control_height + padding * 2.0f;
	float room = stock::max ( made.look.control_height + padding * 2.0f, stock::floor ( made.ui.height - top - made.look.space ) );

	scrolls = wanted > room;

	return stock::min ( wanted, room );

}

gui::glyph workshop::shell_view_glyph ( int32_t view ) {

	const gui::glyph shapes [ DOCK_VIEWS ] = { gui::glyph::HIERARCHY, gui::glyph::SCENE, gui::glyph::GAME, gui::glyph::CODE, gui::glyph::CONSOLE, gui::glyph::INSPECTOR, gui::glyph::SHIP, gui::glyph::CONTENT, gui::glyph::KEYS, gui::glyph::ERROR, gui::glyph::TEXT_FILE, gui::glyph::SEARCH, gui::glyph::BRANCH, gui::glyph::UNDO, gui::glyph::SETTINGS, gui::glyph::REPLAY, gui::glyph::LIST, gui::glyph::CHART, gui::glyph::LAYERS, gui::glyph::SAVE, gui::glyph::BRANCH, gui::glyph::PIN, gui::glyph::INFO, gui::glyph::PICTURE, gui::glyph::BOX, gui::glyph::SOUND, gui::glyph::SPHERE };

	return view >= 0 && view < DOCK_VIEWS ? shapes [ view ] : gui::glyph::FILE;

}

bool workshop::shell_tool ( shell& made, const char* words, const char* action, gui::glyph shape, gui::tone ink ) {

	int32_t at = made.ui.nodes.count ( );
	bool clicked = shell_button ( made, words, action );

	gui::with_icon ( made.ui, at, shape, ink );
	gui::flat ( made.ui, at );

	return clicked;

}

bool workshop::shell_button ( shell& made, const char* words, const char* action ) {

	int32_t at = made.ui.nodes.count ( );
	bool clicked = gui::button ( made.ui, words );

	gui::tip ( made.ui, at, shell_tip ( made, action ).get ( ) );

	return clicked;

}

stock::text workshop::shell_tip ( const shell& made, const char* action ) {

	const action_definition* one = made.registry ? actions_find ( *made.registry, action ) : nullptr;

	if ( !one )
		return stock::text ( );

	stock::writer tip;

	tip.add ( one->description );

	if ( !one->shortcut.empty ( ) )
		tip.add ( " (" ).add ( one->shortcut ).letter ( ')' );

	return stock::text ( tip.get ( ), tip.size ( ) );

}

void workshop::shell_workspaces ( shell& made ) {

	gui::context& ui = made.ui;

	if ( made.workspace_names.empty ( ) || ui.frame - made.workspace_read_at >= SHELL_WORKSPACES_READ ) {

		stock::list < os::folder_entry > found;

		made.workspace_names.clear ( );
		made.workspace_names.push ( stock::text ( "2D" ) );
		made.workspace_names.push ( stock::text ( "Code" ) );
		made.workspace_names.push ( stock::text ( "Profile" ) );
		made.workspace_read_at = ui.frame;

		if ( made.at && !made.at->workspaces.empty ( ) && os::folder_list ( made.at->workspaces, found ) == os::file_error::NONE ) {

			os::folder_sort ( found );

			for ( const os::folder_entry& one : found ) {

				stock::text name = stock::path_stem ( one.name );

				if ( !one.folder && one.name.ends ( ARRANGING_EXTENSION ) && !( one.name == ARRANGING_LAST ) && made.workspace_names.find ( name ) < 0 )
					made.workspace_names.push ( name );

			}

		}

	}

	int32_t at = ui.nodes.count ( );
	int32_t picked = -1;

	if ( gui::choice ( ui, "workspace", made.layout.name.empty ( ) ? "Workspace" : made.layout.name.get ( ), made.workspace_names, picked ) && picked < made.workspace_names.count ( ) )
		shell_act ( made, stock::text ( stock::writer ( ).add ( "workspace_use name=" ).add ( actions_quoted ( made.workspace_names [ picked ] ) ).get ( ) ).get ( ) );

	gui::tip ( ui, at, shell_tip ( made, "workspace_use" ).get ( ) );

}

void workshop::shell_menu_names ( const shell& made, stock::list < stock::text >& out ) {

	const char* order [ 9 ] = { "File", "Edit", "Entity", "Component", "Play", "Game", "Git", "Profile", "Window" };
	stock::list < stock::text > found;

	out.clear ( );

	if ( !made.registry )
		return;

	for ( const action_definition& one : made.registry->actions ) {

		int32_t slash = one.menu.find ( "/" );
		stock::text top = slash > 0 ? one.menu.part ( 0, slash ) : stock::text ( );

		if ( !top.empty ( ) && found.find ( top ) < 0 )
			found.push ( top );

	}

	for ( const char* name : order )
		if ( found.find ( stock::text ( name ) ) >= 0 )
			out.push ( stock::text ( name ) );

	for ( const stock::text& name : found )
		if ( out.find ( name ) < 0 )
			out.push ( name );

}

gui::glyph workshop::shell_action_glyph ( const stock::text& name, const stock::text& choice ) {

	const action_mark actions [ ] = {
		{ "entity_create", gui::glyph::ADD }, { "entity_destroy", gui::glyph::REMOVE }, { "entity_move", gui::glyph::HIERARCHY }, { "entity_rename", gui::glyph::RENAME },
		{ "component_add", gui::glyph::ADD }, { "component_remove", gui::glyph::REMOVE }, { "edit_undo", gui::glyph::UNDO }, { "edit_redo", gui::glyph::REDO },
		{ "finder_open", gui::glyph::SEARCH }, { "shortcut_set", gui::glyph::KEYS }, { "shortcut_reset", gui::glyph::KEYS }, { "tool_move", gui::glyph::MOVE },
		{ "tool_turn", gui::glyph::TURN }, { "tool_size", gui::glyph::SIZE }, { "view_frame", gui::glyph::ZOOM }, { "play_start", gui::glyph::PLAY },
		{ "play_stop", gui::glyph::STOP }, { "play_pause", gui::glyph::PAUSE }, { "play_step", gui::glyph::STEP }, { "play_record", gui::glyph::RECORD },
		{ "play_record_save", gui::glyph::SAVE }, { "play_replay", gui::glyph::REPLAY }, { "play_rewind", gui::glyph::REPLAY }, { "play_watch", gui::glyph::PLAY }, { "play_watch_side", gui::glyph::EYE }, { "play_picture", gui::glyph::PICTURE },
		{ "game_ship", gui::glyph::SHIP }, { "game_build", gui::glyph::CODE }, { "game_rebuild", gui::glyph::CODE }, { "entity_hide", gui::glyph::HIDDEN }, { "entity_lock", gui::glyph::LOCK }, { "view_show_all", gui::glyph::EYE }, { "layer_hide", gui::glyph::HIDDEN }, { "layer_lock", gui::glyph::LOCK }, { "layer_select", gui::glyph::LAYERS }, { "state_save", gui::glyph::SAVE }, { "state_restore", gui::glyph::UNDO }, { "state_compare", gui::glyph::SEARCH }, { "state_delete", gui::glyph::REMOVE }, { "state_list", gui::glyph::LIST }, { "game_aspect", gui::glyph::GAME }, { "view_bookmark_set", gui::glyph::PIN }, { "view_bookmark_go", gui::glyph::CAMERA }, { "view_bookmarks", gui::glyph::LIST }, { "preset_save", gui::glyph::SAVE }, { "preset_apply", gui::glyph::CHECK }, { "preset_default", gui::glyph::PIN }, { "preset_delete", gui::glyph::REMOVE }, { "preset_list", gui::glyph::LIST }, { "tutorial_start", gui::glyph::INFO }, { "tutorial_skip", gui::glyph::STEP }, { "tutorial_stop", gui::glyph::STOP }, { "tutorial_list", gui::glyph::LIST }, { "entity_reorder", gui::glyph::HIERARCHY }, { "turned_make", gui::glyph::PICTURE }, { "turned_update", gui::glyph::REPLAY }, { "turned_check", gui::glyph::CHECK }, { "turned_use", gui::glyph::SCENE }, { "turned_open", gui::glyph::FILE }, { "code_open", gui::glyph::CODE }, { "code_edit", gui::glyph::SOURCE }, { "code_save", gui::glyph::SAVE },
		{ "game_stats", gui::glyph::LIST }, { "game_frame_rate", gui::glyph::SETTINGS }, { "scene_stats", gui::glyph::LIST },
		{ "profiler_record", gui::glyph::RECORD }, { "profiler_pause", gui::glyph::PAUSE }, { "profiler_clear", gui::glyph::REMOVE }, { "profiler_save", gui::glyph::SAVE },
		{ "profiler_open", gui::glyph::FOLDER }, { "profiler_pick", gui::glyph::CHART }, { "profiler_view", gui::glyph::ZOOM }, { "profiler_report", gui::glyph::TEXT_FILE },
		{ "content_list", gui::glyph::LIST }, { "content_show", gui::glyph::CONTENT },
		{ "interface_screen", gui::glyph::SIZE }, { "interface_show", gui::glyph::EYE }, { "interface_pick", gui::glyph::SEARCH }, { "interface_tree", gui::glyph::LIST },
		{ "interface_audit", gui::glyph::CHECK },
		{ "scene_open", gui::glyph::SCENE }, { "workspace_use", gui::glyph::LIST }, { "workspace_save", gui::glyph::SAVE }, { "zoom_in", gui::glyph::ZOOM },
		{ "zoom_out", gui::glyph::ZOOM_OUT }, { "zoom_reset", gui::glyph::SEARCH }, { "window_minimize", gui::glyph::MINIMIZE }, { "window_maximize", gui::glyph::MAXIMIZE },
		{ "window_close", gui::glyph::CLOSE_WINDOW }
	};
	const action_mark choices [ ] = {
		{ "cube", gui::glyph::BOX }, { "sphere", gui::glyph::SPHERE }, { "plane", gui::glyph::PLANE }, { "cylinder", gui::glyph::CYLINDER }, { "cone", gui::glyph::CONE },
		{ "camera", gui::glyph::CAMERA }, { "light", gui::glyph::LIGHT }, { "point_light", gui::glyph::LIGHT }, { "spot_light", gui::glyph::LIGHT }, { "system", gui::glyph::SETTINGS }, { "dark", gui::glyph::MOON }, { "light", gui::glyph::LIGHT }
	};

	if ( name == "view_show" || name == "view_close" || name == "view_move" ) {

		int32_t view = dock_view_find ( choice.get ( ) );

		return view >= 0 ? shell_view_glyph ( view ) : gui::glyph::BLANK;

	}

	if ( !choice.empty ( ) )
		for ( const action_mark& one : choices )
			if ( choice == one.name )
				return one.shape;

	for ( const action_mark& one : actions )
		if ( name == one.name )
			return one.shape;

	return gui::glyph::BLANK;

}

void workshop::shell_menu_entries ( const shell& made, const stock::text& top, stock::list < menu_entry >& out ) {

	out.clear ( );

	if ( !made.registry || !made.at )
		return;

	for ( const action_definition& one : made.registry->actions ) {

		int32_t slash = one.menu.find ( "/" );

		if ( slash <= 0 || one.menu.part ( 0, slash ) != top )
			continue;

		stock::writer line;
		stock::text why;
		bool ready = actions_needs_met ( one, *made.at, why );
		const action_argument* choice = nullptr;
		int32_t open = 0;

		line.add ( one.name );

		for ( const action_argument& argument : one.arguments ) {

			if ( !argument.required )
				continue;

			if ( argument.kind == argument_kind::ENTITY ) {

				if ( made.selected )
					line.letter ( ' ' ).add ( argument.name ).add ( "=@" ).natural ( made.selected );
				else
					ready = false;

				continue;

			}

			open++;

			if ( argument.kind == argument_kind::CHOICE )
				choice = &argument;

		}

		if ( open == 1 && choice ) {

			for ( const stock::text& value : choice->choices ) {

				menu_entry entry;
				stock::writer words;

				words.add ( one.title ).add ( ": " );

				for ( int32_t c = 0; c < value.size ( ); c++ ) {

					char letter = value [ c ] == '_' ? ' ' : value [ c ];

					words.letter ( c == 0 && letter >= 'a' && letter <= 'z' ? static_cast < char > ( letter - 32 ) : letter );

				}

				entry.words = stock::text ( words.get ( ) );
				entry.line = stock::text ( stock::writer ( ).add ( line.get ( ) ).letter ( ' ' ).add ( choice->name ).letter ( '=' ).add ( value ).get ( ) );
				entry.tip = one.description;
				entry.ready = ready;
				entry.shape = shell_action_glyph ( one.name, value );
				out.push ( entry );

			}

			continue;

		}

		menu_entry entry;

		entry.words = open > 0 ? stock::text ( stock::writer ( ).add ( one.title ).add ( PAINT_DOTS ).get ( ) ) : one.title;
		entry.keys = one.shortcut;
		entry.line = open > 0 ? stock::text ( stock::writer ( ).add ( line.get ( ) ).letter ( ' ' ).get ( ) ) : stock::text ( line.get ( ) );
		entry.asks = open > 0;
		entry.ready = ready;
		entry.tip = one.description;
		entry.shape = shell_action_glyph ( one.name, stock::text ( ) );
		out.push ( entry );

	}

	if ( !( top == "File" ) )
		return;

	int32_t listed = 0;

	for ( const hub_entry& one : made.hub_entries ) {

		if ( listed >= SHELL_RECENT_MENU )
			break;

		if ( made.at->game && one.path == made.at->game->file )
			continue;

		menu_entry entry;

		listed++;
		entry.words = stock::text ( stock::writer ( ).number ( listed ).add ( "  " ).add ( one.name ).get ( ) );
		entry.line = stock::text ( stock::writer ( ).add ( "project_open path=" ).add ( actions_quoted ( one.path ) ).get ( ) );
		entry.tip = one.place.empty ( ) ? one.path : one.place;
		entry.ready = true;
		entry.shape = one.pinned ? gui::glyph::PIN : gui::glyph::GAME;
		out.push ( entry );

	}

}

void workshop::shell_menu_titles ( shell& made ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > names;

	shell_menu_names ( made, names );

	if ( made.menu >= names.count ( ) )
		made.menu = SHELL_MENU_NONE;

	for ( int32_t i = 0; i < names.count ( ); i++ ) {

		int32_t at = ui.nodes.count ( );
		stock::text key ( stock::writer ( ).add ( "menu " ).add ( names [ i ] ).get ( ) );

		if ( gui::menu_title ( ui, key.get ( ), names [ i ].get ( ), made.menu == i ) )
			made.menu = made.menu_before == i ? SHELL_MENU_NONE : i;
		else if ( made.menu != SHELL_MENU_NONE && made.menu != i && ui.nodes [ at ].hovered )
			made.menu = i;

		if ( made.menu == i )
			made.menu_title = ui.nodes [ at ].id;

		made.caption_nodes.push ( at );

	}

}

void workshop::shell_menu_drop ( shell& made ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > names;

	if ( made.menu == SHELL_MENU_NONE )
		return;

	shell_menu_names ( made, names );

	const gui::node* title = gui::nodes_before ( ui, made.menu_title );

	if ( made.menu >= names.count ( ) || !title )
		return;

	stock::list < menu_entry > entries;
	int32_t picked = -1;

	shell_menu_entries ( made, names [ made.menu ], entries );

	float top = title->y + title->height + made.look.space_small;
	bool scrolls = false;
	float tall = shell_list_height ( made, top, entries.count ( ), made.look.space_small, scrolls );
	int32_t drop = gui::overlay ( ui, "menu", title->x, top, 0.0f, tall, gui::tone::RAISED );

	ui.nodes [ drop ].padding = made.look.space_small;
	gui::blocking ( ui, drop );

	int32_t list = gui::scroller ( ui, "entries" );

	ui.nodes [ list ].bar_room = scrolls;
	gui::size ( ui, gui::column ( ui, "least" ), MENU_LEAST_WIDTH, 0.0f );
	gui::end ( ui );

	for ( int32_t i = 0; i < entries.count ( ); i++ ) {

		int32_t at = ui.nodes.count ( );

		if ( gui::menu_item ( ui, entries [ i ].words.get ( ), entries [ i ].words.get ( ), entries [ i ].keys.get ( ), entries [ i ].ready, i ) )
			picked = i;

		gui::with_icon ( ui, at, entries [ i ].shape );
		gui::tip ( ui, at, entries [ i ].tip.get ( ) );

	}

	gui::end ( ui );
	gui::end ( ui );

	if ( picked < 0 )
		return;

	made.menu = SHELL_MENU_NONE;
	shell_menu_pick ( made, entries [ picked ] );

}

void workshop::shell_context_menu ( shell& made ) {

	gui::context& ui = made.ui;

	if ( !made.context.open )
		return;

	const world::world* in = shell_world ( made );
	world::entity one = in ? world::scenes_find ( *in, made.context.id ) : world::entity ( );

	if ( !one.valid ( ) || made.play.playing ) {

		made.context.open = false;

		return;

	}

	const char* words [ 4 ] = { "Create child", "Rename", "Move to top", "Destroy" };
	bool ready [ 4 ] = { true, true, world::hierarchy_parent ( *in, one ).valid ( ), true };
	int32_t picked = -1;
	int32_t drop = gui::overlay ( ui, "context", made.context.x, made.context.y, 0.0f, 0.0f, gui::tone::RAISED );

	ui.nodes [ drop ].padding = made.look.space_small;
	gui::blocking ( ui, drop );
	gui::size ( ui, gui::column ( ui, "least" ), MENU_LEAST_WIDTH, 0.0f );
	gui::end ( ui );

	for ( int32_t i = 0; i < 4; i++ )
		if ( gui::menu_item ( ui, words [ i ], words [ i ], i == 3 ? "Delete" : "", ready [ i ], i ) )
			picked = i;

	gui::end ( ui );

	if ( picked < 0 )
		return;

	uint64_t id = made.context.id;
	stock::writer line;

	made.context.open = false;

	if ( picked == 1 ) {

		made.renaming = id;
		made.rename_focus = true;

		return;

	}

	if ( picked == 0 )
		line.add ( "entity_create parent=@" ).natural ( id );
	else if ( picked == 2 )
		line.add ( "entity_move id=@" ).natural ( id );
	else
		line.add ( "entity_destroy id=@" ).natural ( id );

	shell_act ( made, line.get ( ) );

}

void workshop::shell_finder ( shell& made ) {

	gui::context& ui = made.ui;
	bool opening = made.finding && !made.finder_shown;

	made.finder_shown = made.finding;

	if ( !made.finding || !made.registry || !made.at )
		return;

	if ( opening ) {

		made.finder_root = made.at->game ? browsing_root ( *made.at->game ) : stock::text ( );
		made.finder_typed = stock::text ( );
		finding_files ( made.finder_root, made.finder_files );

	}

	float width = stock::min ( SHELL_FINDER_WIDTH, ui.width - made.look.space * 4.0f );
	int32_t box = gui::overlay ( ui, "finder", stock::round ( ( ui.width - width ) * 0.5f ), SHELL_MENU_HEIGHT + SHELL_TOOLS_HEIGHT + made.look.space * 2.0f, width, 0.0f, gui::tone::RAISED );

	ui.nodes [ box ].padding = made.look.space;
	ui.nodes [ box ].gap = made.look.space_small;
	gui::blocking ( ui, box );

	bool picking = made.reference.active;
	stock::text hint ( "Find actions, entities and files" );

	if ( picking )
		hint = stock::text ( stock::writer ( ).add ( "Pick " ).add ( made.reference.kind == TARGETING_ENTITY ? "an entity" : stock::text ( stock::writer ( ).add ( "a " ).add ( targeting_asset_name ( made.reference.asset ) ).get ( ) ).get ( ) ).add ( " for " ).add ( made.reference.title ).get ( ) );

	if ( picking )
		gui::label ( ui, hint.get ( ), gui::tone::TEXT_DIM );

	int32_t field = ui.nodes.count ( );
	stock::text typed;
	gui::field_end how = gui::text_field ( ui, "find", made.finder_typed.get ( ), typed );

	gui::field_hint ( ui, field, picking ? "Type to narrow" : hint.get ( ) );

	if ( opening ) {

		ui.focus = ui.nodes [ field ].id;
		ui.editing = made.finder_start;
		ui.caret = ui.editing.size ( );
		made.finder_start = stock::text ( );

	}

	if ( gui::field_kept ( how ) )
		made.finder_typed = typed;

	stock::text query = ui.focus == ui.nodes [ field ].id ? ui.editing : made.finder_typed;
	action_context here = *made.at;
	stock::list < find_hit > hits;
	const world::world* in = shell_world ( made );

	here.selection.clear ( );

	if ( made.selected )
		here.selection.push ( made.selected );

	if ( picking )
		finding_search_for ( in, made.doc ? made.doc->scene : 0, made.finder_files, made.reference, query.get ( ), hits );
	else
		finding_search ( *made.registry, here, in, made.doc ? made.doc->scene : 0, made.finder_root, made.finder_files, query.get ( ), hits );

	int32_t picked = how == gui::field_end::ENTERED && !hits.empty ( ) && hits [ 0 ].ready ? 0 : -1;
	float top = ui.nodes [ box ].place_y + made.look.space * 2.0f + made.look.control_height + made.look.space_small + ( picking ? made.look.control_height + made.look.space_small : 0.0f );
	bool scrolls = false;
	int32_t list = gui::scroller ( ui, "hits" );

	ui.nodes [ list ].grow = 0.0f;
	ui.nodes [ list ].want_height = shell_list_height ( made, top, stock::max ( 1, hits.count ( ) ), 0.0f, scrolls );

	for ( int32_t i = 0; i < hits.count ( ); i++ )
		if ( gui::menu_item ( ui, hits [ i ].words.get ( ), hits [ i ].words.get ( ), hits [ i ].detail.get ( ), hits [ i ].ready, i ) )
			picked = i;

	if ( hits.empty ( ) )
		gui::label ( ui, query.empty ( ) ? "Type to find" : "Nothing found", gui::tone::TEXT_DIM );

	gui::end ( ui );
	gui::end ( ui );

	if ( picked < 0 )
		return;

	made.finding = false;
	made.finder_shown = false;
	ui.focus = 0;

	if ( picking ) {

		shell_reference_pick ( made, hits [ picked ] );

		return;

	}

	shell_finder_pick ( made, hits [ picked ] );

}

void workshop::shell_carry ( shell& made ) {

	gui::context& ui = made.ui;
	file_carry& carry = made.carrying;

	if ( carry.path.empty ( ) )
		return;

	if ( ui.keys.escape ) {

		carry = file_carry ( );

		return;

	}

	float px = ui.pointer.x;
	float py = ui.pointer.y;

	if ( !ui.pointer.down ) {

		if ( carry.moving )
			shell_carry_drop ( made, px, py );

		made.carrying = file_carry ( );

		return;

	}

	if ( !carry.moving && stock::abs ( px - carry.from_x ) + stock::abs ( py - carry.from_y ) > SHELL_CARRY_START )
		carry.moving = true;

	if ( !carry.moving )
		return;

	bool over_scene = made.scene_drop.seen && gui::input_hits ( ui.pointer, made.scene_drop.x, made.scene_drop.y, made.scene_drop.width, made.scene_drop.height );
	bool over_tree = made.tree_drop.seen && gui::input_hits ( ui.pointer, made.tree_drop.x, made.tree_drop.y, made.tree_drop.width, made.tree_drop.height );
	content::asset_kind kind = content::kinds_of ( carry.path );
	gui::glyph shape = kind == content::asset_kind::PICTURE ? gui::glyph::PICTURE : kind == content::asset_kind::SOUND ? gui::glyph::SOUND : kind == content::asset_kind::MODEL ? gui::glyph::BOX : gui::glyph::FILE;
	int32_t ghost = gui::overlay ( ui, "carrying", px + SHELL_CARRY_OFFSET, py + SHELL_CARRY_OFFSET, 0.0f, 0.0f, gui::tone::RAISED );

	ui.nodes [ ghost ].padding = made.look.space_small;
	ui.nodes [ ghost ].gap = made.look.space_small;
	ui.nodes [ ghost ].outlined = true;
	gui::with_icon ( ui, gui::label ( ui, stock::path_name ( carry.path ).get ( ) ), shape );
	gui::label ( ui, over_scene ? "Drop to place it here" : over_tree ? "Drop to place it at the middle of the scene" : "Drag onto the scene or the hierarchy", gui::tone::TEXT_DIM );
	gui::end ( ui );

}

bool workshop::shell_carry_drop ( shell& made, float px, float py ) {

	const drop_area& scene = made.scene_drop;
	const drop_area& tree = made.tree_drop;
	gui::pointer_state at = made.ui.pointer;
	stock::writer line;

	line.add ( "entity_place path=" ).add ( actions_quoted ( made.carrying.path ) );

	if ( scene.seen && gui::input_hits ( at, scene.x, scene.y, scene.width, scene.height ) ) {

		if ( made.scene_3d ) {

			double from [ 3 ] = { };
			float toward [ 3 ] = { };

			views_space_ray ( made.orbit, scene.x, scene.y, scene.width, scene.height, px, py, from, toward );

			bool ground = toward [ 1 ] < -SHELL_CARRY_LEVEL;
			double reach = ground ? -from [ 1 ] / static_cast < double > ( toward [ 1 ] ) : SHELL_CARRY_REACH;
			double where [ 3 ] = { };

			for ( int32_t i = 0; i < 3; i++ )
				where [ i ] = stock::round ( ( from [ i ] + static_cast < double > ( toward [ i ] ) * reach ) * 1000.0 ) / 1000.0;

			if ( ground )
				where [ 1 ] = 0.0;

			line.add ( " x=" ).real ( where [ 0 ] ).add ( " y=" ).real ( where [ 1 ] ).add ( " z=" ).real ( where [ 2 ] ).add ( " space=3d" );

		} else {

			double wx = 0.0;
			double wy = 0.0;

			views_scene_to_world ( made.camera, scene.x, scene.y, scene.width, scene.height, px, py, wx, wy );
			line.add ( " x=" ).real ( stock::round ( wx * 1000.0 ) / 1000.0 ).add ( " y=" ).real ( stock::round ( wy * 1000.0 ) / 1000.0 ).add ( " space=2d" );

		}

	} else if ( tree.seen && gui::input_hits ( at, tree.x, tree.y, tree.width, tree.height ) ) {

		line.add ( made.scene_3d ? " space=3d" : " space=2d" );

	} else {

		return false;

	}

	shell_act ( made, line.get ( ) );

	return true;

}

void workshop::shell_reference_pick ( shell& made, const find_hit& hit ) {

	find_target target = made.reference;
	stock::text values;

	made.reference.active = false;

	if ( target.kind == TARGETING_ENTITY )
		values = hit.id ? stock::text ( stock::writer ( ).letter ( '@' ).natural ( hit.id ).get ( ) ) : stock::text ( "none" );
	else
		values = targeting_text_value ( hit.line );

	shell_act ( made, stock::text ( stock::writer ( ).add ( "field_set id=@" ).natural ( target.entity ).add ( " field=" ).add ( target.field ).add ( " values=" ).add ( actions_quoted ( values ) ).get ( ) ).get ( ) );

}

void workshop::shell_finder_pick ( shell& made, const find_hit& hit ) {

	if ( hit.kind == FINDING_ENTITY ) {

		made.selected = hit.id;

		const world::world* in = shell_world ( made );
		world::entity one = in ? world::scenes_find ( *in, hit.id ) : world::entity ( );

		if ( one.valid ( ) )
			made.status = stock::text ( stock::writer ( ).add ( "Selected " ).add ( naming_title ( *in, one ) ).get ( ) );

		return;

	}

	if ( hit.kind == FINDING_FILE && hit.path.ends ( ".scene" ) ) {

		shell_act ( made, stock::text ( stock::writer ( ).add ( "scene_open path=" ).add ( actions_quoted ( hit.path ) ).get ( ) ).get ( ) );

		return;

	}

	if ( hit.kind == FINDING_FILE ) {

		made.content_folder = stock::path_parent ( hit.path );
		made.content_picked = hit.path;
		shell_show ( made, dock_view::CONTENT );

		return;

	}

	if ( hit.asks ) {

		made.console_wants = hit.line;
		shell_show ( made, dock_view::CONSOLE );

		return;

	}

	shell_act ( made, hit.line.get ( ) );

}

void workshop::shell_row_marks ( shell& made ) {

	gui::context& ui = made.ui;

	if ( !made.row_dragging.moving )
		return;

	const world::world* in = shell_world ( made );
	world::entity one = in ? world::scenes_find ( *in, made.row_dragging.id ) : world::entity ( );

	for ( const row_place& place : made.rows ) {

		if ( place.id == made.row_dragging.id || !dock_box_hit ( place.box, ui.pointer.x, ui.pointer.y ) )
			continue;

		int32_t edge = views_hierarchy_edge ( made, place, ui.pointer.y );

		if ( edge == 0 )
			gui::overlay ( ui, "row drop", place.box.x, place.box.y, place.box.width, place.box.height, gui::tone::ACCENT_SOFT );
		else
			gui::overlay ( ui, "row drop", place.box.x, edge < 0 ? place.box.y - HIERARCHY_LINE * 0.5f : place.box.y + place.box.height - HIERARCHY_LINE * 0.5f, place.box.width, HIERARCHY_LINE, gui::tone::ACCENT );

		gui::end ( ui );

	}

	int32_t ghost = gui::overlay ( ui, "row ghost", ui.pointer.x + SHELL_GHOST_OFFSET, ui.pointer.y + SHELL_GHOST_OFFSET, 0.0f, 0.0f, gui::tone::RAISED );

	ui.nodes [ ghost ].padding = made.look.space_small;
	ui.nodes [ ghost ].inset = made.look.space_small;
	gui::label ( ui, one.valid ( ) ? naming_title ( *in, one ).get ( ) : "" );
	gui::end ( ui );

}

void workshop::shell_rows ( shell& made ) {

	made.rows.clear ( );

	for ( row_place place : made.rows_building ) {

		const gui::node& one = made.ui.nodes [ place.node ];

		place.box.x = one.x;
		place.box.y = one.y;
		place.box.width = one.width;
		place.box.height = one.height;
		made.rows.push ( place );

	}

	made.rows_building.clear ( );

	if ( made.rows_panel < 0 )
		return;

	const gui::node& panel = made.ui.nodes [ made.rows_panel ];

	made.rows_box.x = panel.x;
	made.rows_box.y = panel.y;
	made.rows_box.width = panel.width;
	made.rows_box.height = panel.height;

}

void workshop::shell_menu_pick ( shell& made, const menu_entry& entry ) {

	if ( entry.asks ) {

		made.console_wants = entry.line;
		shell_show ( made, dock_view::CONSOLE );

		return;

	}

	shell_act ( made, entry.line.get ( ) );

}

void workshop::shell_status ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t bar = gui::row ( ui, "status" );

	ui.nodes [ bar ].padding = SHELL_STATUS_PADDING;
	ui.nodes [ bar ].inset = made.look.space + made.look.space_small;
	gui::size ( ui, bar, 0.0f, SHELL_STATUS_HEIGHT );
	gui::align ( ui, bar, gui::node_align::CENTER );
	stock::text said = made.status;

	if ( !said.empty ( ) && said [ 0 ] >= 'a' && said [ 0 ] <= 'z' )
		said = stock::text ( stock::writer ( ).letter ( static_cast < char > ( said [ 0 ] - 32 ) ).add ( said.get ( ) + 1 ).get ( ) );

	int32_t message = gui::label ( ui, said.get ( ), made.status_wrong ? gui::tone::TEXT : gui::tone::TEXT_DIM );

	gui::with_icon ( ui, message, made.status_wrong ? gui::glyph::WARNING : gui::glyph::CHECK, made.status_wrong ? gui::tone::WARNING : gui::tone::TEXT_DIM );
	gui::grow ( ui, message, 1.0f );
	gui::keep_start ( ui, message );

	if ( made.play.playing ) {

		stock::writer ticks;

		ticks.add ( made.play.paused ? "Paused at tick " : "Playing, tick " ).number ( made.play.ticks );
		shell_status_part ( made, "play", ticks.get ( ), made.play.paused ? gui::glyph::PAUSE : gui::glyph::PLAY );

	} else if ( made.doc ) {

		stock::writer steps;
		bool dirty = journal_dirty ( *made.doc );

		steps.number ( made.doc->at ).add ( made.doc->at == 1 ? " step" : " steps" );
		shell_status_part ( made, "steps", steps.get ( ), gui::glyph::REPLAY );
		shell_status_part ( made, "saved", dirty ? "Not saved" : "Saved", dirty ? gui::glyph::SAVE : gui::glyph::CHECK );

	}

	if ( made.code_building )
		shell_status_part ( made, "building", "Building game code", gui::glyph::CODE );

	if ( made.changes.job_kind != VERSIONING_JOB_NONE )
		shell_status_part ( made, "git", stock::text ( stock::writer ( ).add ( "Git: " ).add ( made.changes.doing.empty ( ) ? stock::text ( "working" ) : made.changes.doing ).get ( ) ).get ( ), gui::glyph::BRANCH );

	if ( stock::abs ( made.zoom - 1.0f ) > 0.001f )
		shell_status_part ( made, "zoom", stock::text ( stock::writer ( ).number ( stock::round_to_int64 ( static_cast < double > ( made.zoom ) * 100.0 ) ).letter ( '%' ).get ( ) ).get ( ), gui::glyph::ZOOM );

	gui::end ( ui );

}

void workshop::shell_status_part ( shell& made, const char* key, const char* words, gui::glyph shape ) {

	gui::context& ui = made.ui;
	stock::writer rule_key;

	rule_key.add ( key ).add ( " rule" );

	int32_t rule = gui::column ( ui, rule_key.get ( ) );

	ui.nodes [ rule ].fill = gui::tone::BORDER;
	ui.nodes [ rule ].want_width = 1.0f;
	ui.nodes [ rule ].want_height = SHELL_STATUS_RULE;
	gui::end ( ui );

	int32_t part = gui::label ( ui, words, gui::tone::TEXT_DIM );

	ui.nodes [ part ].inset = made.look.space + made.look.space_small;
	gui::with_icon ( ui, part, shape, gui::tone::TEXT_DIM );

}

void workshop::shell_act ( shell& made, const char* line ) {

	choosing_settle ( made );

	stock::list < uint64_t > before = made.at->selection;
	action_result done = actions_command ( *made.registry, *made.at, line );
	bool changed = before.count ( ) != made.at->selection.count ( );

	for ( int32_t i = 0; !changed && i < before.count ( ); i++ )
		changed = before [ i ] != made.at->selection [ i ];

	if ( changed )
		choosing_adopt ( made, made.at->selection );
	stock::writer said;

	said.add ( line ).add ( done.fine ? ": " : ": refused, " ).add ( done.message );
	shell_say ( made, done.message.get ( ) );
	made.status_wrong = !done.fine;
	made.log.back ( ) = stock::text ( said.get ( ), said.size ( ) );

	uint64_t picked = done.fine && done.value.starts ( "@" ) ? actions_id ( done.value.get ( ) ) : 0;

	if ( picked )
		made.selected = picked;

	if ( made.selected && made.doc && !journal_entity ( *made.doc, made.selected ).valid ( ) )
		made.selected = 0;

}

void workshop::shell_dropped ( shell& made, const stock::list < stock::text >& files ) {

	if ( files.empty ( ) || !made.registry || !made.at )
		return;

	if ( !made.at->game ) {

		shell_say ( made, "open a project to import files into it" );
		made.status_wrong = true;

		return;

	}

	stock::text folder;
	stock::text why;

	if ( !imports_folder ( *made.at, "", folder, why ) ) {

		shell_say ( made, why.get ( ) );
		made.status_wrong = true;

		return;

	}

	content::intake_ask ( made.intake, browsing_root ( *made.at->game ), files, folder );
	shell_show ( made, dock_view::CONTENT );

}

void workshop::shell_files_changed ( shell& made, const stock::text& root, const stock::list < os::watch_event >& changes, stock::list < stock::text >& reload ) {

	bool rescan = false;
	stock::group < stock::text > changed;

	reload.clear ( );

	for ( const os::watch_event& one : changes ) {

		if ( one.change == os::watch_change::OVERFLOW ) {

			rescan = true;

			continue;

		}

		stock::text path = stock::path_normalize ( stock::path_join ( root, one.path ) );
		bool side = content::sidecars_is ( path );
		content::asset_kind kind = content::kinds_of ( path );

		content::link_file named;

		named.path = path;
		named.kind = kind;
		named.role = content::links_role ( path );

		if ( content::links_names ( named ) || ( one.change != os::watch_change::CHANGED && ( side || kind != content::asset_kind::NONE || one.change == os::watch_change::RENAMED ) ) )
			rescan = true;

		stock::text source = side ? content::sidecars_source ( path ) : path;

		if ( content::kinds_of ( source ) != content::asset_kind::NONE && ( side ? os::file_exists ( source ) : one.change != os::watch_change::REMOVED ) && changed.add ( source ) )
			reload.push ( source );

		if ( stock::path_name ( path ) == DEFAULTS_FILE )
			made.defaults_changed.push ( stock::path_parent ( path ) );

		if ( animation::shelf_refresh ( path.get ( ) ) )
			shell_say ( made, stock::text ( stock::writer ( ).add ( "reloaded " ).add ( stock::path_name ( path ) ).get ( ) ).get ( ) );

	}

	if ( rescan )
		shell_assets ( made );

	if ( !changes.empty ( ) ) {

		made.content_read_at = -1000000;
		made.content_tree_at = -1000000;

	}

}

void workshop::shell_defaults_changed ( shell& made, stock::list < stock::text >& reload ) {

	if ( made.intake.busy )
		return;

	stock::group < stock::text > folders;
	stock::group < stock::text > listed;

	for ( const stock::text& one : reload )
		listed.add ( one );

	for ( const stock::text& folder : made.defaults_changed ) {

		stock::list < content::folder_default > given;
		stock::text why;

		if ( !folders.add ( folder ) )
			continue;

		if ( !content::defaults_load ( folder, given, why ) )
			shell_say ( made, why.get ( ) );

		for ( const content::asset_record& record : made.intake.base.records )
			if ( content::known_has ( record.kind ) && stock::path_holds ( folder, record.path ) && listed.add ( record.path ) )
				reload.push ( record.path );

	}

	made.defaults_changed.clear ( );

}

void workshop::shell_assets ( shell& made ) {

	if ( made.at && made.at->game )
		content::intake_ask ( made.intake, browsing_root ( *made.at->game ), stock::list < stock::text > ( ), stock::text ( ) );

}

void workshop::shell_intake ( shell& made ) {

	if ( content::intake_take ( made.intake ) ) {

		made.content_unused.clear ( );

		for ( const content::link_file& one : made.intake.links.files )
			if ( content::links_unused ( one ) )
				made.content_unused.add ( one.path );

		shell_brought ( made );

	}

	content::intake_next ( made.intake );

	if ( !made.intake.busy || made.intake.order.files.empty ( ) )
		return;

	stock::writer said;
	int32_t total = made.intake.progress.total.load ( );

	if ( total > 0 )
		said.add ( "Importing " ).number ( made.intake.progress.done.load ( ) ).add ( " of " ).number ( total );
	else
		said.add ( "Looking through the files to import" );

	made.status = stock::text ( said.get ( ) );
	made.status_wrong = false;

}

void workshop::shell_brought ( shell& made ) {

	const content::intake& run = made.intake;

	if ( !run.order.files.empty ( ) ) {

		action_result done;
		stock::writer said;

		done.fine = imports_report ( run.brought, run.order.folder, done );
		said.add ( "content_import" ).add ( done.fine ? ": " : ": refused, " ).add ( done.message );
		shell_say ( made, done.message.get ( ) );
		made.status_wrong = !done.fine;
		made.log.back ( ) = stock::text ( said.get ( ), said.size ( ) );

		int32_t end = done.value.find ( "\t" );

		if ( done.fine && end > 0 )
			made.content_picked = done.value.part ( 0, end );

		made.content_read_at = -1000000;
		made.content_tree_at = -1000000;

	}

	if ( !run.fine ) {

		made.log.push ( run.why );

		return;

	}

	for ( const stock::text& one : run.scan.problems )
		made.log.push ( one );

	int32_t followed = made.doc ? imports_follow ( run.base, *made.doc->in ) : 0;

	if ( followed > 0 )
		made.log.push ( stock::text ( stock::writer ( ).add ( "content: " ).number ( followed ).add ( followed == 1 ? " field of the scene follows its moved file" : " fields of the scene follow their moved files" ).get ( ) ) );

	if ( run.scan.made + run.scan.adopted + run.scan.renewed + run.scan.dropped == 0 )
		return;

	made.log.push ( stock::text ( stock::writer ( ).add ( "content: " ).number ( run.scan.found ).add ( " assets, " ).number ( run.scan.made ).add ( " new, " ).number ( run.scan.adopted ).add ( " moved, " ).number ( run.scan.renewed ).add ( " given new ids, " ).number ( run.scan.dropped ).add ( " left behind removed" ).get ( ) ) );

}
void workshop::shell_say ( shell& made, const char* words ) {

	made.status = stock::text ( words ? words : "" );
	made.status_wrong = false;

	if ( made.log.count ( ) >= SHELL_LOG_MOST ) {

		stock::list < stock::text > kept;

		for ( int32_t i = SHELL_LOG_MOST / 2; i < made.log.count ( ); i++ )
			kept.push ( stock::move ( made.log [ i ] ) );

		made.log_seen -= made.log.count ( ) - kept.count ( );
		made.log_seen = made.log_seen < 0 ? 0 : made.log_seen;
		made.log = stock::move ( kept );

	}

	made.log.push ( made.status );

}

bool workshop::shell_shortcut ( shell& made, const char* chord ) {

	if ( !made.registry || !chord || !chord [ 0 ] || made.flying )
		return false;

	if ( views_joints_shortcut ( made, chord ) || views_picking_shortcut ( made, chord ) )
		return true;

	for ( const action_definition& one : made.registry->actions ) {

		if ( one.shortcut.empty ( ) || !( one.shortcut == chord ) )
			continue;

		choosing_settle ( made );

		if ( made.chosen.count ( ) > 1 && !one.many.empty ( ) ) {

			shell_act ( made, one.many.get ( ) );

			return true;

		}

		stock::writer line;

		line.add ( one.name );

		for ( const action_argument& argument : one.arguments )
			if ( argument.required && argument.kind == argument_kind::ENTITY && argument.name == "id" && made.selected )
				line.add ( " id=@" ).natural ( made.selected );

		shell_act ( made, line.get ( ) );

		return true;

	}

	int32_t slot = -1;
	bool setting = false;

	if ( bookmarking_key ( chord, slot, setting ) && made.doc ) {

		shell_act ( made, stock::text ( stock::writer ( ).add ( setting ? "view_bookmark_set slot=" : "view_bookmark_go slot=" ).number ( slot ).get ( ) ).get ( ) );

		return true;

	}

	stock::text alias = keying_alias ( chord );

	return !( alias == chord ) && shell_shortcut ( made, alias.get ( ) );

}

const world::world* workshop::shell_world ( const shell& made ) {

	if ( made.play.playing && made.play.in )
		return made.play.in;

	return made.doc ? made.doc->in : nullptr;

}

void workshop::shell_play ( shell& made, bool on ) {

	if ( !on ) {

		shell_capture ( made, false );
		shell_act ( made, "play_stop" );

		return;

	}

	shell_act ( made, "play_start" );

}

void workshop::shell_play_ticks ( shell& made, int32_t ticks ) {

	for ( int32_t i = 0; i < ticks && made.play.playing; i++ ) {

		const input::device_frame* held = made.captured ? &made.held : nullptr;

		if ( !( made.network.running ? networking_tick ( made.network, held ) : play::play_tick ( made.play, held ) ) ) {

			made.status = made.play.problem;
			made.play.paused = true;

			return;

		}

		if ( !made.takes.empty ( ) && made.play.in )
			takes_tick ( made.takes, *made.play.in, made.play.ticks );

	}

}

void workshop::shell_marks_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	const shell& made = *static_cast < const shell* > ( given );
	const play::play_past& past = made.play.past;
	double long_for = static_cast < double > ( past.last - past.first );

	for ( const world::replay_mark& one : made.play.watch.tape.marks ) {

		if ( one.from > past.last || one.to < past.first )
			continue;

		float from = static_cast < float > ( stock::max ( one.from - past.first, 0ll ) / long_for ) * width;
		float to = static_cast < float > ( stock::min ( one.to - past.first, past.last - past.first ) / long_for ) * width;

		graphics::canvas_rectangle ( paint, x + stock::min ( from, width - SHELL_MARK_LEAST ), y, stock::max ( to - from, SHELL_MARK_LEAST ), height, gui::style_color ( made.look, gui::tone::WARNING ) );

	}

}

void workshop::shell_presses ( shell& made, int64_t until, int64_t began ) {

	int64_t ended = os::clock_now ( );

	if ( made.network.running )
		match::joined_presses ( *made.network.guests [ made.network.steered ], made.presses, until, began, ended );
	else
		play::delays_tick ( made.presses, until, began, ended, -1 );

}

bool workshop::shell_profile_frame ( shell& made, int64_t draws, int64_t triangles, uint64_t gpu_frame ) {

	bool was = made.profiling.capture.recording;

	profiling_keep ( made.profiling, made.stats_shown || made.profiling.overlay_scene );

	if ( !was || !made.profiling.capture.recording )
		return false;

	tools::profile_counts counts;
	const world::world* in = shell_world ( made );

	counts.draws = draws;
	counts.triangles = triangles;
	counts.gpu_frame = gpu_frame;
	counts.entities = in ? world::world_count ( *in ) : 0;
	networking_counts ( made.network, counts );
	mixing_counts ( made.mixing, made.profiling.capture, counts );

	if ( made.play.playing && made.presses.known )
		for ( int32_t i = 0; i < DELAYS_STAGES; i++ )
			counts.press [ i ] = static_cast < int32_t > ( made.presses.last [ i ] / 1000 );

	return profiling_frame ( made.profiling, counts );

}

void workshop::shell_capture ( shell& made, bool on ) {

	bool wanted = on && made.play.playing && made.play.controlled;

	if ( wanted == made.captured )
		return;

	made.captured = wanted;
	made.held = input::device_frame ( );

	if ( wanted )
		made.status = stock::text ( "Keys go to the game; Esc gives them back" );
	else if ( made.play.playing )
		made.status = stock::text ( "Keys are the editor's again" );

}