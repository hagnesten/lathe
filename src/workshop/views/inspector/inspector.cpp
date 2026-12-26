#include "workshop/staying/staying.h"
#include "workshop/views/inspector/inspector.h"
#include "workshop/views/panes/panes.h"
#include "workshop/views/pins/pins.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/views/items/items.h"
#include "workshop/views/hierarchy/hierarchy.h"
#include "workshop/views/importing/importing.h"
#include "workshop/views/leftovers/leftovers.h"
#include "workshop/views/picker/picker.h"
#include "workshop/views/wheels/wheels.h"
#include "workshop/views/gradient/gradient.h"
#include "workshop/views/molding/molding.h"
#include "workshop/views/webbing/webbing.h"
#include "workshop/views/hollowing/hollowing.h"
#include "workshop/views/morphs/morphs.h"
#include "workshop/views/outfit/outfit.h"
#include "workshop/views/controls/controls.h"
#include "workshop/views/stances/stances.h"
#include "workshop/views/gestures/gestures.h"
#include "workshop/views/animation/animation.h"
#include "workshop/resting/resting.h"
#include "play/heights/heights.h"
#include "animation/posing/posing.h"
#include "workshop/views/parameters/parameters.h"
#include "workshop/views/singles/singles.h"
#include "workshop/views/tilesheets/tilesheets.h"
#include "workshop/views/curve/curve.h"
#include "workshop/views/cels/cels.h"
#include "workshop/views/lamps/lamps.h"
#include "workshop/views/contour/contour.h"
#include "workshop/views/paving/paving.h"
#include "workshop/views/masks/masks.h"
#include "workshop/whitening/whitening.h"
#include "workshop/ramping/ramping.h"
#include "world/lines/lines.h"
#include "world/store/store.h"
#include "stock/memory/bytes/bytes.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/number/number.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/floating/floating.h"
#include "gui/paint/paint.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::views_inspector ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t side = gui::panel ( ui, "inspector", gui::tone::PANEL );

	gui::grow ( ui, side, 1.0f );

	if ( made.scrubbing && !ui.pointer.down && !ui.was_down ) {

		if ( made.doc )
			workshop::journal_end ( *made.doc );

		made.scrubbing = false;

	}

	if ( views_singles ( made ) || views_importing ( made ) ) {

		gui::end ( ui );

		return;

	}

	const world::world* shown_world = shell_world ( made );
	world::entity one = shown_world && made.selected ? world::scenes_find ( *shown_world, made.selected ) : world::entity ( );

	if ( !one.valid ( ) ) {

		int32_t empty = gui::column ( ui, "empty", 0.0f, made.look.space );

		gui::label ( ui, "Nothing selected", gui::tone::TEXT_DIM );
		gui::end ( ui );
		ui.nodes [ empty ].inset = made.look.space_small;
		gui::end ( ui );

		return;

	}

	const world::world& in = *shown_world;
	inspector_keying keying;
	stock::text pending;
	bool many = made.chosen.count ( ) > 1;

	views_inspector_head ( made, in, one, pending );

	if ( !many && !made.play.playing && made.at && patterning_show ( *made.at, made.selected, made.pattern ) )
		views_inspector_pattern ( made, pending );
	else
		made.pattern.entity = 0;

	gui::scroller ( ui, "fields", INSPECTOR_SECTION_GAP );
	views_inspector_keying ( made, in, one, keying );
	views_pins ( made, in, one, keying, pending );

	for ( int32_t type = 0; type < in.types.types.count ( ); type++ )
		if ( type != in.types.pattern_member && type != in.types.switched_off && world::scene_saved ( in, type ) && world::world_has ( in, one, type ) && ( !many || views_inspector_shared ( made, in, type ) ) )
			views_inspector_section ( made, in, one, type, keying, pending );

	if ( !many )
		views_leftovers ( made, in, one, pending );

	if ( !made.play.playing )
		views_inspector_adding ( made, in, pending );

	gui::end ( ui );
	gui::end ( ui );

	if ( !pending.empty ( ) )
		shell_act ( made, pending.get ( ) );

}

void workshop::views_inspector_head ( shell& made, const world::world& in, world::entity one, stock::text& pending ) {

	gui::context& ui = made.ui;
	stock::writer named;
	stock::writer title;
	bool many = made.chosen.count ( ) > 1;

	if ( many ) {

		named.number ( made.chosen.count ( ) ).add ( " entities" );
		title.add ( "Editing all " ).number ( made.chosen.count ( ) ).add ( "; \xe2\x80\x94 where they differ" );

	} else {

		named.add ( naming_title ( in, one ) );
		title.letter ( '@' ).natural ( made.selected );

	}

	int32_t head = gui::column ( ui, "head", 0.0f, made.look.space_small );

	ui.nodes [ head ].inset = made.look.space_small;

	int32_t line = gui::row ( ui, "name", made.look.space_small );
	bool off = world::world_has ( in, one, in.types.switched_off );

	if ( !made.play.playing ) {

		int32_t box = ui.nodes.count ( );

		if ( gui::check ( ui, "on", !off ) )
			pending = many ? action_line ( "entity_turn" ).text ( "on", off ? "true" : "false" ).take ( ) : action_line ( "entity_turn" ).entity ( "ids", made.selected ).take ( );

		gui::tip ( ui, box, off ? "Turn on" : "Turn off" );

	}

	int32_t name = gui::label_name ( ui, named.get ( ), world::world_has ( in, one, in.types.resting ) ? gui::tone::TEXT_DIM : gui::tone::TEXT );

	gui::size ( ui, line, 0.0f, SHELL_TOOL_SIDE );
	gui::align ( ui, line, gui::node_align::CENTER );
	gui::with_icon ( ui, name, views_hierarchy_glyph ( in, one ), gui::tone::TEXT_DIM );
	gui::grow ( ui, name, 1.0f );
	gui::keep_start ( ui, name );
	ui.nodes [ name ].want_height = made.look.control_height;

	if ( many && shell_icon_tool ( made, "Show as a table", "view_show", gui::glyph::LIST, gui::tone::NONE ) )
		pending = stock::text ( "view_show view=table" );

	if ( !made.play.playing && shell_icon_tool ( made, many ? "Destroy selected" : "Destroy entity", many ? "selection_destroy" : "entity_destroy", gui::glyph::REMOVE, gui::tone::NONE ) )
		pending = many ? stock::text ( "selection_destroy" ) : action_line ( "entity_destroy" ).entity ( "id", made.selected ).take ( );

	gui::end ( ui );

	int32_t key_line = gui::label ( ui, title.get ( ), gui::tone::TEXT_DIM );

	ui.nodes [ key_line ].inset = ( made.play.playing ? 0.0f : CHECK_SIZE + made.look.space_small ) + ICON_SIZE + ICON_GAP;
	gui::keep_start ( ui, key_line );
	gui::end ( ui );

}

