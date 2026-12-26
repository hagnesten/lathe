#include "workshop/shell/shell.h"
#include "workshop/viewing/viewing.h"
#include "workshop/menu_marks/menu_marks.h"
#include "workshop/logbook/logbook.h"
#include "graphics/baked/keeping/keeping.h"
#include "play/looking/looking.h"
#include "animation/reaching/reaching.h"
#include "workshop/views/adding/adding.h"
#include "workshop/views/coding/coding.h"
#include "workshop/views/filing/filing.h"
#include "workshop/views/dicing/dicing.h"
#include "workshop/views/scening/scening.h"
#include "workshop/views/tabbing/tabbing.h"
#include "workshop/views/items/items.h"
#include "workshop/views/hierarchy/hierarchy.h"
#include "tools/profiler/marks/marks.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "content/kinds/kinds.h"
#include "animation/skeletal/shelf/shelf.h"
#include "content/naming/naming.h"
#include "content/settings/ruling/ruling.h"
#include "world/assets/assets.h"
#include "workshop/views/code/code.h"
#include "workshop/views/start/start.h"
#include "workshop/views/leaving/leaving.h"
#include "workshop/views/output/output.h"
#include "workshop/views/new_scene/new_scene.h"
#include "workshop/choosing/choosing.h"
#include "workshop/views/joints/joints.h"
#include "workshop/views/picking/picking.h"
#include "workshop/views/sharing/sharing.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/scenes/scenes.h"
#include "workshop/browsing/browsing.h"
#include "workshop/querying/querying.h"
#include "workshop/imports/imports.h"
#include "workshop/sharing/orders/orders.h"
#include "workshop/arranging/arranging.h"
#include "workshop/shaping/shaping.h"
#include "workshop/keying/keying.h"
#include "workshop/making/making.h"
#include "workshop/filming/filming.h"
#include "workshop/vaults/vaults.h"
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
#include "stock/memory/bytes/bytes.h"
#include "os/time/clock/clock.h"
#include "fonts/text/spares/spares.h"
#include "stock/strings/writer/writer.h"
#include "stock/strings/paths/paths.h"

play::play_state& workshop::shell_steered ( shell& made ) {

	return made.network.running ? *made.network.guests [ made.network.steered ]->play : made.play;

}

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
	at.sharing = &made.sharing;
	at.assistant = &made.assistant;
	at.modules = &made.modules;
	at.layout = &made.layout;
	at.layout_past = &made.layout_past;
	at.zoom = &made.zoom;
	at.handles = &made.handles;
	at.brush = &made.scene.brush;
	at.weights = &made.scene.weights;
	at.molds = &made.scene.molds;
	at.grains = &made.scene.grains;
	at.cells = &made.scene.cells;
	at.animation = &made.animation;
	at.profiling = &made.profiling;
	at.gauging = &made.gauging;
	at.chopping = &made.chopping;
	at.stepping = &made.stepping;
	at.machine = &made.machine;
	at.wiring = &made.wiring;
	at.roving = &made.roving;
	at.rehearsals = made.rehearsals;
	at.mixing = &made.mixing;
	at.toning = &made.toning;
	at.cutting = &made.cutting;
	at.looking = &made.looking;
	at.trying = &made.trying;
	at.surfacing = &made.surfacing;
	at.planting = &made.planting;
	at.graphing = &made.graphing;
	at.rows = &made.table_file;
	at.single = &made.single_wanted;
	at.window_wanted = &made.window_wanted;
	at.theme = &made.theme_mode;
	at.folded = &made.folded_sections;
	at.columns = &made.hierarchy.columns;
	at.code_file = &made.code.wanted;
	at.code_line = &made.code.wanted_line;
	at.code_save = &made.code.save_wanted;
	at.stats_shown = &made.stats_shown;
	at.log_pausing = &made.logbook.pausing;
	at.frame_cap = &made.frame_cap;
	at.game_shape = &made.game_shape;
	at.handset = &made.handset;
	at.still = &made.still;
	at.later = &made.later;
	at.scene_part = &made.scene_part;
	at.hdr_range = &made.hdr_range;
	at.shipped = &made.shipped;
	at.content = &made.content.folder;
	at.content_search = &made.content.search;
	at.finding = &made.finder.open;
	at.reference = &made.finder.target;
	at.kept = &made.kept;
	at.takes = &made.takes;
	at.scene_asked = &made.new_scene.asked;
	at.import_asked = &made.import_asked;
	at.parcel = &made.parcel;
	at.script_asked = &made.script_asked;
	at.intake = &made.intake;
	at.checks = &made.checks;
	at.analysis = &made.analysis;
	at.vault = &made.vault;
	at.films = &made.films;
	at.charts = &made.charts;
	at.project_asked = &made.project_asked;
	at.project_wanted = &made.hub_choice;
	at.start_wanted = &made.start_wanted;
	at.changes = &made.changes;
	at.code_docs = &made.code.docs;
	at.references = &made.references.hits;
	at.references_name = &made.references.name;
	at.check_off = &made.check_off;
	at.player_wanted = &made.player_wanted;
	at.code_editor = &made.code_editor;
	at.tile_size = &made.content.tile_size;
	at.code_paint = &made.code_paint;
	at.editor_paint = &made.editor_paint;
	at.phrases = &made.phrases;
	made.ui.phrases = &made.phrases;
	at.settings_page = &made.settings_page;
	at.settings_row = &made.settings_row;
	at.output_source = &made.output_source;
	at.output_seen = &made.output_seen;
	at.hiding = &made.hiding;
	at.measure = &made.scene.measure;
	at.shelving = &made.shelving;
	at.flat_camera = &made.scene.camera;
	at.orbit = &made.scene.orbit;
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

void workshop::shell_sharing ( shell& made ) {

	share_session& of = made.sharing;
	share_state before = of.state;

	of.mine.space = made.scene.space;
	of.mine.chosen.clear ( );

	if ( made.scene.space ) {

		stock::bytes_copy ( of.mine.at, made.scene.orbit.pivot, sizeof ( of.mine.at ) );
		of.mine.yaw = made.scene.orbit.yaw;
		of.mine.pitch = made.scene.orbit.pitch;
		of.mine.reach = made.scene.orbit.distance;

	} else {

		of.mine.at [ 0 ] = made.scene.camera.x;
		of.mine.at [ 1 ] = made.scene.camera.y;
		of.mine.reach = static_cast < float > ( made.scene.camera.scale );

	}

	if ( made.selected )
		of.mine.chosen.push ( made.selected );

	for ( uint64_t one : made.chosen )
		if ( one != made.selected && of.mine.chosen.count ( ) < SHARING_CHOSEN_MOST )
			of.mine.chosen.push ( one );

	int64_t now = os::clock_now ( );

	sharing_update ( of, now );

	bool first = !of.shown;

	if ( const share_place* place = sharing_look_next ( of ) )
		views_sharing_look ( made, *place, first );

	if ( of.state != before )
		shell_say ( made, of.problem.empty ( ) ? orders_state ( of ) : of.problem.get ( ) );

	if ( assisting_update ( made.assistant, of, now ) )
		shell_say ( made, made.assistant.lines.back ( ).voice == assistant_voice::FAILED ? "the assistant's program failed" : "the assistant is done" );

	if ( made.selected && made.doc && of.state == share_state::OPEN && !journal_entity ( *made.doc, made.selected ).valid ( ) )
		made.selected = 0;

}

