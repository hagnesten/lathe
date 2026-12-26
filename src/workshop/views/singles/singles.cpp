#include "workshop/views/singles/singles.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/browsing/browsing.h"
#include "workshop/views/content/content.h"
#include "workshop/views/inspector/inspector.h"
#include "workshop/views/masks/masks.h"
#include "gui/paint/paint.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool workshop::views_singles ( shell& made ) {

	gui::context& ui = made.ui;
	single_sheet& sheet = made.single;
	stock::text pending;

	if ( !made.at || !made.at->game || !made.doc || !made.doc->in )
		return false;

	if ( !made.single_wanted.empty ( ) ) {

		views_content_pick ( made, made.single_wanted, listing_kind::OTHER );
		made.single_wanted = stock::text ( );

	}

	if ( made.tuning.path.empty ( ) || made.tuning.over != made.selected || !singles_look ( sheet, *made.doc->in, browsing_root ( *made.at->game ), made.tuning.path ) )
		return false;

	const world::world& in = *made.doc->in;
	int32_t type = singles_type ( in.types, sheet.relative );
	const world::type_record& record = in.types.types [ type ];

	views_singles_head ( made, record );

	int32_t body = gui::scroller ( ui, "object fields", INSPECTOR_ROW_GAP, INSPECTOR_BODY_PADDING );
	const gui::node* last = gui::nodes_before ( ui, ui.nodes [ body ].id );
	float most = last && last->width > 0.0f ? last->width - made.look.space * 2.0f : INSPECTOR_NAME_WIDTH * 2.0f;

	gui::grow ( ui, body, 1.0f );
	ui.nodes [ body ].inset = made.look.space - INSPECTOR_BODY_PADDING;

	if ( !sheet.problem.empty ( ) )
		gui::label ( ui, gui::floating_wrap ( ui, sheet.problem, most ).get ( ), sheet.made ? gui::tone::TEXT_DIM : gui::tone::DANGER );

	sheet.drawing = true;
	sheet.type = record.name;

	for ( int32_t i = 0; sheet.made && i < record.fields.count ( ); i++ )
		views_singles_field ( made, in, type, record.fields [ i ], sheet.made->first, pending );

	if ( sheet.made && record.fields.empty ( ) )
		gui::label ( ui, "This struct has no fields", gui::tone::TEXT_DIM );

	gui::end ( ui );
	sheet.drawing = false;

	if ( !pending.empty ( ) )
		shell_act ( made, pending.get ( ) );

	return true;

}

void workshop::views_singles_head ( shell& made, const world::type_record& record ) {

	gui::context& ui = made.ui;
	int32_t head = gui::column ( ui, "object head", INSPECTOR_ROW_GAP, made.look.space_small );

	ui.nodes [ head ].inset = made.look.space_small;

	int32_t line = gui::row ( ui, "object name", made.look.space_small );
	int32_t named = gui::label ( ui, stock::path_stem ( made.single.path ).get ( ) );

	gui::align ( ui, line, gui::node_align::CENTER );
	gui::with_icon ( ui, named, gui::glyph::TEXT_FILE, gui::tone::TEXT_DIM );
	gui::grow ( ui, named, 1.0f );
	gui::keep_start ( ui, named );
	gui::tip ( ui, named, made.single.relative.get ( ) );
	ui.nodes [ named ].want_height = made.look.control_height;

	if ( shell_icon_tool ( made, "Edit as text", "code_edit", gui::glyph::CODE, gui::tone::NONE ) )
		shell_act ( made, action_line ( "code_edit" ).text ( "file", made.single.path ) );

	if ( shell_icon_tool ( made, "Back to the selection", "", gui::glyph::CLOSE, gui::tone::NONE ) )
		made.tuning.path = stock::text ( );

	gui::end ( ui );

	int32_t kind = gui::label_name ( ui, naming_label ( record.name.get ( ) ).get ( ), gui::tone::TEXT_DIM );

	gui::keep_start ( ui, kind );
	gui::tip ( ui, kind, record.name.get ( ) );
	ui.nodes [ kind ].inset = made.look.space_small;
	gui::end ( ui );

}