void workshop::views_inspector_pattern ( shell& made, stock::text& pending ) {

	gui::context& ui = made.ui;
	const pattern_shown& shown = made.pattern;
	int32_t row = gui::row ( ui, "pattern", made.look.space );

	ui.nodes [ row ].inset = made.look.space;
	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, INSPECTOR_HEADER );

	int32_t name = gui::label ( ui, shown.scene ? "Scene" : "Pattern", gui::tone::TEXT_DIM );

	gui::size ( ui, name, INSPECTOR_NAME_WIDTH, 0.0f );
	gui::keep_start ( ui, name );
	ui.nodes [ name ].inset = PAINT_ARROW + made.look.space_small;

	int32_t file = gui::label ( ui, shown.path.empty ( ) ? "Its file is missing" : stock::path_stem ( shown.path ).get ( ), shown.path.empty ( ) ? gui::tone::TEXT_DIM : gui::tone::TEXT );

	gui::grow ( ui, file, 1.0f );
	gui::keep_start ( ui, file );
	gui::tip ( ui, file, shown.path.get ( ) );

	int32_t tools = gui::row ( ui, "tools" );

	gui::align ( ui, tools, gui::node_align::CENTER );

	if ( shell_icon_tool ( made, shown.scene ? "Revert this entity to its scene" : "Revert this entity to the pattern", "pattern_revert", gui::glyph::UNDO, gui::tone::NONE, !shown.changed.empty ( ) && !shown.path.empty ( ) ) )
		pending = action_line ( "pattern_revert" ).entity ( "id", made.selected ).take ( );

	if ( shell_icon_tool ( made, shown.scene ? "Apply the copy's changes to its scene" : "Apply the copy's changes to the pattern", "pattern_apply", gui::glyph::SAVE, gui::tone::NONE, shown.copy_changed && !shown.path.empty ( ) ) )
		pending = action_line ( "pattern_apply" ).entity ( "id", made.selected ).take ( );

	if ( shell_icon_tool ( made, shown.scene ? "Unpack: stop following the scene" : "Unpack: stop following the pattern", "pattern_unpack", gui::glyph::LINK, gui::tone::NONE ) )
		pending = action_line ( "pattern_unpack" ).entity ( "id", made.selected ).take ( );

	gui::end ( ui );
	gui::end ( ui );

}

bool workshop::views_inspector_revert ( shell& made, const char* path, stock::text& pending ) {

	if ( made.pattern.entity == 0 || made.pattern.path.empty ( ) || !patterning_changed ( made.pattern, path ) )
		return false;

	if ( shell_icon_tool ( made, made.pattern.scene ? "Changed from its scene; revert" : "Changed from the pattern; revert", "pattern_revert", gui::glyph::UNDO, gui::tone::MARK ) )
		pending = action_line ( "pattern_revert" ).entity ( "id", made.selected ).text ( "path", path ).take ( );

	return true;

}

void workshop::views_inspector_section ( shell& made, const world::world& in, world::entity one, int32_t type, inspector_keying& keying, stock::text& pending ) {

	gui::context& ui = made.ui;
	const world::type_record& record = in.types.types [ type ];
	const uint8_t* cell = world::world_read ( in, one, type );
	bool open = made.folded_sections.find ( record.name ) < 0;

	gui::column ( ui, record.name.get ( ) );
	views_inspector_section_head ( made, in, type, open, pending );

	if ( open && cell && type == in.types.grading_3d && made.wheels.open && !made.play.playing && made.chosen.count ( ) <= 1 )
		views_wheels ( made, cell, pending );

	if ( open ) {

		int32_t body = gui::column ( ui, "body", INSPECTOR_ROW_GAP, INSPECTOR_BODY_PADDING );

		ui.nodes [ body ].inset = made.look.space - INSPECTOR_BODY_PADDING;

		bool own = cell && views_panes_inspect ( made, in, one, type, keying, pending );

		for ( int32_t i = 0; cell && !own && i < record.fields.count ( ); i++ )
			if ( !views_pins_holds ( made, record, record.fields [ i ] ) )
				views_inspector_field ( made, in, one, type, record.fields [ i ], cell, keying, pending );

		stock::text wrong = type == in.types.still ? staying_wrong ( in, one ) : stock::text ( );

		if ( !wrong.empty ( ) ) {

			int32_t told = gui::column ( ui, "still wrong" );

			ui.nodes [ told ].inset = PAINT_ARROW + made.look.space_small;
			gui::paragraph ( ui, wrong.get ( ), gui::tone::WARNING );
			gui::end ( ui );

		}

		gui::end ( ui );

	}

	gui::end ( ui );

}

void workshop::views_inspector_section_head ( shell& made, const world::world& in, int32_t type, bool open, stock::text& pending ) {

	gui::context& ui = made.ui;
	const stock::text& name = in.types.types [ type ].name;
	int32_t header = gui::row ( ui, "header", made.look.space_small );
	bool pressed = ui.pointer.down && !ui.was_down && ui.nodes [ header ].hovered;

	ui.nodes [ header ].fill = gui::tone::RAISED;
	ui.nodes [ header ].inset = made.look.space;
	gui::size ( ui, header, 0.0f, INSPECTOR_HEADER );
	gui::align ( ui, header, gui::node_align::CENTER );
	gui::icon ( ui, "fold", open ? gui::glyph::DOWN : gui::glyph::RIGHT, PAINT_ARROW, gui::tone::TEXT_DIM );

	int32_t heading = gui::label_name ( ui, naming_label ( name.get ( ) ).get ( ) );

	gui::tip ( ui, heading, name.get ( ) );
	gui::grow ( ui, heading, 1.0f );
	gui::keep_start ( ui, heading );

	bool on_tool = views_inspector_section_tools ( made, in, type, pending );

	gui::end ( ui );

	if ( !pressed || on_tool )
		return;

	int32_t folded = made.folded_sections.find ( name );

	if ( folded >= 0 )
		made.folded_sections.remove ( folded );
	else
		made.folded_sections.push ( name );

}

bool workshop::views_inspector_over ( const gui::context& ui, int32_t first ) {

	bool over = false;

	for ( int32_t i = first; i < ui.nodes.count ( ); i++ )
		over = over || ui.nodes [ i ].hovered;

	return over;

}

bool workshop::views_inspector_section_tools ( shell& made, const world::world& in, int32_t type, stock::text& pending ) {

	gui::context& ui = made.ui;
	const stock::text& name = in.types.types [ type ].name;
	int32_t first = ui.nodes.count ( );

	if ( !made.play.playing ) {

		bool aimed = made.whitening.id != 0;

		if ( type == in.types.grading_3d && made.chosen.count ( ) <= 1 ) {

			if ( shell_icon_tool ( made, "Color wheels", "", gui::glyph::WHEELS, made.wheels.open ? gui::tone::ACCENT : gui::tone::NONE ) )
				made.wheels.open = !made.wheels.open;

			gui::tip ( ui, first, "Shows lift, gamma and gain as color wheels" );

			if ( shell_icon_tool ( made, "Pick white", "white_pick", gui::glyph::DROPPER, aimed ? gui::tone::ACCENT : gui::tone::NONE ) )
				whitening_aim ( made, !aimed );

		}

		views_inspector_revert ( made, name.get ( ), pending );

		if ( type != in.types.parent && shell_icon_tool ( made, "Remove", "component_remove", gui::glyph::REMOVE, gui::tone::NONE ) )
			pending = made.chosen.count ( ) > 1 ? action_line ( "selection_component_remove" ).text ( "type", name ).take ( ) : action_line ( "component_remove" ).entity ( "id", made.selected ).text ( "type", name ).take ( );

		return views_inspector_over ( ui, first );

	}

	bool kept = keeping_find ( made.kept, made.selected, name.get ( ) ) >= 0;
	bool going = takes_going ( made.takes, made.selected, name.get ( ) );
	stock::list < stock::text > numbers;

	if ( !made.network.running )
		animation::fields_list ( in.types, name.get ( ), numbers );

	if ( !numbers.empty ( ) && shell_icon_tool ( made, going ? "Stop recording" : "Record into a clip", "play_take", gui::glyph::RECORD, going ? gui::tone::ACCENT : gui::tone::NONE ) )
		pending = action_line ( "play_take" ).entity ( "id", made.selected ).text ( "fields", name ).take ( );

	if ( shell_icon_tool ( made, kept ? "Kept after play" : "Keep after play", "play_keep", gui::glyph::PIN, kept ? gui::tone::ACCENT : gui::tone::NONE ) )
		pending = action_line ( "play_keep" ).entity ( "id", made.selected ).text ( "type", name ).take ( );

	return views_inspector_over ( ui, first );

}