void workshop::shell_frame ( shell& made, float width, float height, const gui::pointer_state& pointer ) {

	tools::mark_scope shelling ( "shell", tools::mark_group::EDITOR );
	gui::context& ui = made.ui;

	ui.icons = made.icons;
	made.ramping.seen_count = 0;
	made.bending.seen_count = 0;
	shell_theme_apply ( made );
	shell_sharing ( made );

	if ( made.play.playing != made.was_playing ) {

		shell_show ( made, made.play.playing ? dock_view::GAME : dock_view::SCENE );
		made.was_playing = made.play.playing;

	}

	if ( !made.code.wanted.empty ( ) )
		shell_show ( made, dock_view::CODE );

	if ( made.changes.job_kind != VERSIONING_JOB_NONE || !made.changes.queue.empty ( ) )
		versioning_poll ( made.changes );

	views_code_check ( made );
	mixing_listen ( made.mixing, made.play );
	trying_follow ( made.trying, made.play.playing );

	if ( made.at && made.at->game )
		looking_follow ( made.looking, made.cinema, browsing_root ( *made.at->game ), made.play.aloud, made.play.playing );

	if ( made.doc && made.doc->in && !made.play.playing ) {

		animation::reaching_solve_all ( *made.doc->in );
		shaping_still ( *made.doc->in, made.animation.figure, made.shaped );
		cels_settle ( *made.doc, made.celled );

	}

	if ( made.code.save_wanted ) {

		made.code.save_wanted = false;

		if ( made.code.active < 0 )
			shell_say ( made, "no code file is open to save" );
		else
			views_code_save ( made, made.code.active );

	}

	if ( made.at && made.at->game && !( made.at->game->file == made.assets_seen ) ) {

		made.assets_seen = made.at->game->file;
		shell_assets ( made );

	}

	shell_intake ( made );
	shell_checked ( made );
	shell_analyzed ( made );
	shell_vault ( made );
	shell_films ( made );
	shell_charts ( made );

	if ( made.doc && !( made.doc->name == made.scene_seen ) ) {

		made.scene_seen = made.doc->name;
		made.selected = 0;
		made.hierarchy.renaming = 0;
		made.context.open = false;
		made.scene.camera.framed = false;
		made.scene.orbit.framed = false;
		made.scene.chosen = false;
		shell_patterns ( made );

	}

	if ( made.font && made.font->spares )
		fonts::spares_lean ( *made.font->spares, made.phrases.table.code.get ( ) );

	gui::nodes_begin ( ui, made.look, made.font, width, height, pointer );

	if ( made.hub ) {

		int32_t bar = gui::row ( ui, "bar", made.look.space );

		made.cursor = SHELL_CURSOR_ARROW;
	made.code.pointed = false;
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
	made.code.pointed = false;
	made.menu_before = made.menu;

	if ( made.menu != SHELL_MENU_NONE && ( ui.keys.escape || ( started && !gui::nodes_over_block ( ui ) ) ) )
		made.menu = SHELL_MENU_NONE;

	if ( made.context.open && ( ui.keys.escape || ( ( started || ( ui.pointer.right && !ui.was_right ) ) && !gui::nodes_over_block ( ui ) ) ) )
		made.context.open = false;

	if ( made.finder.open && made.finder.shown && ( ui.keys.escape || ( started && !gui::nodes_over_block ( ui ) ) ) ) {

		made.finder.open = false;
		made.finder.target.active = false;
		made.finder.shown = false;
		ui.focus = 0;

	}

	choosing_settle ( made );
	made.rows_building.clear ( );
	made.rows_panel = -1;
	made.scene_drop.seen = false;
	made.tree_drop.seen = false;
	made.viewer_drop.seen = false;

	made.items_building.clear ( );
	views_items_drag ( made );
	shell_drag ( made );
	shell_bar ( made );

	int32_t middle = gui::row ( ui, "middle", 0.0f, made.look.space_small );

	gui::grow ( ui, middle, 1.0f );
	made.building.clear ( );

	if ( made.layout.root != DOCK_NONE )
		gui::grow ( ui, shell_dock ( made, made.layout.root, 0 ), 1.0f );

	retracing_size_end ( made.layout_past, made.doc, made.layout, ui.frame );
	gui::end ( ui );
	shell_status ( made );
	shell_windows ( made );
	shell_menu_drop ( made );
	shell_context_menu ( made );
	shell_finder ( made );
	views_adding ( made );
	views_tabbing ( made );
	views_coding_menu ( made );
	views_filing_menu ( made );
	views_scening_menu ( made );
	views_new_scene ( made );
	views_leaving ( made );
	shell_drop_marks ( made );
	shell_row_marks ( made );
	views_items_marks ( made );
	shell_carry ( made );
	gui::floating ( ui );
	gui::nodes_end ( ui );
	shell_places ( made );
	shell_rows ( made );
	views_items_places ( made );
	ui.keys = gui::keyboard_state ( );
	shell_text_cursor ( made );

}

bool workshop::shell_leave_project ( shell& made ) {

	for ( int32_t i = 0; i < made.code.docs.count ( ); i++ )
		if ( writing_dirty ( made.code.docs [ i ] ) && !views_code_save ( made, i ) )
			return false;

	if ( made.play.playing )
		shell_play ( made, false );

	networking_end ( made.network );
	play::play_controls_drop ( made.play );
	made.toning.path = stock::text ( );
	made.cutting.path = stock::text ( );
	looking_clear ( made.looking );
	looking_dark ( made.cinema );
	play::hearing_stop ( made.trying.hearing );
	shell_capture ( made, false );
	content::intake_drop ( made.intake );
	made.parcel = parcel_clash ( );
	content::checking_drop ( made.checks );
	content::vaulting_drop ( made.vault );

	for ( rehearsal& kept : made.rehearsals )
		rehearsing_close ( kept );

	films::making_drop ( made.films );
	graphics::working_drop ( made.charts.job );
	singles_drop ( made.single );
	made.single.path = stock::text ( );
	static_cast < shell_project& > ( made ) = shell_project ( );
	made.menu = SHELL_MENU_NONE;
	made.ui.focus = 0;

	return true;

}

void workshop::shell_built ( shell& made, const code::problems& report ) {

	made.errors.built = report;
	made.errors.problems = report;
	made.errors.picked = -1;
	made.code.check_path = stock::text ( );
	made.code.check_version = -1;

}

bool workshop::shell_unsaved ( const shell& made, int32_t only ) {

	if ( only < 0 && made.doc && journal_dirty ( *made.doc ) )
		return true;

	for ( int32_t i = 0; i < made.code.docs.count ( ); i++ )
		if ( ( only < 0 || only == i ) && writing_dirty ( made.code.docs [ i ] ) )
			return true;

	return false;

}

bool workshop::shell_ask_leave ( shell& made, int32_t what, int32_t file, const stock::text& project ) {

	if ( !shell_unsaved ( made, what == SHELL_LEAVE_FILE ? file : -1 ) )
		return true;

	made.leaving.what = what;
	made.leaving.file = file;
	made.leaving.project = project;
	made.menu = SHELL_MENU_NONE;
	made.context.open = false;
	made.finder.open = false;
	made.finder.target.active = false;
	made.code.suggesting = false;
	made.ui.focus = 0;

	return false;

}

void workshop::shell_leave_answer ( shell& made, bool save, bool go ) {

	int32_t what = made.leaving.what;
	int32_t file = made.leaving.file;
	stock::text project = made.leaving.project;

	made.leaving.what = SHELL_LEAVE_NONE;
	made.leaving.file = -1;
	made.leaving.project = stock::text ( );

	if ( !go ) {

		shell_say ( made, "nothing was closed" );

		return;

	}

	for ( int32_t i = 0; save && i < made.code.docs.count ( ); i++ )
		if ( ( what != SHELL_LEAVE_FILE || i == file ) && writing_dirty ( made.code.docs [ i ] ) && !views_code_save ( made, i ) )
			return;

	if ( what == SHELL_LEAVE_FILE ) {

		views_code_drop ( made, file );

		return;

	}

	made.leaving.saving = save && made.doc && journal_dirty ( *made.doc );

	if ( !save ) {

		if ( made.doc )
			journal_saved ( *made.doc );

		for ( const text_document& doc : made.code.docs )
			recovering_drop ( made.recovery.folder, doc.path );

		made.code.docs.clear ( );
		made.code.active = -1;
		made.code.colors_doc = -1;
		made.code.suggesting = false;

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

		retracing_size ( made.layout_past, made.layout, ui.frame );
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
		bool front = view == shown;
		int32_t holder = front ? gui::row ( ui, "front tab", 0.0f ) : NODES_NONE;
		int32_t at = ui.nodes.count ( );

		tabs.push ( at );

		title.add ( dock_view_title ( view ) );

		if ( view == static_cast < int32_t > ( dock_view::CODE ) && made.errors.problems.errors > 0 )
			title.add ( " (" ).number ( made.errors.problems.errors ).letter ( ')' );

		if ( gui::tab ( ui, dock_view_key ( view ), title.get ( ), view == shown, group == made.marked ) )
			dock_show ( made.layout, view );

		gui::with_icon ( ui, at, shell_view_glyph ( view ) );

		if ( made.tutoring.active && made.tutoring.at < made.tutoring.running.steps.count ( ) && dock_view_find ( made.tutoring.running.steps [ made.tutoring.at ].view.get ( ) ) == view ) {

			ui.nodes [ at ].ink = gui::tone::MARK;
			ui.nodes [ at ].fill = gui::tone::ACCENT_SOFT;

		}

		if ( started && ui.nodes [ at ].hovered ) {

			made.dragging = dock_drag ( );
			made.dragging.view = view;
			made.dragging.from_x = ui.pointer.x;
			made.dragging.from_y = ui.pointer.y;

		}

		views_tabbing_pressed ( made, group, view, at );

		if ( !front )
			continue;

		if ( views_tabbing_close ( made, view ) )
			made.tabbing.closing = view;

		gui::align ( ui, holder, gui::node_align::CENTER );
		ui.nodes [ holder ].fill = gui::tone::PANEL;
		ui.nodes [ holder ].radius = made.look.radius;
		ui.nodes [ holder ].top_rounded = true;
		ui.nodes [ holder ].shrink = 1.0f;
		gui::end ( ui );

	}

	views_tabbing_more ( made, group );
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

		float needed = TABBING_CLOSE + made.look.control_height + ui.nodes [ strip ].gap;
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

	const view_row* row = viewing_row ( view );

	if ( row )
		row->draw ( made );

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
	gui::block room = gui::nodes_area ( ui, ui.pointer.x, ui.pointer.y );
	bool outside = !gui::input_hits ( ui.pointer, room.x, room.y, room.width, room.height );

	if ( drag.moving && outside && made.windows_apart ) {

		shell_detach ( made, drag.view, ui.pointer.x, ui.pointer.y );

	} else if ( drag.moving && shell_place_at ( made, ui.pointer.x, ui.pointer.y, place ) ) {

		dock_side side = dock_side_at ( place.box, made.look.control_height, ui.pointer.x, ui.pointer.y );

		if ( shell_drop_fine ( made, place.group, side ) )
			shell_act ( made, action_line ( "view_move" ).text ( "view", dock_view_key ( drag.view ) ).text ( "to", dock_view_key ( dock_shown ( made.layout, place.group ) ) ).text ( "side", dock_side_key ( side ) ) );

	}

	made.dragging = dock_drag ( );

}

void workshop::shell_detach ( shell& made, int32_t view, float x, float y ) {

	float scale = shell_scale ( made );
	gui::block room = gui::nodes_area ( made.ui, x, y );
	int32_t from [ 2 ] = { made.desktop_x, made.desktop_y };
	int32_t group = DOCK_NONE;
	int32_t index = 0;
	dock_box size { 0.0f, 0.0f, SHELL_WINDOW_WIDTH, SHELL_WINDOW_HEIGHT };

	for ( const shell_window& one : made.windows ) {

		if ( one.x != room.x )
			continue;

		from [ 0 ] = one.desktop_x;
		from [ 1 ] = one.desktop_y;

	}

	if ( dock_where ( made.layout, view, group, index ) )
		for ( const dock_place& one : made.places )
			if ( one.group == group && one.box.width > 0.0f )
				size = one.box;

	action_line line ( "view_detach" );

	line.text ( "view", dock_view_key ( view ) );
	line.number ( "x", from [ 0 ] + static_cast < int64_t > ( stock::round ( ( x - room.x ) * scale ) ) );
	line.number ( "y", from [ 1 ] + static_cast < int64_t > ( stock::round ( ( y - room.y ) * scale ) ) );
	line.number ( "width", static_cast < int64_t > ( stock::round ( size.width * scale ) ) );
	line.number ( "height", static_cast < int64_t > ( stock::round ( size.height * scale ) ) );
	shell_act ( made, line );

}

void workshop::shell_windows ( shell& made ) {

	gui::context& ui = made.ui;
	stock::list < shell_window > kept;
	float scale = shell_scale ( made );

	stock::text why;

	ui.areas.clear ( );

	while ( !made.windows_apart && !made.layout.windows.empty ( ) && dock_attach ( made.layout, 0, why ) )
		;

	for ( int32_t i = 0; i < made.layout.windows.count ( ); i++ ) {

		const dock_window& from = made.layout.windows [ i ];
		shell_window one;

		one.key = from.key;
		one.width = stock::floor ( from.place.width / scale );
		one.height = stock::floor ( from.place.height / scale );
		one.desktop_x = static_cast < int32_t > ( from.place.x );
		one.desktop_y = static_cast < int32_t > ( from.place.y );
		one.x = SHELL_WINDOW_APART * static_cast < float > ( from.key );
		kept.push ( one );

		gui::block area;

		area.x = one.x;
		area.width = one.width;
		area.height = one.height;
		ui.areas.push ( area );

		int32_t box = gui::overlay ( ui, stock::writer ( ).add ( "window " ).natural ( from.key ).get ( ), one.x, 0.0f, one.width, one.height, gui::tone::BACKGROUND );

		one.node = box;
		kept.back ( ).node = box;
		ui.nodes [ box ].radius = 0.0f;
		ui.nodes [ box ].padding = made.look.space_small;
		gui::grow ( ui, shell_dock ( made, from.root, 0 ), 1.0f );
		gui::end ( ui );

	}

	made.windows = stock::move ( kept );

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

	if ( dark == made.dark && made.editor_paint == made.editor_painted )
		return;

	made.dark = dark;
	made.editor_painted = made.editor_paint;
	made.look = gui::style_painted ( made.editor_paint, dark );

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

	shell_caption ( made );

	int32_t tools = gui::row ( ui, "tools" );

	ui.nodes [ tools ].inset = made.look.space_small;
	gui::size ( ui, tools, 0.0f, SHELL_TOOLS_HEIGHT );
	gui::align ( ui, tools, gui::node_align::CENTER );
	shell_tools_edit ( made );
	shell_tools_play ( made );
	shell_tools_game ( made );
	gui::end ( ui );

}

void workshop::shell_caption ( shell& made ) {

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

}

void workshop::shell_tools_edit ( shell& made ) {

	gui::context& ui = made.ui;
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
					shell_act ( made, action_line ( "play_rewind" ).number ( "tick", tick ) );

			}

			gui::size ( ui, place, SHELL_TIMELINE_WIDTH, 0.0f );
			ui.nodes [ place ].draw = shell_marks_draw;
			ui.nodes [ place ].given = &made;

		}

	} else {

		if ( shell_tool ( made, "Create", "entity_create", gui::glyph::ADD, gui::tone::NONE ) ) {

			action_line line ( "entity_create" );

			if ( made.selected )
				line.entity ( "parent", made.selected );

			shell_act ( made, line );

		}

		if ( shell_icon_tool ( made, "Undo", "edit_undo", gui::glyph::UNDO, gui::tone::NONE ) )
			shell_act ( made, "edit_undo" );

		if ( shell_icon_tool ( made, "Redo", "edit_redo", gui::glyph::REDO, gui::tone::NONE ) )
			shell_act ( made, "edit_redo" );

	}

	gui::end ( ui );

}