void workshop::views_singles_field ( shell& made, const world::world& in, int32_t type, const world::field_record& field, const uint8_t* cell, stock::text& pending ) {

	gui::context& ui = made.ui;
	inspector_value value;

	if ( !views_field_wanted ( in.types.types [ type ], field, cell ) || world::field_lists ( field ) )
		return;

	if ( views_field_slotted ( field ) ) {

		for ( int32_t i = 0; i < field.count; i++ )
			views_singles_field ( made, in, type, world::types_part ( in.types, field, i ), cell, pending );

		return;

	}

	int32_t row = gui::row ( ui, field.name.get ( ), made.look.space );
	int32_t name = gui::label ( ui, views_field_label ( field ).get ( ), gui::tone::TEXT_DIM );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, name, INSPECTOR_NAME_WIDTH, 0.0f );
	gui::keep_start ( ui, name );
	gui::tip ( ui, name, field.tip.get ( ) );
	ui.nodes [ name ].inset = made.look.space_small;

	if ( singles_gives ( made.single.file, field.name ) ) {

		ui.nodes [ name ].want_width = INSPECTOR_NAME_WIDTH - SHELL_TOOL_SIDE - made.look.space;
		ui.nodes [ name ].ink = gui::tone::TEXT;

		if ( shell_icon_tool ( made, "Changed from the code's value; reset", "object_reset", gui::glyph::UNDO, gui::tone::MARK ) )
			pending = action_line ( "object_reset" ).text ( "path", made.single.relative ).text ( "field", field.name ).take ( );

	}

	if ( field.kind == world::field_kind::LABEL ) {

		gui::size ( ui, row, 0.0f, made.look.control_height );
		views_singles_label ( made, field, cell, field.name, pending );
		gui::end ( ui );

		return;

	}

	views_inspector_read ( made, in, type, field, cell, value );

	if ( value.style != INSPECTOR_GRADIENT && value.style != INSPECTOR_CURVE )
		gui::size ( ui, row, 0.0f, made.look.control_height );

	views_inspector_edit ( made, in, field, cell, value, pending );
	gui::end ( ui );

	if ( value.style == INSPECTOR_NUMBERS && field.color && value.parts.count ( ) == 4 && made.picking.open && made.picking.key == views_inspector_picking ( made, value.key.get ( ) ) )
		views_inspector_picker ( made, value.key.get ( ), value.parts, pending );

	if ( value.style == INSPECTOR_MASK )
		views_mask_boxes ( made, in, field, value, pending );

	if ( value.style == INSPECTOR_GRADIENT )
		views_inspector_ramp ( made, value.key.get ( ), cell + field.offset, true, pending );

	if ( value.style == INSPECTOR_CURVE )
		views_inspector_curve ( made, value.key.get ( ), cell + field.offset, true, pending );

	if ( !value.typed.empty ( ) )
		pending = value.typed;

}

void workshop::views_singles_label ( shell& made, const world::field_record& field, const uint8_t* cell, const stock::text& key, stock::text& pending ) {

	gui::context& ui = made.ui;
	const char* words = nullptr;
	stock::text typed;
	int32_t place = ui.nodes.count ( );

	stock::bytes_copy ( &words, cell + field.offset, 8 );

	stock::text shown ( words ? words : "" );
	bool kept = gui::field_kept ( gui::text_field ( ui, key.get ( ), shown.get ( ), typed ) );

	if ( kept && !( typed == shown ) )
		pending = action_line ( "object_set" ).text ( "path", made.single.relative ).text ( "field", key ).text ( "values", typed ).take ( );

	gui::grow ( ui, place, 1.0f );

}