bool workshop::views_inspector_own_rows ( shell& made, const world::world& in, world::entity one, int32_t type, const world::field_record& field, inspector_keying& keying, stock::text& pending ) {

	bool morphs = type == in.types.morph_3d;
	bool rigged = type == in.types.rig_3d;
	bool stances = type == in.types.stances_3d;

	if ( type == in.types.wear_3d )
		return true;

	if ( type == in.types.skin_2d ) {

		if ( field.name == "columns" )
			views_webbing_rows ( made, in, one, pending );

		return ( field.name == "columns" || field.name == "rows" ) && views_webbing_own ( in, one );

	}

	if ( type == in.types.morph_2d ) {

		if ( field.name == "keys" )
			views_molding_rows ( made, in, one, keying, pending );

		return field.name != "amount";

	}

	if ( !morphs && !rigged && !stances && type != in.types.animator_3d )
		return false;

	if ( field.name != "keys" )
		return field.name == "values";

	if ( morphs )
		views_morphs ( made, in, one, keying, pending );
	else if ( rigged )
		views_controls ( made, in, one, keying, pending );
	else if ( stances )
		views_stances ( made, in, one, keying, pending );
	else
		views_parameters ( made, in, one, pending );

	return true;

}

void workshop::views_inspector_field ( shell& made, const world::world& in, world::entity one, int32_t type, const world::field_record& field, const uint8_t* cell, inspector_keying& keying, stock::text& pending ) {

	gui::context& ui = made.ui;

	if ( views_inspector_own_rows ( made, in, one, type, field, keying, pending ) )
		return;

	if ( type == in.types.gesture_3d && views_gestures_key ( made, in, one, field, pending ) )
		return;

	if ( type == in.types.cels_2d && views_cels_key ( made, in, one, field, pending ) )
		return;

	if ( type == in.types.light_2d && field.name == "own" && views_lamps_own ( made, in, one, pending ) )
		return;

	if ( !views_field_wanted ( in.types.types [ type ], field, cell ) )
		return;

	if ( type == in.types.tile_map_2d && field.name == "columns" )
		views_tilesheets_row ( made, in, one, pending );

	if ( type == in.types.tile_map_2d && field.name == "art" )
		views_tilesheets_places ( made, in, one, pending );

	if ( type == in.types.heights_3d && field.name == "picture" ) {

		stock::text wrong = play::heights_wrong ( in, one );

		if ( !wrong.empty ( ) ) {

			int32_t line = gui::label ( ui, wrong.get ( ), gui::tone::DANGER );

			gui::keep_start ( ui, line );
			ui.nodes [ line ].inset = PAINT_ARROW + made.look.space_small;

		}

	}

	if ( type == in.types.blockout_3d && field.name == "stamp" )
		return;

	if ( type == in.types.path_3d && ( field.name == "points" || field.name == "count" ) ) {

		if ( field.name == "count" )
			views_paving_rows ( made, in, one, pending );

		return;

	}

	if ( type == in.types.outline_2d && ( field.name == "points" || field.name == "count" ) ) {

		if ( field.name == "count" )
			views_contour_rows ( made, in, one, pending );

		return;

	}

	if ( type == in.types.voxels_3d && field.name == "kind" && field.names.empty ( ) ) {

		world::field_record named = field;

		if ( views_hollowing_kinds ( in, cell, named.names ) ) {

			views_inspector_field ( made, in, one, type, named, cell, keying, pending );

			return;

		}

	}

	if ( world::field_lists ( field ) ) {

		views_items ( made, in, one, type, field, cell, keying, pending );

		return;

	}

	if ( views_field_slotted ( field ) ) {

		for ( int32_t i = 0; i < field.count; i++ )
			if ( type != in.types.follow || views_following_slot ( cell, i ) )
				views_inspector_field ( made, in, one, type, world::types_part ( in.types, field, i ), cell, keying, pending );

		return;

	}

	int32_t row = gui::row ( ui, field.name.get ( ), made.look.space );

	gui::align ( ui, row, gui::node_align::CENTER );

	int32_t name = gui::label_name ( ui, views_field_label ( field ).get ( ), gui::tone::TEXT_DIM );

	gui::size ( ui, name, INSPECTOR_NAME_WIDTH, 0.0f );
	gui::keep_start ( ui, name );
	ui.nodes [ name ].inset = PAINT_ARROW + made.look.space_small;
	gui::tip ( ui, name, made.pins.drawing ? stock::writer ( ).add ( naming_label ( in.types.types [ type ].name.get ( ) ) ).add ( field.tip.empty ( ) ? "" : ": " ).add ( field.tip ).take ( ).get ( ) : field.tip.get ( ) );

	inspector_value value;
	bool live = views_inspector_live ( made, in, type );
	int32_t slot = 0;
	bool item = world::types_listed ( in.types, type, field.name, slot ) != nullptr;
	int32_t pinned = -1;
	int32_t pinned_field = -1;

	if ( !item && pinning_known ( in, pinning_key ( in.types.types [ type ].name, field.name ), pinned, pinned_field ) )
		views_pins_ask ( made, in.types.types [ type ], field, row );

	if ( item ) {

		int32_t last = field.name.find_last ( '.' );
		bool member = last != field.name.find ( "." );

		ui.nodes [ name ].words = member ? naming_label ( field.name.part ( last + 1, field.name.size ( ) - last - 1 ).get ( ) ) : stock::writer ( ).number ( slot ).take ( );
		ui.nodes [ name ].inset = ( PAINT_ARROW + made.look.space_small ) * ( member ? 3.0f : 2.0f );

	}

	views_inspector_read ( made, in, type, field, cell, value );

	if ( !item && views_inspector_revert ( made, views_field_reverted ( value.key ).get ( ), pending ) ) {

		ui.nodes [ name ].want_width = INSPECTOR_NAME_WIDTH - SHELL_TOOL_SIDE - made.look.space;
		ui.nodes [ name ].ink = gui::tone::TEXT;

	}

	if ( value.style != INSPECTOR_GRADIENT && value.style != INSPECTOR_CURVE && !views_inspector_stacks ( value ) )
		gui::size ( ui, row, 0.0f, made.look.control_height );

	if ( field.kind == world::field_kind::BUFFER )
		gui::grow ( ui, gui::label ( ui, views_field_buffer ( in, field, cell + field.offset ).get ( ), gui::tone::TEXT_DIM ), 1.0f );
	else if ( !live )
		views_inspector_played ( made, in, field, cell, value );
	else
		views_inspector_edit ( made, in, field, cell, value, pending );

	views_inspector_key ( made, in, one, keying, value.key.get ( ), type != in.types.parent && value.style != INSPECTOR_GRADIENT, pending );
	views_items_tools ( made, in, type, field, row, name, pending );
	gui::end ( ui );

	if ( !live )
		return;

	if ( value.style == INSPECTOR_NUMBERS && field.color && value.parts.count ( ) == 4 && made.picking.open && made.picking.key == views_inspector_picking ( made, value.key.get ( ) ) )
		views_inspector_picker ( made, value.key.get ( ), value.parts, pending );

	if ( type == in.types.model_3d && field.name == "path" && !made.play.playing )
		views_outfit ( made, in, one, pending );

	if ( value.style == INSPECTOR_MASK )
		views_mask_boxes ( made, in, field, value, pending );

	if ( value.style == INSPECTOR_GRADIENT )
		views_inspector_ramp ( made, value.key.get ( ), cell + field.offset, true, pending );

	if ( value.style == INSPECTOR_CURVE )
		views_inspector_curve ( made, value.key.get ( ), cell + field.offset, true, pending );

	if ( !value.typed.empty ( ) )
		pending = value.typed;

}