void workshop::shell_tools_play ( shell& made ) {

	gui::context& ui = made.ui;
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

}

void workshop::shell_tools_game ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t right = gui::row ( ui, "right", SHELL_TOOL_GAP );

	gui::align ( ui, right, gui::node_align::CENTER );
	gui::grow ( ui, right, 1.0f );
	ui.nodes [ right ].want_width = 1.0f;
	gui::grow ( ui, gui::column ( ui, "space" ), 1.0f );
	gui::end ( ui );

	if ( made.at && made.at->game && made.at->build && shell_tool ( made, made.code.building ? "Building" : "Build", "game_build", gui::glyph::CODE, gui::tone::NONE ) )
		shell_act ( made, "game_build" );

	if ( !made.play.playing && made.at && made.at->game && shell_tool ( made, "Ship", "game_ship", gui::glyph::SHIP, gui::tone::NONE ) ) {

		shell_show ( made, dock_view::SHIP );
		shell_act ( made, "game_ship" );

	}

	if ( !made.hub )
		shell_workspaces ( made );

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
		shell_act ( made, action_line ( "project_set" ).text ( "field", "players" ).text ( "value", stock::writer ( ).number ( picked + 1 ).get ( ) ) );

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

	const view_row* row = viewing_row ( view );

	return row ? row->shape : gui::glyph::FILE;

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
		made.workspace_read_at = ui.frame;

		for ( const dock_workspace& one : dock_workspaces )
			made.workspace_names.push ( stock::text ( one.name ) );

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
		shell_act ( made, action_line ( "workspace_use" ).text ( "name", made.workspace_names [ picked ] ) );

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

