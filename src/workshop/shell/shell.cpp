#include "workshop/shell/shell.h"
#include "workshop/arriving/arriving.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/panels/panels.h"
#include "workshop/locating/locating.h"
#include "workshop/views/panes/panes.h"
#include "workshop/views/pins/pins.h"
#include "workshop/menus/menus.h"
#include "workshop/viewing/viewing.h"
#include "workshop/logbook/logbook.h"
#include "play/looking/looking.h"
#include "animation/reaching/reaching.h"
#include "workshop/views/adding/adding.h"
#include "workshop/views/coding/coding.h"
#include "workshop/views/filing/filing.h"
#include "workshop/views/dicing/dicing.h"
#include "workshop/views/scening/scening.h"
#include "workshop/views/tabbing/tabbing.h"
#include "workshop/views/items/items.h"
#include "tools/profiler/marks/marks.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "content/kinds/kinds.h"
#include "world/assets/assets.h"
#include "workshop/views/code/code.h"
#include "workshop/views/start/start.h"
#include "workshop/views/beckoning/beckoning.h"
#include "workshop/views/leaving/leaving.h"
#include "workshop/views/new_scene/new_scene.h"
#include "workshop/choosing/choosing.h"
#include "workshop/views/joints/joints.h"
#include "workshop/views/picking/picking.h"
#include "workshop/views/sharing/sharing.h"
#include "workshop/browsing/browsing.h"
#include "workshop/sharing/orders/orders.h"
#include "workshop/arranging/arranging.h"
#include "workshop/shaping/shaping.h"
#include "workshop/keying/keying.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/icon/icon.h"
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
	at.recall = &made.recall;
	at.aims = &made.aims;
	at.panes = &made.panes;
	at.leads = &made.leads;
	at.pins = &made.pins;
	at.bar = &made.bar;

	if ( !made.bar.settled && made.bar.buttons.empty ( ) && made.bar.name.empty ( ) )
		tooling_standard ( made.bar );

	made.bar.settled = true;

	at.brush = &made.scene.brush;
	at.weights = &made.scene.weights;
	at.molds = &made.scene.molds;
	at.webs = &made.scene.webs;
	at.grains = &made.scene.grains;
	at.cells = &made.scene.cells;
	at.grounds = &made.scene.grounds;
	at.animation = &made.animation;
	at.profiling = &made.profiling;
	at.gauging = &made.gauging;
	at.chopping = &made.chopping;
	at.stepping = &made.stepping;
	at.machine = &made.machine;
	at.wiring = &made.wiring;
	at.roving = &made.roving;
	at.person = &made.sharing_name;
	at.deciding = &made.deciding;
	at.enacting = &made.enacting;
	at.paging = &made.paging;
	at.proving = &made.proving;
	at.auditing = &made.auditing;
	at.directing = &made.directing;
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
	at.testing = &made.testing;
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

	made.play.sketches.choice.off = made.hiding.sketches_hidden;
	made.play.sketches.choice.names_off = made.hiding.sketches_off;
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
	shell_tested ( made );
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

	if ( made.bar_menu.open && ( ui.keys.escape || ( ( started || ( ui.pointer.right && !ui.was_right ) ) && !gui::nodes_over_block ( ui ) ) ) )
		made.bar_menu.open = false;

	if ( made.pins.open && ( ui.keys.escape || ( ( started || ( ui.pointer.right && !ui.was_right ) ) && !gui::nodes_over_block ( ui ) ) ) )
		made.pins.open = false;

	if ( made.finder.open && made.finder.shown && ( ui.keys.escape || ( started && !gui::nodes_over_block ( ui ) ) ) ) {

		made.finder.open = false;
		made.finder.target.active = false;
		made.finder.shown = false;
		ui.focus = 0;

	}

	choosing_settle ( made );
	recalling_follow ( made.recall, made.doc, made.chosen, ui.frame );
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
	views_pins_menu ( made );
	shell_tools_menu ( made );
	shell_finder ( made );
	views_adding ( made );
	views_tabbing ( made );
	views_coding_menu ( made );
	views_filing_menu ( made );
	views_scening_menu ( made );
	views_new_scene ( made );
	views_beckoning ( made );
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
	views_panes_settle ( made );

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
	gui::glyph shape = shown ? gui::glyph::PICTURE : kind == content::asset_kind::SOUND ? gui::glyph::SOUND : kind == content::asset_kind::SPLATS ? gui::glyph::POINTS : kind == content::asset_kind::MODEL ? gui::glyph::BOX : carry.path.ends ( PATTERNS_EXTENSION ) || carry.path.ends ( ".scene" ) ? gui::glyph::SCENE : gui::glyph::FILE;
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

	if ( done.message == PATTERNING_FOLLOWED )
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

bool workshop::shell_profile_frame ( shell& made, int64_t draws, int64_t triangles, uint64_t gpu_frame, const int64_t* left ) {

	bool was = made.profiling.capture.recording;

	profiling_keep ( made.profiling, made.stats_shown || made.profiling.overlay_scene );

	if ( !was || !made.profiling.capture.recording )
		return false;

	tools::profile_counts counts;
	const world::world* in = shell_world ( made );

	counts.draws = draws;
	counts.triangles = triangles;
	counts.gpu_frame = gpu_frame;
	stock::bytes_copy ( counts.left, left, sizeof ( counts.left ) );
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