bool workshop::views_inspector_live ( const shell& made, const world::world& in, int32_t type ) {

	return !made.play.playing || ( !made.play.watch.on && !made.network.running && type != in.types.parent );

}

void workshop::views_inspector_read ( const shell& made, const world::world& in, int32_t type, const world::field_record& field, const uint8_t* cell, inspector_value& out ) {

	out.key = stock::writer ( ).add ( in.types.types [ type ].name ).letter ( '.' ).add ( field.name ).take ( );
	out.shown = views_field_text ( in, field, cell + field.offset );
	out.style = views_field_style ( in, field, out.shown, out.parts, out.whole );
	out.unit_width = views_inspector_unit_width ( in.types.types [ type ] );

	if ( made.chosen.count ( ) > 1 && views_inspector_mixed ( made, in, type, field, out.shown, out.mixed ) && out.style != INSPECTOR_NUMBERS )
		out.shown = stock::text ( INSPECTOR_MIXED );

}

void workshop::views_inspector_played ( shell& made, const world::world& in, const world::field_record& field, const uint8_t* cell, const inspector_value& value ) {

	gui::context& ui = made.ui;
	stock::text shown = value.shown;

	if ( value.style == INSPECTOR_GRADIENT ) {

		world::ramp played;

		world::ramp_read ( cell + field.offset, played );
		views_gradient_shown ( made, played, -1 );

		return;

	}

	if ( value.style == INSPECTOR_CURVE ) {

		world::curve played;

		world::curve_read ( cell + field.offset, played );
		views_curve_shown ( made, played, -1 );

		return;

	}

	if ( value.style == INSPECTOR_NAMED ) {

		int64_t index = -1;

		stock::scan_number ( shown.get ( ), shown.size ( ), index );

		if ( index >= 0 && index < field.names.count ( ) )
			shown = naming_label ( field.names [ static_cast < int32_t > ( index ) ].get ( ) );

	}

	if ( value.style == INSPECTOR_MASK ) {

		stock::list < stock::text > names;
		int64_t mask = 0;

		views_mask_names ( in, field.boxes, names );

		if ( stock::scan_number ( shown.get ( ), shown.size ( ), mask ).fine )
			shown = views_mask_brief ( static_cast < uint32_t > ( mask ), names );

	}

	if ( field.color && value.style == INSPECTOR_NUMBERS && value.parts.count ( ) == 4 ) {

		float shade [ 4 ] = { };

		for ( int32_t i = 0; i < 4; i++ ) {

			double part = 0.0;

			gui::number_read ( value.parts [ i ], part );
			shade [ i ] = static_cast < float > ( part );

		}

		gui::swatch ( ui, "swatch", shade, CHECK_SIZE + 4.0f );

	}

	shown = value.style == INSPECTOR_LAYERS ? views_inspector_layers_shown ( made.play.layers, field, shown ) : views_field_plain ( in, field, shown );

	if ( shown.empty ( ) && field.kind == world::field_kind::ENTITY )
		shown = stock::text ( "None" );

	stock::text brief = value.style == INSPECTOR_NUMBERS && !value.whole ? views_inspector_brief ( value.parts ) : shown;
	int32_t words = gui::label ( ui, brief.get ( ) );

	gui::grow ( ui, words, 1.0f );
	gui::keep_start ( ui, words );

	if ( !( brief == shown ) )
		gui::tip ( ui, words, shown.get ( ) );

}

void workshop::views_inspector_edit ( shell& made, const world::world& in, const world::field_record& field, const uint8_t* cell, inspector_value& value, stock::text& pending ) {

	gui::context& ui = made.ui;
	const char* key = value.key.get ( );

	if ( value.style == INSPECTOR_CHECK ) {

		if ( gui::check ( ui, key, value.shown == "true" ) )
			pending = views_field_line ( made, key, stock::text ( value.shown == "true" ? "false" : "true" ) );

		gui::space ( ui, "after", 1.0f );

	} else if ( value.style == INSPECTOR_NUMBERS ) {

		views_inspector_numbers ( made, field, value, pending );

	} else if ( value.style == INSPECTOR_GRADIENT ) {

		views_inspector_ramp ( made, key, cell + field.offset, false, pending );

	} else if ( value.style == INSPECTOR_CURVE ) {

		views_inspector_curve ( made, key, cell + field.offset, false, pending );

	} else if ( value.style == INSPECTOR_LAYERS ) {

		int32_t place = ui.nodes.count ( );

		views_inspector_layers ( made, key, field, value.shown, pending );
		gui::grow ( ui, place, 1.0f );

	} else if ( value.style == INSPECTOR_MASK ) {

		views_mask_drawer ( made, in, field, value );

	} else if ( value.style == INSPECTOR_NAMED ) {

		views_inspector_choice ( made, field, value, pending );

	} else {

		views_inspector_words ( made, in, field, value, pending );

	}

}

void workshop::views_inspector_ramp ( shell& made, const char* key, const uint8_t* at, bool stops, stock::text& pending ) {

	world::ramp edited;

	world::ramp_read ( at, edited );

	int32_t done = stops ? views_gradient_key ( made, key, edited ) : views_gradient_bar ( made, key, edited );

	if ( done != PICKER_NONE )
		views_inspector_apply ( made, views_field_line ( made, key, ramping_values ( edited ) ), done, pending );

}

void workshop::views_inspector_curve ( shell& made, const char* key, const uint8_t* at, bool points, stock::text& pending ) {

	world::curve edited;

	world::curve_read ( at, edited );

	int32_t done = points ? views_curve_key ( made, key, edited ) : views_curve_graph ( made, key, edited );

	if ( done != PICKER_NONE )
		views_inspector_apply ( made, views_field_line ( made, key, bending_values ( edited ) ), done, pending );

}

void workshop::views_inspector_choice ( shell& made, const world::field_record& field, const inspector_value& value, stock::text& pending ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > titles;
	int64_t index = -1;
	int32_t picked = -1;
	int32_t place = ui.nodes.count ( );

	stock::scan_number ( value.shown.get ( ), value.shown.size ( ), index );

	for ( const stock::text& one : field.names )
		titles.push ( naming_label ( one.get ( ) ) );

	stock::text current = index >= 0 && index < titles.count ( ) ? titles [ static_cast < int32_t > ( index ) ] : value.shown;

	if ( gui::choice ( ui, value.key.get ( ), current.get ( ), titles, picked ) && picked >= 0 && picked != index )
		pending = views_field_line ( made, value.key.get ( ), stock::writer ( ).number ( picked ).take ( ) );

	gui::grow ( ui, place, 1.0f );

}