gui::glyph workshop::shell_action_glyph ( const action_definition& one, const stock::text& choice ) {

	const action_mark choices [ ] = {
		{ "cube", gui::glyph::BOX }, { "sphere", gui::glyph::SPHERE }, { "plane", gui::glyph::PLANE }, { "cylinder", gui::glyph::CYLINDER }, { "cone", gui::glyph::CONE }, { "capsule", gui::glyph::CAPSULE }, { "torus", gui::glyph::TORUS }, { "card", gui::glyph::BOX },
		{ "camera", gui::glyph::CAMERA }, { "light", gui::glyph::LIGHT }, { "point_light", gui::glyph::LIGHT }, { "spot_light", gui::glyph::LIGHT }, { "area_light", gui::glyph::LIGHT }, { "system", gui::glyph::SETTINGS }, { "dark", gui::glyph::MOON }, { "light", gui::glyph::LIGHT }
	};

	if ( one.name == "view_show" || one.name == "view_close" || one.name == "view_move" || ( !choice.empty ( ) && ( one.name == "view_detach" || one.name == "view_attach" ) ) ) {

		int32_t view = dock_view_find ( choice.get ( ) );

		return view >= 0 ? shell_view_glyph ( view ) : gui::glyph::BLANK;

	}

	if ( !choice.empty ( ) && one.name != "joint_add" )
		for ( const action_mark& mark : choices )
			if ( choice == mark.name )
				return mark.shape;

	return one.shape;

}

void workshop::shell_menu_entries ( const shell& made, const stock::text& top, stock::list < menu_entry >& out ) {

	out.clear ( );

	if ( !made.registry || !made.at )
		return;

	for ( int32_t i = 0; i < DOCK_VIEWS && top == "Window"; i++ ) {

		const view_row& row = viewing_rows [ i ];
		menu_entry entry;
		int32_t group = DOCK_NONE;
		int32_t index = 0;

		entry.words = stock::text ( row.title );
		entry.group = stock::text ( row.menu );
		entry.keys = stock::text ( dock_where ( made.layout, static_cast < int32_t > ( row.view ), group, index ) ? "Open" : "" );
		entry.line = action_line ( "view_show" ).text ( "view", row.key ).take ( );
		entry.ready = true;
		entry.shape = row.shape;
		out.push ( entry );

	}

	for ( const action_definition& one : made.registry->actions ) {

		int32_t slash = one.menu.find ( "/" );
		int32_t last = one.menu.find_last ( '/' );

		if ( slash <= 0 || one.menu.part ( 0, slash ) != top || one.name == "view_show" || one.name == "view_close" )
			continue;

		stock::text group = last > slash ? one.menu.part ( slash + 1, last - slash - 1 ) : stock::text ( );
		action_line line ( one.name.get ( ) );
		stock::text why;
		bool ready = actions_needs_met ( one, *made.at, why );
		const action_argument* choice = nullptr;
		const action_argument* listed = nullptr;
		int32_t open = 0;

		for ( const action_argument& argument : one.arguments ) {

			if ( argument.listed )
				listed = &argument;

			if ( !argument.required )
				continue;

			if ( argument.kind == argument_kind::ENTITY ) {

				if ( made.selected )
					line.entity ( argument.name.get ( ), made.selected );
				else
					ready = false;

				continue;

			}

			open++;

			if ( argument.kind == argument_kind::CHOICE )
				choice = &argument;

		}

		if ( open == 0 && listed )
			choice = listed;

		if ( choice && open < 2 ) {

			int32_t from = out.count ( );
			bool bare = false;

			for ( const stock::text& value : choice->choices ) {

				menu_entry entry;
				stock::writer words;

				for ( int32_t c = 0; c < value.size ( ); c++ ) {

					char letter = value [ c ] == '_' ? ' ' : value [ c ];

					words.letter ( c == 0 && letter >= 'a' && letter <= 'z' ? static_cast < char > ( letter - 32 ) : letter );

				}

				entry.words = stock::text ( words.get ( ) );
				entry.group = one.menu.part ( slash + 1, one.menu.size ( ) - slash - 1 );

				for ( int32_t i = 0; i < DOCK_VIEWS && choice->name == "view"; i++ )
					if ( value == viewing_rows [ i ].key && viewing_rows [ i ].menu [ 0 ] )
						entry.group = shell_menu_inside ( entry.group, stock::text ( viewing_rows [ i ].menu ) );

				if ( one.run == making_object && making_airy ( value.get ( ) ) )
					entry.group = shell_menu_inside ( entry.group, stock::text ( MAKING_AIRY_MENU ) );

				entry.line = action_line ( line ).text ( choice->name.get ( ), value ).take ( );
				entry.tip = one.description;
				entry.ready = ready;
				entry.shape = shell_action_glyph ( one, value );

				if ( entry.shape == gui::glyph::BLANK || entry.shape == one.shape )
					entry.shape = menu_marks_find ( entry.words.get ( ) );

				bare = bare || entry.shape == gui::glyph::BLANK;
				out.push ( entry );

			}

			for ( int32_t i = from; i < out.count ( ) && bare; i++ )
				out [ i ].shape = gui::glyph::BLANK;

			continue;

		}

		menu_entry entry;

		entry.words = open > 0 ? stock::text ( stock::writer ( ).add ( one.title ).add ( PAINT_DOTS ).get ( ) ) : one.title;
		entry.group = group;
		entry.keys = one.shortcut;
		entry.line = open > 0 ? stock::text ( stock::writer ( ).add ( line.take ( ) ).letter ( ' ' ).get ( ) ) : line.take ( );
		entry.asks = open > 0;
		entry.ready = ready;
		entry.tip = one.description;
		entry.shape = shell_action_glyph ( one, stock::text ( ) );

		if ( entry.shape == gui::glyph::BLANK )
			entry.shape = menu_marks_find ( one.menu.part ( last + 1, one.menu.size ( ) - last - 1 ).get ( ) );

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
		entry.line = action_line ( "project_open" ).text ( "path", one.path ).take ( );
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

	if ( made.menu != made.menu_shown && made.menu_shown != SHELL_MENU_NONE )
		made.menu_path = stock::text ( );

	made.menu_shown = made.menu;

	if ( made.menu == SHELL_MENU_NONE )
		return;

	made.menu_toward = ui.pointer.x > made.menu_pointer;
	made.menu_pointer = ui.pointer.x;
	shell_menu_names ( made, names );

	const gui::node* title = gui::nodes_before ( ui, made.menu_title );

	if ( made.menu >= names.count ( ) || !title )
		return;

	stock::list < menu_entry > entries;

	shell_menu_entries ( made, names [ made.menu ], entries );

	int32_t picked = shell_menu_level ( made, entries, stock::text ( ), title->x, title->x, title->y + title->height + made.look.space_small );

	if ( picked < 0 )
		return;

	made.menu = SHELL_MENU_NONE;
	shell_menu_pick ( made, entries [ picked ] );

}

bool workshop::shell_menu_below ( const menu_entry& one, const stock::text& path, stock::text& child ) {

	int32_t from = path.empty ( ) ? 0 : path.size ( ) + 1;

	child = stock::text ( );

	if ( one.group == path )
		return true;

	if ( !path.empty ( ) && !( one.group.starts ( path.get ( ) ) && one.group [ path.size ( ) ] == '/' ) )
		return false;

	int32_t slash = one.group.find ( "/", from );

	child = one.group.part ( from, ( slash > 0 ? slash : one.group.size ( ) ) - from );

	return true;

}

stock::text workshop::shell_menu_inside ( const stock::text& path, const stock::text& child ) {

	if ( path.empty ( ) )
		return child;

	return stock::writer ( ).add ( path ).letter ( '/' ).add ( child ).take ( );

}

int32_t workshop::shell_menu_level ( shell& made, const stock::list < menu_entry >& entries, const stock::text& path, float left, float x, float top ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > groups;
	stock::text child;
	bool marked = false;
	int32_t rows = 0;
	int32_t picked = -1;

	for ( const menu_entry& one : entries ) {

		if ( !shell_menu_below ( one, path, child ) || ( !child.empty ( ) && groups.find ( child ) >= 0 ) )
			continue;

		marked = marked || !child.empty ( ) || one.shape != gui::glyph::BLANK;

		if ( !child.empty ( ) )
			groups.push ( child );

		rows++;

	}

	bool nested = !path.empty ( );
	bool scrolls = false;
	float edge = made.look.space_small;
	float whole = static_cast < float > ( rows ) * made.look.control_height + edge * 2.0f;

	if ( nested )
		top = stock::max ( edge, stock::min ( top, stock::floor ( ui.height - whole - made.look.space ) ) );

	float tall = shell_list_height ( made, top, rows, edge, scrolls );
	int32_t drop = gui::overlay ( ui, nested ? stock::writer ( ).add ( "menu " ).add ( path ).take ( ).get ( ) : "menu", x, top, 0.0f, tall, gui::tone::RAISED );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ drop ].id );
	float wide = before ? before->width : 0.0f;

	if ( nested && x + wide > ui.width )
		ui.nodes [ drop ].place_x = stock::max ( 0.0f, left - wide );

	ui.nodes [ drop ].padding = edge;
	gui::blocking ( ui, drop );

	int32_t list = gui::scroller ( ui, "entries" );
	bool inside = before && gui::nodes_hit ( ui.pointer, *before );
	bool deeper = made.menu_path != path;
	bool changed = false;
	float beside = 0.0f;
	stock::text opened;

	ui.nodes [ list ].bar_room = scrolls;
	gui::size ( ui, gui::column ( ui, "least" ), MENU_LEAST_WIDTH, 0.0f );
	gui::end ( ui );
	groups.clear ( );

	for ( int32_t step = 0; step < entries.count ( ) * 2; step++ ) {

		int32_t i = step % entries.count ( );
		bool plain = step < entries.count ( );
		const menu_entry& one = entries [ i ];

		if ( !shell_menu_below ( one, path, child ) || child.empty ( ) != plain || ( !plain && groups.find ( child ) >= 0 ) )
			continue;

		int32_t at = ui.nodes.count ( );

		if ( child.empty ( ) ) {

			if ( gui::menu_item ( ui, one.words.get ( ), one.words.get ( ), one.keys.get ( ), one.ready, i ) )
				picked = i;

			if ( marked )
				gui::with_icon ( ui, at, one.shape );

			gui::tip ( ui, at, one.tip.get ( ) );

			continue;

		}

		stock::text within = shell_menu_inside ( path, child );
		bool pressed = gui::menu_item ( ui, child.get ( ), child.get ( ), "", true, i );
		bool open = made.menu_path == within || made.menu_path.starts ( shell_menu_inside ( within, stock::text ( ) ).get ( ) );
		const gui::node* row = gui::nodes_before ( ui, ui.nodes [ at ].id );

		groups.push ( child );
		gui::with_icon ( ui, at, menu_marks_find ( child.get ( ) ) );
		ui.nodes [ at ].leads = true;

		if ( ui.nodes [ at ].hovered && ( pressed || !open ) && ( pressed || !deeper || !made.menu_toward ) ) {

			made.menu_path = within;
			changed = true;
			open = true;

		} else if ( ui.nodes [ at ].hovered && open ) {

			changed = true;

		}

		if ( open ) {

			ui.nodes [ at ].fill = gui::tone::CONTROL_HOVER;
			opened = within;
			beside = row ? row->y - edge : top;

		}

	}

	gui::end ( ui );
	gui::end ( ui );

	if ( inside && deeper && !changed && !made.menu_toward && !gui::nodes_blocked ( ui, drop ) ) {

		made.menu_path = path;

		return picked;

	}

	if ( opened.empty ( ) || !( made.menu_path == opened || made.menu_path.starts ( shell_menu_inside ( opened, stock::text ( ) ).get ( ) ) ) )
		return picked;

	float at_x = ui.nodes [ drop ].place_x;
	int32_t below = shell_menu_level ( made, entries, opened, at_x, at_x + wide, beside );

	return below >= 0 ? below : picked;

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

	bool off = world::world_has ( *in, one, in->types.switched_off );
	const char* words [ 5 ] = { "Create child", "Rename", "Move to top", off ? "Turn on" : "Turn off", "Destroy" };
	const char* keys [ 5 ] = { "", "", "", "Alt+Shift+A", "Delete" };
	bool ready [ 5 ] = { true, true, world::hierarchy_parent ( *in, one ).valid ( ), true, true };
	int32_t picked = -1;
	int32_t drop = gui::overlay ( ui, "context", made.context.x, made.context.y, 0.0f, 0.0f, gui::tone::RAISED );

	ui.nodes [ drop ].padding = made.look.space_small;
	gui::blocking ( ui, drop );
	gui::size ( ui, gui::column ( ui, "least" ), MENU_LEAST_WIDTH, 0.0f );
	gui::end ( ui );

	for ( int32_t i = 0; i < 5; i++ )
		if ( gui::menu_item ( ui, words [ i ], words [ i ], keys [ i ], ready [ i ], i ) )
			picked = i;

	gui::end ( ui );

	if ( picked < 0 )
		return;

	uint64_t id = made.context.id;

	made.context.open = false;

	if ( picked == 1 ) {

		made.hierarchy.renaming = id;
		made.hierarchy.rename_focus = true;

		return;

	}

	if ( picked == 0 )
		shell_act ( made, action_line ( "entity_create" ).entity ( "parent", id ) );
	else if ( picked == 2 )
		shell_act ( made, action_line ( "entity_move" ).entity ( "id", id ) );
	else if ( picked == 3 )
		shell_act ( made, action_line ( "entity_turn" ).entity ( "ids", id ) );
	else
		shell_act ( made, action_line ( "entity_destroy" ).entity ( "id", id ) );

}