void workshop::views_inspector_words ( shell& made, const world::world& in, const world::field_record& field, inspector_value& value, stock::text& pending ) {

	gui::context& ui = made.ui;
	stock::text edited;
	int32_t place = ui.nodes.count ( );
	bool entity = field.kind == world::field_kind::ENTITY && field.count == 1;
	stock::text plain = entity ? value.shown : views_field_plain ( in, field, value.shown );
	bool kept = gui::field_kept ( gui::text_field ( ui, value.key.get ( ), plain.get ( ), edited ) );

	gui::grow ( ui, place, 1.0f );

	if ( field.kind == world::field_kind::ENTITY && field.count > 1 )
		gui::field_hint ( ui, place, "None" );

	if ( kept && !( edited == plain ) )
		value.typed = views_field_line ( made, value.key.get ( ), views_field_typed ( field, edited ) );

	if ( entity && !ui.nodes [ place ].focused )
		ui.nodes [ place ].words = views_field_plain ( in, field, value.shown );

	if ( !entity && ( field.count != 1 || ( field.kind != world::field_kind::ASSET && ( field.kind != world::field_kind::TEXT || field.asset == TYPES_ASSET_NONE ) ) ) )
		return;

	bool object = made.single.drawing;

	if ( !field.object.empty ( ) && plain.ends ( ".json" ) ) {

		int32_t open = ui.nodes.count ( );

		if ( shell_icon_tool ( made, "Open object", "object_show", gui::glyph::INSPECTOR, gui::tone::NONE ) )
			pending = action_line ( "object_show" ).text ( "path", plain ).take ( );

		ui.nodes [ open ].want_width = made.look.control_height;
		ui.nodes [ open ].want_height = made.look.control_height;

	}

	if ( made.play.playing && !object )
		return;

	int32_t pick = ui.nodes.count ( );

	if ( shell_icon_tool ( made, "Pick", object ? "object_pick" : "field_pick", gui::glyph::SEARCH, gui::tone::NONE ) )
		pending = object ? action_line ( "object_pick" ).text ( "path", made.single.relative ).text ( "field", field.name ).take ( ) : action_line ( "field_pick" ).entity ( "id", made.selected ).text ( "field", value.key ).take ( );

	ui.nodes [ pick ].want_width = made.look.control_height;
	ui.nodes [ pick ].want_height = made.look.control_height;

}

void workshop::views_inspector_adding ( shell& made, const world::world& in, stock::text& pending ) {

	gui::context& ui = made.ui;
	stock::text wanted;

	gui::column ( ui, "entity tools", 0.0f, made.look.space );

	int32_t place = ui.nodes.count ( );
	bool adding = gui::text_field ( ui, "add component", "", wanted ) == gui::field_end::ENTERED;

	bool focused = ui.focus == ui.nodes [ place ].id;
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ place ].id );

	gui::field_hint ( ui, place, "Add component" );
	gui::end ( ui );

	if ( focused && before && !adding ) {

		if ( !made.adding.open || made.adding.query != ui.editing ) {

			made.adding.at = 0;
			made.adding.steered = false;

		}

		made.adding.open = true;
		made.adding.x = before->x;
		made.adding.y = before->y;
		made.adding.width = before->width;
		made.adding.height = before->height;
		made.adding.query = ui.editing;

	}

	if ( made.adding.open )
		made.adding.seen = ui.frame;

	if ( !adding )
		return;

	stock::text type = views_inspector_type ( in, wanted );

	if ( !made.adding.best.empty ( ) && ( made.adding.steered || ( !wanted.empty ( ) && world::types_find ( in.types, type.get ( ) ) < 0 ) ) )
		type = made.adding.best;

	made.adding = adding_view ( );

	if ( type.empty ( ) )
		return;

	pending = made.chosen.count ( ) > 1 ? action_line ( "selection_component_add" ).text ( "type", type ).take ( ) : action_line ( "component_add" ).entity ( "id", made.selected ).text ( "type", type ).take ( );

}

stock::text workshop::views_field_label ( const world::field_record& field ) {

	int32_t dot = field.name.find ( "." );
	int64_t at = 0;

	if ( dot < 0 || !stock::scan_number ( field.name.get ( ) + dot + 1, field.name.size ( ) - dot - 1, at ).fine )
		return naming_label ( field.name.get ( ) );

	return stock::writer ( ).add ( naming_label ( field.name.part ( 0, dot ).get ( ) ) ).letter ( ' ' ).number ( at + 1 ).take ( );

}

bool workshop::views_field_slotted ( const world::field_record& field ) {

	bool listed = field.kind == world::field_kind::ENTITY || field.kind == world::field_kind::ASSET || field.kind == world::field_kind::TEXT || field.kind == world::field_kind::RECORD;

	return listed && field.count > 1 && field.count <= INSPECTOR_SLOTS_MOST;

}

bool workshop::views_following_slot ( const uint8_t* cell, int32_t at ) {

	lathe::follow how;

	stock::bytes_copy ( &how, cell, sizeof ( how ) );

	return at == 0 || how.targets [ at ].valid ( ) || how.targets [ at - 1 ].valid ( );

}

stock::text workshop::views_field_reverted ( const stock::text& key ) {

	return key.ends ( ".0" ) ? key.part ( 0, key.size ( ) - 2 ) : key;

}

bool workshop::views_field_wanted ( const world::type_record& record, const world::field_record& field, const uint8_t* cell ) {

	uint32_t kind = 0;

	if ( field.hidden )
		return false;

	if ( field.shown_for == 0 )
		return true;

	stock::bytes_copy ( &kind, cell + record.fields [ 0 ].offset, 4 );

	return kind >= 32 || ( field.shown_for & 1u << kind ) != 0;

}

void workshop::views_inspector_keying ( const shell& made, const world::world& in, world::entity one, inspector_keying& out ) {

	stock::text path;
	stock::text why;
	world::entity clip;
	world::entity animator;

	out.shown = false;

	if ( made.play.playing || made.chosen.count ( ) > 1 || !dock_is_shown ( made.layout, static_cast < int32_t > ( dock_view::ANIMATION ) ) || !views_animation_load ( made, clip, animator, out.data ) || one == clip )
		return;

	if ( one != animator ) {

		if ( !animation::posing_path ( in, animator, one, path, why ) )
			return;

		int32_t found = animation::clips_name_find ( out.data, path.get ( ), true );

		if ( found < 0 )
			return;

		out.target = static_cast < uint32_t > ( found );

	}

	out.shown = true;

}

bool workshop::views_inspector_keyed ( const shell& made, const world::world& in, world::entity one, inspector_keying& keying, const stock::list < stock::text >& parts ) {

	for ( const stock::text& part : parts ) {

		uint32_t channel = 0;

		if ( !resting_channel ( in, one, keying.target, part.get ( ), keying.data, channel ) )
			return false;

		int32_t track = animation::clips_track_find ( keying.data, keying.target, channel );

		if ( track < 0 )
			continue;

		for ( const animation::clip_key& key : keying.data.tracks [ track ].keys )
			if ( stock::abs ( key.time - made.animation.time ) < 1.0e-4f )
				return true;

	}

	return false;

}

void workshop::views_inspector_key_tool ( shell& made, const char* field, bool keyed, stock::text& pending ) {

	int32_t place = made.ui.nodes.count ( );

	if ( shell_icon_tool ( made, keyed ? "Key again" : "Key", "animation_key", gui::glyph::RECORD, keyed ? gui::tone::ACCENT : gui::tone::TEXT_DIM ) )
		pending = action_line ( "animation_key" ).entity ( "id", made.selected ).text ( "channels", field ).take ( );

	made.ui.nodes [ place ].want_width = SHELL_TOOL_SIDE;
	made.ui.nodes [ place ].want_height = made.look.control_height;

}

void workshop::views_inspector_key ( shell& made, const world::world& in, world::entity one, inspector_keying& keying, const char* field, bool keyable, stock::text& pending ) {

	stock::list < stock::text > parts;

	if ( !keying.shown )
		return;

	if ( keyable )
		animation::fields_list ( in.types, field, parts );

	if ( !parts.empty ( ) && parts.count ( ) <= INSPECTOR_KEYED_MOST ) {

		views_inspector_key_tool ( made, field, views_inspector_keyed ( made, in, one, keying, parts ), pending );

		return;

	}

	int32_t blank = gui::column ( made.ui, "no key" );

	gui::size ( made.ui, blank, SHELL_TOOL_SIDE, 0.0f );
	gui::end ( made.ui );

}

int32_t workshop::views_field_style ( const world::world& in, const world::field_record& field, const stock::text& shown, stock::list < stock::text >& parts, bool& whole ) {

	parts.clear ( );
	whole = false;

	if ( field.kind == world::field_kind::RECORD && field.count == 1 && field.record >= 0 && field.record == in.types.gradient )
		return INSPECTOR_GRADIENT;

	if ( field.kind == world::field_kind::RECORD && field.count == 1 && field.record >= 0 && field.record == in.types.curve )
		return INSPECTOR_CURVE;

	if ( field.kind == world::field_kind::BOOLEAN && field.count == 1 )
		return INSPECTOR_CHECK;

	if ( field.boxes > 0 )
		return INSPECTOR_MASK;

	if ( !field.names.empty ( ) && field.count == 1 )
		return INSPECTOR_NAMED;

	if ( field.layers != world::field_layers::NONE )
		return INSPECTOR_LAYERS;

	world::field_kind kind = field.kind;
	int32_t count = field.count;

	if ( field.kind == world::field_kind::RECORD && field.count == 1 ) {

		const world::type_record* inner = world::types_at ( in.types, field.record );

		if ( !inner || inner->fields.empty ( ) )
			return INSPECTOR_TEXT;

		kind = inner->fields [ 0 ].kind;
		count = inner->fields.count ( );

		for ( const world::field_record& one : inner->fields )
			if ( one.kind != kind || one.count != 1 )
				return INSPECTOR_TEXT;

	}

	if ( kind < world::field_kind::INT8 || kind > world::field_kind::FLOAT64 )
		return INSPECTOR_TEXT;

	int32_t from = 0;

	for ( int32_t i = 0; i <= shown.size ( ); i++ ) {

		if ( i < shown.size ( ) && shown [ i ] != ' ' )
			continue;

		if ( i > from )
			parts.push ( shown.part ( from, i - from ) );

		from = i + 1;

	}

	if ( parts.count ( ) != count ) {

		parts.clear ( );

		return INSPECTOR_TEXT;

	}

	whole = kind != world::field_kind::FLOAT32 && kind != world::field_kind::FLOAT64;

	return INSPECTOR_NUMBERS;

}

stock::text workshop::views_inspector_layers_shown ( const play::meeting_rules& layers, const world::field_record& field, const stock::text& shown ) {

	int64_t value = 0;

	if ( !stock::scan_number ( shown.get ( ), shown.size ( ), value ).fine )
		return shown;

	if ( field.layers == world::field_layers::ONE )
		return value >= 0 && value < SHAPES_LAYERS ? play::meeting_label ( layers, static_cast < int32_t > ( value ) ) : shown;

	int32_t count = 0;
	int32_t last = 0;
	int32_t without = 0;

	for ( int32_t i = 0; i < SHAPES_LAYERS; i++ ) {

		if ( ( ( value >> i ) & 1u ) == 0 ) {

			without = i;

			continue;

		}

		last = i;
		count++;

	}

	if ( count == 1 )
		return play::meeting_label ( layers, last );

	if ( count == SHAPES_LAYERS - 1 )
		return stock::writer ( ).add ( "All but " ).add ( play::meeting_label ( layers, without ) ).take ( );

	return count == SHAPES_LAYERS ? stock::text ( "All layers" ) : count == 0 ? stock::text ( "No layers" ) : stock::writer ( ).number ( count ).add ( " of " ).number ( SHAPES_LAYERS ).add ( " layers" ).take ( );

}

void workshop::views_inspector_layers ( shell& made, const char* key, const world::field_record& field, const stock::text& shown, stock::text& pending ) {

	const play::meeting_rules plain;
	const play::meeting_rules& layers = made.at && made.at->game ? made.at->game->layers : plain;
	bool many = field.layers == world::field_layers::MANY;
	stock::list < stock::text > titles;
	stock::list < int32_t > meant;
	int64_t value = 0;
	int32_t picked = -1;
	bool known = stock::scan_number ( shown.get ( ), shown.size ( ), value ).fine;

	if ( many ) {

		titles.push ( stock::text ( "All layers" ) );
		titles.push ( stock::text ( "No layers" ) );

	}

	for ( int32_t i = 0; i < SHAPES_LAYERS; i++ ) {

		bool on = known && ( many ? ( ( value >> i ) & 1u ) != 0 : value == i );

		if ( i > 0 && !play::meeting_used ( layers, i ) && ( many || !on ) )
			continue;

		stock::writer title;

		if ( many )
			title.add ( on ? "Leave out " : "Add " );

		titles.push ( title.add ( play::meeting_label ( layers, i ) ).take ( ) );
		meant.push ( i );

	}

	if ( !gui::choice ( made.ui, key, views_inspector_layers_shown ( layers, field, shown ).get ( ), titles, picked ) || picked < 0 )
		return;

	int64_t next = picked == 0 ? 0xFFFFFFFFll : 0ll;

	if ( !many )
		next = meant [ picked ];
	else if ( picked >= INSPECTOR_LAYERS_FIXED )
		next = value ^ ( 1ll << meant [ picked - INSPECTOR_LAYERS_FIXED ] );

	if ( !known || next != value )
		pending = views_field_line ( made, key, stock::text ( stock::writer ( ).number ( next ).get ( ) ) );

}

stock::text workshop::views_inspector_short ( const stock::text& exact, double value ) {

	double size = stock::abs ( value );

	if ( size < INSPECTOR_SHORT_LEAST || size >= INSPECTOR_SHORT_MOST )
		return exact;

	stock::text rounded = stock::writer ( ).real ( stock::round ( value * INSPECTOR_SHORT_STEPS ) / INSPECTOR_SHORT_STEPS ).take ( );

	return rounded.size ( ) < exact.size ( ) ? rounded : exact;

}

float workshop::views_inspector_unit_width ( const world::type_record& record ) {

	int32_t most = 0;

	for ( const world::field_record& one : record.fields )
		most = stock::max ( most, one.unit.size ( ) );

	return most > INSPECTOR_UNIT_SHORT ? static_cast < float > ( most ) * INSPECTOR_UNIT_LETTER : INSPECTOR_UNIT_WIDTH;

}

bool workshop::views_inspector_stacks ( const inspector_value& value ) {

	return value.style == INSPECTOR_NUMBERS && value.parts.count ( ) > INSPECTOR_LINE_MOST;

}