void workshop::shell_finder ( shell& made ) {

	gui::context& ui = made.ui;
	bool opening = made.finder.open && !made.finder.shown;

	made.finder.shown = made.finder.open;

	if ( !made.finder.open || !made.registry || !made.at )
		return;

	if ( opening ) {

		made.finder.root = made.at->game ? browsing_root ( *made.at->game ) : stock::text ( );
		made.finder.typed = stock::text ( );
		finding_files ( made.finder.root, made.finder.files );

	}

	float width = stock::min ( SHELL_FINDER_WIDTH, ui.width - made.look.space * 4.0f );
	int32_t box = gui::overlay ( ui, "finder", stock::round ( ( ui.width - width ) * 0.5f ), SHELL_MENU_HEIGHT + SHELL_TOOLS_HEIGHT + made.look.space * 2.0f, width, 0.0f, gui::tone::RAISED );

	ui.nodes [ box ].padding = made.look.space;
	ui.nodes [ box ].gap = made.look.space_small;
	gui::blocking ( ui, box );

	bool picking = made.finder.target.active;
	stock::text hint ( "Find actions, entities and files" );

	if ( picking )
		hint = stock::text ( stock::writer ( ).add ( "Pick " ).add ( made.finder.target.kind == TARGETING_ENTITY ? "an entity" : stock::text ( stock::writer ( ).add ( "a " ).add ( targeting_asset_name ( made.finder.target.asset ) ).get ( ) ).get ( ) ).add ( " for " ).add ( made.finder.target.title ).get ( ) );

	if ( picking )
		gui::label ( ui, hint.get ( ), gui::tone::TEXT_DIM );

	int32_t field = ui.nodes.count ( );
	stock::text typed;
	gui::field_end how = gui::text_field ( ui, "find", made.finder.typed.get ( ), typed );

	gui::field_hint ( ui, field, picking ? "Type to narrow" : hint.get ( ) );

	if ( opening ) {

		ui.focus = ui.nodes [ field ].id;
		ui.editing = made.finder.start;
		ui.caret = ui.editing.size ( );
		made.finder.start = stock::text ( );

	}

	if ( gui::field_kept ( how ) )
		made.finder.typed = typed;

	stock::text query = ui.focus == ui.nodes [ field ].id ? ui.editing : made.finder.typed;
	action_context here = *made.at;
	stock::list < find_hit > hits;
	const world::world* in = shell_world ( made );

	here.selection.clear ( );

	if ( made.selected )
		here.selection.push ( made.selected );

	if ( picking )
		finding_search_for ( in, made.doc ? journal_span ( *made.doc ) : 0, made.finder.files, made.finder.target, query.get ( ), hits );
	else
		finding_search ( *made.registry, here, in, made.doc ? journal_span ( *made.doc ) : 0, made.finder.root, made.finder.files, query.get ( ), hits );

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

	made.finder.open = false;
	made.finder.shown = false;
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
	bool shown = kind == content::asset_kind::PICTURE || kind == content::asset_kind::FILM;
	bool over_viewer = shown && made.viewer_drop.seen && gui::input_hits ( ui.pointer, made.viewer_drop.x, made.viewer_drop.y, made.viewer_drop.width, made.viewer_drop.height );
	gui::glyph shape = shown ? gui::glyph::PICTURE : kind == content::asset_kind::SOUND ? gui::glyph::SOUND : kind == content::asset_kind::SPLATS ? gui::glyph::POINTS : kind == content::asset_kind::MODEL ? gui::glyph::BOX : carry.path.ends ( PATTERNS_EXTENSION ) ? gui::glyph::SCENE : gui::glyph::FILE;
	int32_t ghost = gui::overlay ( ui, "carrying", px + SHELL_CARRY_OFFSET, py + SHELL_CARRY_OFFSET, 0.0f, 0.0f, gui::tone::RAISED );

	ui.nodes [ ghost ].padding = made.look.space_small;
	ui.nodes [ ghost ].gap = made.look.space_small;
	ui.nodes [ ghost ].outlined = true;
	gui::with_icon ( ui, gui::label ( ui, stock::path_name ( carry.path ).get ( ) ), shape );
	gui::label ( ui, over_viewer ? ( made.looking.path.empty ( ) ? "Drop to look at it" : "Drop to compare the two" ) : over_scene ? "Drop to place it here" : over_tree ? "Drop to place it at the middle of the scene" : "Drag onto the scene or the hierarchy", gui::tone::TEXT_DIM );
	gui::end ( ui );

}

bool workshop::shell_carry_drop ( shell& made, float px, float py ) {

	const drop_area& scene = made.scene_drop;
	const drop_area& tree = made.tree_drop;
	const drop_area& viewer = made.viewer_drop;
	gui::pointer_state at = made.ui.pointer;

	if ( viewer.seen && gui::input_hits ( at, viewer.x, viewer.y, viewer.width, viewer.height ) ) {

		shell_act ( made, action_line ( made.looking.path.empty ( ) ? "content_look" : "content_compare" ).text ( "path", made.carrying.path ) );

		return true;

	}

	action_line line ( "entity_place" );

	line.text ( "path", made.carrying.path );

	if ( scene.seen && gui::input_hits ( at, scene.x, scene.y, scene.width, scene.height ) ) {

		if ( made.scene.space ) {

			double from [ 3 ] = { };
			float toward [ 3 ] = { };

			views_space_ray ( made.scene.orbit, scene.x, scene.y, scene.width, scene.height, px, py, from, toward );

			bool ground = toward [ 1 ] < -SHELL_CARRY_LEVEL;
			double reach = ground ? -from [ 1 ] / static_cast < double > ( toward [ 1 ] ) : SHELL_CARRY_REACH;
			double where [ 3 ] = { };

			for ( int32_t i = 0; i < 3; i++ )
				where [ i ] = stock::round ( ( from [ i ] + static_cast < double > ( toward [ i ] ) * reach ) * 1000.0 ) / 1000.0;

			if ( ground )
				where [ 1 ] = 0.0;

			views_space_latches ( made );

			latch_spot spot;
			stock::vector3 facing = { 0.0f, ground ? 1.0f : 0.0f, 0.0f };

			if ( latching_surface ( made.latches, *made.doc->in, journal_span ( *made.doc ), world::entity ( ), from, { toward [ 0 ], toward [ 1 ], toward [ 2 ] }, spot ) ) {

				facing = spot.normal;

				for ( int32_t i = 0; i < 3; i++ )
					where [ i ] = stock::round ( spot.at [ i ] * 1000.0 ) / 1000.0;

			}

			line.real ( "x", where [ 0 ] ).real ( "y", where [ 1 ] ).real ( "z", where [ 2 ] ).text ( "space", "3d" );

			if ( stock::dot ( facing, facing ) > 0.0f )
				line.text ( "rest", stock::writer ( ).fixed ( facing.x, 4 ).letter ( ' ' ).fixed ( facing.y, 4 ).letter ( ' ' ).fixed ( facing.z, 4 ).take ( ) );

		} else {

			double wx = 0.0;
			double wy = 0.0;

			views_scene_to_world ( made.scene.camera, scene.x, scene.y, scene.width, scene.height, px, py, wx, wy );
			line.real ( "x", stock::round ( wx * 1000.0 ) / 1000.0 ).real ( "y", stock::round ( wy * 1000.0 ) / 1000.0 ).text ( "space", "2d" );

		}

	} else if ( tree.seen && gui::input_hits ( at, tree.x, tree.y, tree.width, tree.height ) ) {

		line.text ( "space", made.scene.space ? "3d" : "2d" );

	} else {

		return false;

	}

	shell_act ( made, line );

	return true;

}