void workshop::views_inspector_numbers ( shell& made, const world::field_record& field, const inspector_value& value, stock::text& pending ) {

	const char* key = value.key.get ( );
	const stock::list < stock::text >& parts = value.parts;
	const bool* mixed = value.mixed;
	bool whole = value.whole;

	gui::context& ui = made.ui;
	bool listed = field.kind != world::field_kind::RECORD && field.count > 2;
	const char* names [ 4 ] = { listed ? "1" : "x", listed ? "2" : "y", listed ? "3" : "z", listed ? "4" : "w" };
	double values [ INSPECTOR_PARTS_MOST ] = { };
	double step = whole ? 1.0 : field.most > field.least ? stock::min ( ( field.most - field.least ) / INSPECTOR_RANGE_STEPS, 1.0 ) : INSPECTOR_STEP;

	for ( int32_t i = 0; i < parts.count ( ) && i < INSPECTOR_PARTS_MOST; i++ )
		gui::number_read ( parts [ i ], values [ i ] );

	if ( field.color && parts.count ( ) == 4 ) {

		float shade [ 4 ] = { static_cast < float > ( values [ 0 ] ), static_cast < float > ( values [ 1 ] ), static_cast < float > ( values [ 2 ] ), static_cast < float > ( values [ 3 ] ) };
		int32_t swatch = gui::swatch ( ui, "swatch", shade, CHECK_SIZE + 4.0f );

		if ( ui.pointer.down && !ui.was_down && ui.nodes [ swatch ].hovered )
			views_inspector_toggle_picker ( made, views_inspector_picking ( made, key ) );

	}

	bool stacks = views_inspector_stacks ( value );

	if ( stacks )
		gui::grow ( ui, gui::column ( ui, stock::writer ( ).add ( key ).add ( ".lines" ).take ( ).get ( ), made.look.space_small ), 1.0f );

	for ( int32_t i = 0; i < parts.count ( ) && i < INSPECTOR_PARTS_MOST; i++ ) {

		if ( stacks && i % INSPECTOR_LINE == 0 )
			gui::size ( ui, gui::row ( ui, stock::writer ( ).add ( key ).add ( ".line." ).number ( i ).take ( ).get ( ), made.look.space ), 0.0f, made.look.control_height );

		double changed = values [ i ];
		stock::writer part_key;

		part_key.add ( key ).letter ( '.' ).number ( i );

		int32_t pair = gui::row ( ui, part_key.get ( ), made.look.space_small );

		gui::size ( ui, pair, 1.0f, 0.0f );
		gui::grow ( ui, pair, 1.0f );
		gui::align ( ui, pair, gui::node_align::CENTER );

		if ( parts.count ( ) > 1 && parts.count ( ) <= 4 && !field.color )
			gui::label ( ui, names [ i ], gui::tone::TEXT_DIM, i );
		else if ( stacks )
			gui::size ( ui, gui::label ( ui, stock::writer ( ).number ( i ).take ( ).get ( ), gui::tone::TEXT_DIM, i ), INSPECTOR_NUMBER_WIDTH, 0.0f );

		int32_t place = ui.nodes.count ( );
		int32_t done = gui::number ( ui, part_key.get ( ), mixed && mixed [ i ] ? INSPECTOR_MIXED : parts [ i ].get ( ), values [ i ], step, changed, i );

		gui::grow ( ui, place, 1.0f );
		gui::end ( ui );

		if ( stacks && ( i % INSPECTOR_LINE == INSPECTOR_LINE - 1 || i + 1 == stock::min ( parts.count ( ), INSPECTOR_PARTS_MOST ) ) )
			gui::end ( ui );

		if ( !whole && !ui.nodes [ place ].focused && !( mixed && mixed [ i ] ) && parts [ i ].size ( ) > INSPECTOR_LONG ) {

			gui::tip ( ui, place, parts [ i ].get ( ) );
			ui.nodes [ place ].words = views_inspector_short ( parts [ i ], values [ i ] );

		}

		if ( ui.nodes [ place ].hovered && !ui.nodes [ place ].focused )
			made.cursor = SHELL_CURSOR_ACROSS;

		if ( done == NUMBER_NONE )
			continue;

		if ( field.most > field.least )
			changed = stock::clamp ( changed, field.least, field.most );

		stock::writer values_line;

		for ( int32_t j = 0; j < parts.count ( ); j++ ) {

			if ( j > 0 )
				values_line.letter ( ' ' );

			if ( j != i )
				values_line.add ( parts [ j ] );
			else if ( done == NUMBER_WRONG )
				values_line.add ( ui.editing );
			else if ( whole )
				values_line.number ( static_cast < int64_t > ( stock::round ( changed ) ) );
			else if ( done == NUMBER_DRAGGING || made.scrubbing )
				values_line.real ( stock::round ( changed * 1000.0 ) / 1000.0 );
			else
				values_line.real ( changed );

		}

		stock::text line = views_field_line ( made, key, stock::text ( values_line.get ( ) ) );

		if ( made.chosen.count ( ) > 1 ) {

			stock::writer one;

			if ( done == NUMBER_WRONG )
				one.add ( ui.editing );
			else if ( whole )
				one.number ( static_cast < int64_t > ( stock::round ( changed ) ) );
			else if ( done == NUMBER_DRAGGING || made.scrubbing )
				one.real ( stock::round ( changed * 1000.0 ) / 1000.0 );
			else
				one.real ( changed );

			line = action_line ( made.play.playing ? "play_set" : "selection_field_set" ).text ( "field", key ).number ( "part", i ).text ( "values", one.get ( ) ).take ( );

		}

		views_inspector_apply ( made, line, done == NUMBER_DRAGGING ? PICKER_DRAGGING : PICKER_DONE, pending );

	}

	if ( stacks )
		gui::end ( ui );

	if ( !field.unit.empty ( ) ) {

		int32_t unit = gui::label ( ui, field.unit.get ( ), gui::tone::TEXT_DIM );

		ui.nodes [ unit ].want_width = value.unit_width;

	}

}

stock::text workshop::views_inspector_brief ( const stock::list < stock::text >& parts ) {

	stock::writer out;

	for ( int32_t i = 0; i < parts.count ( ); i++ ) {

		double value = 0.0;

		if ( i > 0 )
			out.letter ( ' ' );

		if ( gui::number_read ( parts [ i ], value ) )
			out.real ( stock::round ( value * INSPECTOR_BRIEF ) / INSPECTOR_BRIEF );
		else
			out.add ( parts [ i ] );

	}

	return out.take ( );

}

stock::text workshop::views_inspector_picking ( const shell& made, const char* key ) {

	return stock::text ( stock::writer ( ).natural ( made.selected ).letter ( ' ' ).add ( key ).get ( ) );

}

void workshop::views_inspector_picker ( shell& made, const char* key, const stock::list < stock::text >& parts, stock::text& pending ) {

	double rgba [ 4 ] = { };

	for ( int32_t i = 0; i < 4; i++ )
		gui::number_read ( parts [ i ], rgba [ i ] );

	int32_t done = views_picker ( made, rgba );

	if ( done == PICKER_NONE )
		return;

	stock::writer values_line;

	for ( int32_t i = 0; i < 4; i++ ) {

		if ( i > 0 )
			values_line.letter ( ' ' );

		values_line.real ( rgba [ i ] );

	}

	views_inspector_apply ( made, views_field_line ( made, key, stock::text ( values_line.get ( ) ) ), done, pending );

}