void workshop::shell_reference_pick ( shell& made, const find_hit& hit ) {

	find_target target = made.finder.target;
	stock::text values;

	made.finder.target.active = false;

	if ( target.kind == TARGETING_ENTITY )
		values = hit.id ? stock::text ( stock::writer ( ).letter ( '@' ).natural ( hit.id ).get ( ) ) : stock::text ( "none" );
	else
		values = targeting_text_value ( hit.line );

	if ( !target.object.empty ( ) && hit.line.empty ( ) )
		shell_act ( made, action_line ( "object_reset" ).text ( "path", target.object ).text ( "field", target.field ) );
	else if ( !target.object.empty ( ) )
		shell_act ( made, action_line ( "object_set" ).text ( "path", target.object ).text ( "field", target.field ).text ( "values", values ) );
	else
		shell_act ( made, action_line ( "field_set" ).entity ( "id", target.entity ).text ( "field", target.field ).text ( "values", values ) );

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

		shell_act ( made, action_line ( "scene_open" ).text ( "path", hit.path ) );

		return;

	}

	if ( hit.kind == FINDING_FILE ) {

		made.content.folder = stock::path_parent ( hit.path );
		made.content.picked = hit.path;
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

	if ( !made.hierarchy.dragging.moving )
		return;

	const world::world* in = shell_world ( made );
	world::entity one = in ? world::scenes_find ( *in, made.hierarchy.dragging.id ) : world::entity ( );

	for ( const row_place& place : made.rows ) {

		if ( place.id == made.hierarchy.dragging.id || !dock_box_hit ( place.box, ui.pointer.x, ui.pointer.y ) )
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
	int32_t message = gui::label ( ui, shell_sentence ( made.status ).get ( ), made.status_wrong ? gui::tone::TEXT : gui::tone::TEXT_DIM );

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

	if ( made.code.building )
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

void workshop::shell_patterns ( shell& made ) {

	if ( !made.at || !made.at->game || !made.registry || made.play.playing || made.doc->shared || !made.doc->steps.empty ( ) || !patterning_used ( *made.doc ) )
		return;

	action_result done = actions_command ( *made.registry, *made.at, "pattern_refresh" );

	if ( done.fine && made.doc->steps.empty ( ) )
		return;

	shell_say ( made, done.message.get ( ) );
	made.status_wrong = !done.fine;

}

workshop::action_result workshop::shell_act ( shell& made, const char* line ) {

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

	return done;

}

void workshop::shell_act ( shell& made, const action_line& line ) {

	shell_act ( made, line.words.get ( ) );

}

void workshop::shell_act_later ( shell& made ) {

	stock::list < stock::text > lines = stock::move ( made.later );

	made.later = stock::list < stock::text > ( );

	for ( const stock::text& line : lines )
		shell_act ( made, line.get ( ) );

	if ( made.doc && !made.doc->trouble.empty ( ) ) {

		shell_say ( made, made.doc->trouble.get ( ) );
		made.status_wrong = true;
		made.doc->trouble = stock::text ( );

	}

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
	stock::list < stock::text > resting;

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

		if ( content::links_names ( named ) || side || ( one.change != os::watch_change::CHANGED && ( kind != content::asset_kind::NONE || one.change == os::watch_change::RENAMED ) ) )
			rescan = true;

		stock::text source = side ? content::sidecars_source ( path ) : path;
		bool cuts = stock::equal_folded ( stock::path_extension ( path ).get ( ), "json" ) || stock::equal_folded ( stock::path_extension ( path ).get ( ), "xml" );

		if ( ( cuts || content::kinds_of ( source ) != content::asset_kind::NONE ) && ( side ? os::file_exists ( source ) : one.change != os::watch_change::REMOVED ) && changed.add ( source ) )
			reload.push ( source );

		if ( one.change != os::watch_change::REMOVED ) {

			content::links_resting ( made.intake.links, source, resting );

			for ( const stock::text& model : resting )
				if ( changed.add ( model ) )
					reload.push ( model );

		}

		if ( content::ruling_is ( path ) )
			made.defaults_changed.push ( stock::path_parent ( path ) );

		if ( ( path.ends ( FLESH_ENDING ) || path.ends ( KEEPING_ENDING ) ) && changed.add ( path ) )
			reload.push ( path );

		if ( animation::shelf_refresh ( source.get ( ) ) )
			shell_say ( made, stock::text ( stock::writer ( ).add ( "reloaded " ).add ( stock::path_name ( path ) ).get ( ) ).get ( ) );

	}

	if ( rescan )
		shell_assets ( made );

	if ( !changes.empty ( ) ) {

		made.content.read_at = SHELL_NEVER;
		made.content.tree_at = SHELL_NEVER;

	}

}

bool workshop::shell_taught_waits ( const shell& made ) {

	return made.taught_at != content::teaching_now.changes.load ( ) || !made.taught_changed.empty ( );

}

void workshop::shell_taught_changed ( shell& made, stock::list < stock::text >& reload ) {

	int32_t now = content::teaching_now.changes.load ( );

	if ( made.taught_at != now ) {

		stock::list < content::taught_reader > fresh;

		content::teaching_list ( fresh );

		for ( const content::taught_reader& one : fresh ) {

			bool same = false;

			for ( const content::taught_reader& before : made.taught )
				same = same || ( before.ending == one.ending && before.stamp == one.stamp && before.kind == one.kind );

			if ( !same )
				made.taught_changed.push ( one.ending );

		}

		for ( const content::taught_reader& before : made.taught ) {

			bool there = false;

			for ( const content::taught_reader& one : fresh )
				there = there || before.ending == one.ending;

			if ( !there )
				made.taught_changed.push ( before.ending );

		}

		made.taught = stock::move ( fresh );
		made.taught_at = now;
		made.content.read_at = SHELL_NEVER;
		made.content.tree_at = SHELL_NEVER;
		shell_assets ( made );

		return;

	}

	if ( made.intake.busy || !made.intake.waiting.empty ( ) )
		return;

	for ( const content::asset_record& record : made.intake.base.records ) {

		stock::text ending = stock::path_extension ( record.path );

		for ( const stock::text& one : made.taught_changed ) {

			if ( !stock::equal_folded ( one.get ( ), ending.get ( ) ) )
				continue;

			reload.push ( record.path );
			animation::shelf_refresh ( record.path.get ( ) );

			break;

		}

	}

	made.taught_changed.clear ( );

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
		stock::list < content::import_rule > rules;
		stock::text why;

		if ( !folders.add ( folder ) )
			continue;

		if ( !content::defaults_load ( folder, given, why ) || !content::ruling_load ( folder, rules, why ) )
			shell_say ( made, why.get ( ) );

		for ( const content::asset_record& record : made.intake.base.records )
			if ( content::known_has ( record.kind ) && stock::path_holds ( folder, record.path ) && listed.add ( record.path ) ) {

				reload.push ( record.path );
				animation::shelf_refresh ( record.path.get ( ) );

			}

	}

	made.defaults_changed.clear ( );

}

void workshop::shell_assets ( shell& made ) {

	if ( made.at && made.at->game )
		content::intake_ask ( made.intake, browsing_root ( *made.at->game ), stock::list < stock::text > ( ), stock::text ( ) );

}