void workshop::views_inspector_apply ( shell& made, const stock::text& line, int32_t done, stock::text& pending ) {

	if ( done == PICKER_DRAGGING ) {

		if ( !made.scrubbing && made.doc ) {

			if ( !made.play.playing )
				workshop::journal_begin ( *made.doc, "Set field", made.at ? made.at->actor.get ( ) : "" );

			made.scrubbing = true;

		}

		if ( made.registry && made.at )
			actions_command ( *made.registry, *made.at, line.get ( ) );

	} else if ( made.scrubbing && made.doc ) {

		shell_act ( made, line.get ( ) );
		workshop::journal_end ( *made.doc );
		made.scrubbing = false;

	} else {

		pending = line;

	}

}

void workshop::views_inspector_toggle_picker ( shell& made, const stock::text& picking ) {

	bool same = made.picking.open && made.picking.key == picking;

	made.picking.open = !same;
	made.picking.key = picking;
	made.picking.active = PICKING_NONE;
	made.picking.kept [ 0 ] = -1.0;

}

stock::text workshop::views_field_plain ( const world::world& in, const world::field_record& field, const stock::text& shown ) {

	if ( field.kind == world::field_kind::ENTITY && field.count > 1 )
		return views_field_links ( shown );

	if ( field.count != 1 )
		return shown;

	if ( field.kind == world::field_kind::ENTITY ) {

		if ( shown == INSPECTOR_MIXED )
			return shown;

		world::entity linked = shown.starts ( "@" ) ? world::scenes_find ( in, actions_id ( shown.get ( ) ) ) : world::entity ( );

		return linked.valid ( ) ? naming_title ( in, linked ) : stock::text ( "None" );

	}

	stock::lines_document read;

	if ( ( field.kind != world::field_kind::TEXT && field.kind != world::field_kind::ASSET ) || !shown.starts ( "\"" ) || !stock::lines_read ( shown.get ( ), shown.size ( ), read ) || read.tokens.count ( ) != 1 )
		return shown;

	stock::text plain ( stock::lines_letters ( read, &read.tokens [ 0 ] ), read.tokens [ 0 ].text_size );

	return plain.starts ( "\"" ) || plain.find ( "\n" ) >= 0 ? shown : plain;

}

stock::text workshop::views_field_links ( const stock::text& shown ) {

	stock::text held = shown;

	while ( held.ends ( " none" ) )
		held = held.part ( 0, held.size ( ) - 5 );

	return held == "none" ? stock::text ( ) : held;

}

stock::text workshop::views_field_typed ( const world::field_record& field, const stock::text& typed ) {

	if ( field.kind == world::field_kind::ENTITY && field.count > 1 ) {

		stock::writer whole;
		int32_t links = 0;

		whole.add ( typed );

		for ( int32_t i = 0; i < typed.size ( ); i++ )
			links += typed [ i ] != ' ' && ( i == 0 || typed [ i - 1 ] == ' ' ) ? 1 : 0;

		for ( ; links < field.count; links++ )
			whole.add ( " none" );

		return whole.take ( );

	}

	if ( ( field.kind != world::field_kind::TEXT && field.kind != world::field_kind::ASSET ) || field.count != 1 || typed.starts ( "\"" ) )
		return typed;

	stock::lines_writer quoted;

	stock::lines_text ( quoted, typed.get ( ), typed.size ( ) );

	stock::text made ( quoted.out.get ( ), quoted.out.size ( ) );

	return made.starts ( " " ) ? made.part ( 1, made.size ( ) - 1 ) : made;

}

stock::text workshop::views_inspector_type ( const world::world& in, const stock::text& wanted ) {

	for ( int32_t type = 0; type < in.types.types.count ( ); type++ )
		if ( world::scene_saved ( in, type ) && in.types.types [ type ].name == wanted )
			return wanted;

	for ( int32_t type = 0; type < in.types.types.count ( ); type++ ) {

		const stock::text& name = in.types.types [ type ].name;

		if ( world::scene_saved ( in, type ) && ( stock::equal_folded ( name.get ( ), wanted.get ( ) ) || stock::equal_folded ( naming_label ( name.get ( ) ).get ( ), wanted.get ( ) ) ) )
			return name;

	}

	return wanted;

}

stock::text workshop::views_field_line ( const shell& made, const char* key, const stock::text& values ) {

	if ( made.single.drawing )
		return action_line ( "object_set" ).text ( "path", made.single.relative ).text ( "field", key + made.single.type.size ( ) + 1 ).text ( "values", values ).take ( );

	if ( made.play.playing && made.chosen.count ( ) > 1 )
		return action_line ( "play_set" ).text ( "field", key ).text ( "values", values ).take ( );

	if ( made.play.playing )
		return action_line ( "play_set" ).entity ( "id", made.selected ).text ( "field", key ).text ( "values", values ).take ( );

	if ( made.chosen.count ( ) > 1 )
		return action_line ( "selection_field_set" ).text ( "field", key ).text ( "values", values ).take ( );

	return action_line ( "field_set" ).entity ( "id", made.selected ).text ( "field", key ).text ( "values", values ).take ( );

}

bool workshop::views_inspector_shared ( const shell& made, const world::world& in, int32_t type ) {

	for ( uint64_t id : made.chosen ) {

		world::entity one = world::scenes_find ( in, id );

		if ( !one.valid ( ) || !world::world_has ( in, one, type ) )
			return false;

	}

	return true;

}

bool workshop::views_inspector_mixed ( const shell& made, const world::world& in, int32_t type, const world::field_record& field, const stock::text& shown, bool* mixed ) {

	stock::list < stock::text > mine;
	bool differs = false;
	bool whole = false;

	views_field_style ( in, field, shown, mine, whole );

	for ( uint64_t id : made.chosen ) {

		world::entity one = world::scenes_find ( in, id );
		const uint8_t* cell = views_items_base ( in, one, type, field.name );

		if ( !cell || id == made.selected )
			continue;

		stock::text theirs = views_field_text ( in, field, cell + field.offset );
		stock::list < stock::text > parts;

		if ( theirs == shown )
			continue;

		differs = true;
		views_field_style ( in, field, theirs, parts, whole );

		for ( int32_t i = 0; i < mine.count ( ) && i < INSPECTOR_PARTS_MOST; i++ )
			mixed [ i ] = mixed [ i ] || i >= parts.count ( ) || !( parts [ i ] == mine [ i ] );

	}

	return differs;

}

stock::text workshop::views_field_text ( const world::world& in, const world::field_record& field, const uint8_t* at ) {

	stock::lines_writer out;

	world::scene_write_held ( in, field, at, out );

	stock::text written ( out.out.get ( ), out.out.size ( ) );

	return written.starts ( " " ) ? written.part ( 1, written.size ( ) - 1 ) : written;

}

stock::text workshop::views_field_buffer ( const world::world& in, const world::field_record& field, const uint8_t* at ) {

	world::store_handle handle;
	int32_t size = 0;

	if ( field.kind == world::field_kind::BUFFER && field.count == 1 ) {

		stock::bytes_copy ( &handle, at, 8 );
		size = world::store_size ( in.data, handle );

	}

	if ( size <= 0 )
		return stock::text ( "Empty" );

	return stock::text ( stock::writer ( ).number ( size ).add ( size == 1 ? " byte" : " bytes" ).get ( ) );

}