void workshop::shell_intake ( shell& made ) {

	if ( content::intake_take ( made.intake ) ) {

		made.content.unused.clear ( );
		made.content.notes.clear ( );

		for ( const content::link_file& one : made.intake.links.files )
			if ( content::links_unused ( one ) )
				made.content.unused.add ( one.path );

		for ( const content::asset_record& one : made.intake.base.records )
			if ( !one.notes.empty ( ) )
				made.content.notes.set ( one.path, one.notes );

		shell_brought ( made );
		shell_vault_start ( made );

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

void workshop::shell_checked ( shell& made ) {

	if ( !content::checking_take ( made.checks ) || !made.at || !made.at->game )
		return;

	stock::text root = browsing_root ( *made.at->game );

	made.output_checks.clear ( );
	made.output_flawed.clear ( );
	made.output_found.clear ( );

	for ( const content::check_finding& one : made.checks.found ) {

		stock::text shown = querying_relative ( root, one.path );

		made.output_checks.push ( content::checking_line ( one, shown ) );
		made.output_flawed.push ( shown );
		made.output_found.push ( one );

	}

	made.output_source = OUTPUT_SOURCE_CHECKS;
	made.output_seen = -1;
	shell_say ( made, stock::writer ( ).add ( "Checked the project: " ).add ( content::checking_said ( made.checks.found.count ( ) ) ).get ( ) );

}

void workshop::shell_analyzed ( shell& made ) {

	if ( !code::analyzing_take ( made.analysis ) || !made.at || !made.at->game )
		return;

	code::analyzing_join ( made.analysis.found, made.errors.built );
	code::analyzing_join ( made.analysis.found, made.errors.problems );
	shell_say ( made, code::analyzing_said ( made.analysis ).get ( ) );

}

void workshop::shell_vault_start ( shell& made ) {

	if ( !made.at || !made.at->game || made.at->game->vault.empty ( ) || made.vault.busy )
		return;

	made.vault.quiet = true;
	content::vaulting_start ( made.vault, content::vault_verb::GET, browsing_root ( *made.at->game ), project_vault ( *made.at->game ), stock::list < stock::text > ( ) );

}

void workshop::shell_vault ( shell& made ) {

	if ( made.vault.busy && ( !made.vault.quiet || made.vault.total.load ( ) > 0 ) ) {

		made.status = vaults_progress ( made.vault );
		made.status_wrong = false;

	}

	if ( !content::vaulting_take ( made.vault ) )
		return;

	stock::text said;
	bool fine = vaults_said ( made.vault, said );
	bool moved = false;

	if ( made.vault.files.empty ( ) )
		made.vault_states.clear ( );

	for ( const content::vault_file& one : made.vault.found ) {

		moved = moved || one.moved;
		made.vault_states.set ( one.path, one.state );

	}

	if ( !made.vault.quiet || moved || ( !fine && !( said == made.vault_told ) ) ) {

		shell_say ( made, said.get ( ) );
		made.status_wrong = !fine;

	}

	made.vault_told = fine ? stock::text ( ) : said;

	if ( moved )
		shell_assets ( made );

}

void workshop::shell_films ( shell& made ) {

	if ( made.films.busy ) {

		made.status = filming_progress ( made.films );
		made.status_wrong = false;

	}

	if ( !films::making_take ( made.films ) )
		return;

	shell_say ( made, filming_said ( made.films ).get ( ) );
	made.status_wrong = !made.films.fine;

	if ( made.films.fine )
		shell_assets ( made );

}

void workshop::shell_charts ( shell& made ) {

	if ( made.charts.job.busy ) {

		made.status = charts_progress ( made.charts );
		made.status_wrong = false;

	}

	if ( !made.doc || made.doc->open || ( made.at && made.at->playing ) || !graphics::working_take ( made.charts.job ) )
		return;

	action_result done;

	journal_begin ( *made.doc, "Bake light", "" );
	done.fine = charts_keep ( *made.doc, made.charts, done );

	if ( done.fine )
		journal_end ( *made.doc );
	else
		journal_cancel ( *made.doc );

	shell_say ( made, done.message.get ( ) );
	made.status_wrong = !done.fine;

	if ( done.fine )
		shell_assets ( made );

}

void workshop::shell_brought ( shell& made ) {

	const content::intake& run = made.intake;

	if ( !run.order.files.empty ( ) ) {

		action_result done;
		stock::writer said;

		done.fine = imports_report ( run.brought, run.order.folder, made.at && made.at->game ? browsing_root ( *made.at->game ) : stock::text ( ), done );
		said.add ( "content_import" ).add ( done.fine ? ": " : ": refused, " ).add ( done.message );
		shell_say ( made, done.message.get ( ) );
		made.status_wrong = !done.fine;
		made.log.back ( ) = stock::text ( said.get ( ), said.size ( ) );

		int32_t end = done.value.find ( "\t" );

		if ( done.fine && end > 0 )
			made.content.picked = done.value.part ( 0, end );

		stock::text why;

		if ( made.at && made.at->game && !labeling_brought ( made.at->game->folder, run.order.root, run.brought, why ) ) {

			shell_say ( made, why.get ( ) );
			made.status_wrong = true;

		}

		parcels_clash_of ( run.brought, made.parcel );
		made.parcel.folder = run.order.folder;
		made.content.labels_at = SHELL_NEVER;
		made.content.read_at = SHELL_NEVER;
		made.content.tree_at = SHELL_NEVER;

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

	int32_t labeled = made.at && made.at->game ? labeling_follow ( made.at->game->folder, run.base ) : 0;

	if ( labeled > 0 ) {

		made.log.push ( stock::writer ( ).add ( "content: the labels of " ).number ( labeled ).add ( labeled == 1 ? " moved file go with it" : " moved files go with them" ).take ( ) );
		made.content.labels_at = SHELL_NEVER;

	}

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

stock::text workshop::shell_sentence ( const stock::text& words ) {

	int32_t first = words.find ( " " );
	int32_t slash = words.find ( "/" );
	bool path = slash >= 0 && ( first < 0 || slash < first );

	if ( words.empty ( ) || path || words [ 0 ] < 'a' || words [ 0 ] > 'z' )
		return words;

	return stock::writer ( ).letter ( static_cast < char > ( words [ 0 ] - 32 ) ).add ( words.get ( ) + 1 ).take ( );

}

bool workshop::shell_shortcut ( shell& made, const char* chord ) {

	if ( !made.registry || !chord || !chord [ 0 ] || made.scene.flying )
		return false;

	if ( views_filing_shortcut ( made, chord ) || views_joints_shortcut ( made, chord ) || views_dicing_shortcut ( made, chord ) || views_picking_shortcut ( made, chord ) || views_space_nudge ( made, chord ) )
		return true;

	for ( const action_definition& one : made.registry->actions ) {

		if ( one.shortcut.empty ( ) || !( one.shortcut == chord ) )
			continue;

		choosing_settle ( made );

		if ( made.chosen.count ( ) > 1 && !one.many.empty ( ) ) {

			shell_act ( made, one.many.get ( ) );

			return true;

		}

		action_line line ( one.name.get ( ) );

		for ( const action_argument& argument : one.arguments )
			if ( argument.required && argument.kind == argument_kind::ENTITY && argument.name == "id" && made.selected )
				line.entity ( "id", made.selected );

		shell_act ( made, line );

		return true;

	}

	int32_t slot = -1;
	bool setting = false;

	if ( bookmarking_key ( chord, slot, setting ) && made.doc ) {

		shell_act ( made, action_line ( setting ? "view_bookmark_set" : "view_bookmark_go" ).number ( "slot", slot ) );

		return true;

	}

	stock::text alias = keying_alias ( chord );

	return !( alias == chord ) && shell_shortcut ( made, alias.get ( ) );

}

world::world* workshop::shell_world ( const shell& made ) {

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

bool workshop::shell_hears ( shell& made ) {

	return made.captured || !shell_steered ( made ).handling.fingers.down.empty ( );

}

bool workshop::shell_looks ( shell& made ) {

	return made.captured && !made.previewing.active && !made.handset.touch && play::looking_held ( shell_steered ( made ) );

}

void workshop::shell_play_ticks ( shell& made, int32_t ticks ) {

	for ( int32_t i = 0; i < ticks && made.play.playing; i++ ) {

		const input::device_frame* held = shell_hears ( made ) ? &made.held : nullptr;
		int64_t wrong = shell_steered ( made ).telling.wrong;

		if ( !( made.network.running ? networking_tick ( made.network, held ) : play::play_tick ( made.play, held ) ) ) {

			made.status = made.play.problem;
			made.play.paused = true;

			return;

		}

		if ( !made.takes.empty ( ) && made.play.in )
			takes_tick ( made.takes, *made.play.in, made.play.ticks );

		if ( shell_pauses ( made, wrong ) )
			break;

	}

	if ( ticks > 0 )
		shell_budgets ( made );

}

bool workshop::shell_pauses ( shell& made, int64_t wrong ) {

	const play::telling_line* one = made.logbook.pausing ? logbook_wrong_since ( shell_steered ( made ).telling, wrong ) : nullptr;

	if ( !one )
		return false;

	made.play.paused = true;
	made.logbook.picked = one->serial;
	made.status = stock::writer ( ).add ( "paused at tick " ).number ( one->tick ).add ( ": " ).add ( one->words ).take ( );

	return true;

}

void workshop::shell_budgets ( shell& made ) {

	play::play_state& shown = shell_steered ( made );

	if ( !made.at || !made.at->game || !made.play.playing || !shown.in )
		return;

	int64_t bytes [ BUDGETS_TAGS ];
	stock::list < stock::text > said;

	for ( int32_t t = 0; t < BUDGETS_TAGS; t++ )
		bytes [ t ] = stock::memory_used ( static_cast < stock::memory_tag > ( t ) ).bytes;

	tools::budgets_look ( made.at->game->budgets, made.budgeting, bytes, said );

	for ( const stock::text& one : said )
		play::telling_warn ( shown.telling, *shown.in, one );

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

	if ( !wanted ) {

		play::handling_drop ( shell_steered ( made ), 0, made.held );
		made.held = input::device_frame ( );

	}

	if ( wanted )
		made.status = stock::text ( shell_looks ( made ) ? "Keys and the mouse go to the game; Esc gives them back" : "Keys go to the game; Esc gives them back" );
	else if ( made.play.playing )
		made.status = stock::text ( "Keys are the editor's again" );

}