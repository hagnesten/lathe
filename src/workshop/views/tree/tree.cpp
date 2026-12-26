#include "workshop/views/tree/tree.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/browsing/browsing.h"
#include "workshop/naming/naming.h"
#include "workshop/views/picker/picker.h"
#include "workshop/views/space/space.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/number/number.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/slider/slider.h"
#include "gui/widgets/viewport/viewport.h"
#include "os/time/clock/clock.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit const workshop::tree_group workshop::tree_groups [ TREE_VIEW_GROUPS ] = {
	{ "Growth", 0, 3 },
	{ "Trunk", 3, 4, 0 },
	{ "Branches", 7, 2, 1 },
	{ "Twigs", 0, 0, 2 },
	{ "Leaves", 9, 21 },
	{ "Bark", 30, 7 }
};

void workshop::views_tree ( shell& made ) {

	gui::context& ui = made.ui;
	planting_sheet& sheet = made.planting;
	int32_t box = gui::panel ( ui, "tree", gui::tone::PANEL, made.look.space, made.look.space );
	const gui::node* whole = gui::nodes_before ( ui, ui.nodes [ box ].id );
	float width = whole ? whole->width : TREE_VIEW_BESIDE;
	float height = whole ? whole->height : TREE_VIEW_PREVIEW * 2.0f;
	bool open = made.at && made.at->game && !made.at->game->folder.empty ( );
	stock::text wanted;

	gui::grow ( ui, box, 1.0f );
	planting_look ( sheet, open ? made.at->game : nullptr );

	if ( open )
		views_tree_bar ( made, wanted );

	if ( !open || sheet.path.empty ( ) || !sheet.problem.empty ( ) ) {

		views_tree_missing ( made );

	} else if ( width >= TREE_VIEW_BESIDE ) {

		gui::grow ( ui, gui::row ( ui, "tree both", made.look.space ), 1.0f );
		gui::grow ( ui, gui::column ( ui, "tree seen", made.look.space ), 1.0f );
		views_tree_preview ( made, 0.0f, wanted );
		gui::end ( ui );

		int32_t side = gui::column ( ui, "tree recipe" );

		ui.nodes [ side ].want_width = TREE_VIEW_RECIPE;
		views_tree_recipe ( made, wanted );
		gui::end ( ui );
		gui::end ( ui );

	} else {

		views_tree_preview ( made, stock::clamp ( stock::floor ( height * 0.42f ), TREE_VIEW_PREVIEW_LEAST, TREE_VIEW_PREVIEW ), wanted );
		views_tree_recipe ( made, wanted );

	}

	gui::end ( ui );

	if ( sheet.dragged >= 0 && !ui.pointer.down ) {

		wanted = action_line ( "tree_set" ).text ( "path", sheet.path ).text ( "field", models::trees_field_name ( sheet.dragged ) ).text ( "value", models::trees_field_value ( sheet.laid, sheet.dragged ) ).take ( );
		sheet.dragged = -1;

	}

	if ( !wanted.empty ( ) )
		shell_act ( made, wanted.get ( ) );

}

void workshop::views_tree_missing ( shell& made ) {

	const planting_sheet& sheet = made.planting;
	bool open = made.at && made.at->game && !made.at->game->folder.empty ( );
	const char* words = !open ? "Open a project to make trees for its scenes" : sheet.path.empty ( ) ? "A tree is grown from a recipe. Pick a kind above to start one, then change it with the sliders; every variant of it is another tree." : sheet.problem.get ( );

	made.ui.nodes [ gui::label ( made.ui, words, open && !sheet.path.empty ( ) ? gui::tone::DANGER : gui::tone::TEXT_DIM ) ].wraps = true;

}

void workshop::views_tree_bar ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::text typed;

	views_tree_named ( made, "tree path", "Tree", "The .tree file shown here" );

	int32_t field = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "path", made.planting.path.get ( ), typed ) ) )
		made.planting.path = typed;

	gui::field_hint ( ui, field, "A .tree file" );
	gui::grow ( ui, field, 1.0f );
	views_tree_browse ( made, "path" );
	views_tree_kinds ( made, wanted );
	gui::end ( ui );

}

void workshop::views_tree_kinds ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > kinds;
	int32_t picked = -1;
	int32_t at = ui.nodes.count ( );

	for ( const models::tree_grower& one : models::tree_growers )
		kinds.push ( naming_label ( one.name ) );

	if ( gui::choice ( ui, "new tree", "New tree", kinds, picked ) && picked >= 0 ) {

		stock::text kind ( models::tree_growers [ picked ].name );

		wanted = action_line ( "tree_new" ).text ( "path", planting_free ( *made.at->game, stock::writer ( ).add ( "trees/" ).add ( kind ).take ( ) ) ).text ( "kind", kind ).take ( );

	}

	ui.nodes [ at ].want_width = TREE_VIEW_NAME;
	gui::tip ( ui, at, "Writes a new recipe in the game's trees folder" );

}

void workshop::views_tree_preview ( shell& made, float height, stock::text& wanted ) {

	gui::context& ui = made.ui;
	int32_t at = gui::viewport ( ui, "tree preview", views_tree_draw, &made );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ at ].id );

	if ( height > 0.0f ) {

		ui.nodes [ at ].grow = 0.0f;
		ui.nodes [ at ].want_height = height;

	}

	if ( before )
		views_tree_drag ( made, *before );

	views_tree_tools ( made, before ? before->width : TREE_VIEW_ONE_ROW, wanted );

}

void workshop::views_tree_tools ( shell& made, float width, stock::text& wanted ) {

	gui::context& ui = made.ui;
	planting_sheet& sheet = made.planting;
	const char* levels [ TREE_LEVELS ] = { "Full", "1", "2", "3" };
	bool wide = width >= TREE_VIEW_LABELS;
	int32_t row = gui::row ( ui, "tree tools", made.look.space_small );
	double picked = 0.0;

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );

	if ( wide )
		gui::label ( ui, "Variant", gui::tone::TEXT_DIM );

	int32_t at = ui.nodes.count ( );
	int32_t done = gui::number ( ui, "variant", stock::writer ( ).number ( sheet.asked.variant ).take ( ).get ( ), sheet.asked.variant, 1.0, picked );

	ui.nodes [ at ].want_width = TREE_VIEW_NUMBER;
	gui::tip ( ui, at, "Every number grows another tree from this recipe; 0 is the recipe as it is written" );

	if ( done == NUMBER_DRAGGING || done == NUMBER_DONE )
		sheet.asked.variant = static_cast < int32_t > ( stock::clamp ( stock::round ( picked ), 0.0, static_cast < double > ( TREE_VARIANTS_MOST ) ) );

	at = ui.nodes.count ( );

	if ( views_space_tool_button ( made, "Five variants", "", gui::glyph::LAYERS, sheet.row ) )
		sheet.row = !sheet.row;

	gui::tip ( ui, at, "Show this variant and the next four side by side" );
	views_tree_growth ( made );
	gui::size ( ui, gui::space ( ui, "tree rule", 0.0f ), made.look.space, 0.0f );

	if ( wide )
		gui::label ( ui, "Detail", gui::tone::TEXT_DIM );

	for ( int32_t i = 0; i < TREE_LEVELS; i++ ) {

		at = ui.nodes.count ( );

		if ( views_space_mode_button ( made, levels [ i ], sheet.asked.level == i ) )
			sheet.asked.level = i;

		gui::tip ( ui, at, i == 0 ? "The tree as it is seen up close" : "The same tree with fewer triangles, for farther away" );

	}

	if ( width >= TREE_VIEW_ONE_ROW ) {

		gui::size ( ui, gui::space ( ui, "place rule", 0.0f ), made.look.space, 0.0f );

	} else {

		gui::end ( ui );
		gui::align ( ui, gui::row ( ui, "tree places", made.look.space_small ), gui::node_align::CENTER );

	}

	views_tree_places ( made, wanted );
	gui::end ( ui );

}

void workshop::views_tree_growth ( shell& made ) {

	gui::context& ui = made.ui;
	planting_sheet& sheet = made.planting;
	int32_t at = ui.nodes.count ( );

	if ( views_space_tool_button ( made, "Grow", "", sheet.growing ? gui::glyph::STOP : gui::glyph::PLAY, sheet.growing != 0 ) )
		sheet.growing = sheet.growing ? 0 : os::clock_now ( );

	gui::tip ( ui, at, sheet.growing ? "Stop the growth" : "Play the growth of this tree from a seedling" );

}

void workshop::views_tree_places ( shell& made, stock::text& wanted ) {

	planting_sheet& sheet = made.planting;
	bool stopped = !made.play.playing;

	if ( stopped && shell_button ( made, "Place", "tree_place" ) )
		wanted = action_line ( "tree_place" ).text ( "path", sheet.path ).number ( "variant", sheet.asked.variant ).take ( );

	if ( stopped && shell_button ( made, "Place 20", "tree_place" ) )
		wanted = action_line ( "tree_place" ).text ( "path", sheet.path ).number ( "variant", sheet.asked.variant ).number ( "count", 20 ).take ( );

	if ( stopped && made.selected && shell_button ( made, "Use on selected", "tree_use" ) )
		wanted = action_line ( "tree_use" ).entity ( "id", made.selected ).text ( "path", sheet.path ).number ( "variant", sheet.asked.variant ).take ( );

}

void workshop::views_tree_recipe ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;

	gui::grow ( ui, gui::scroller ( ui, "tree rows", made.look.space_small ), 1.0f );

	for ( int32_t g = 0; g < TREE_VIEW_GROUPS; g++ ) {

		const tree_group& group = tree_groups [ g ];

		views_tree_header ( made, g );

		if ( made.planting.folded & 1u << g )
			continue;

		for ( int32_t i = 0; i < group.count; i++ )
			views_tree_row ( made, group.first + i, wanted );

		for ( int32_t i = 0; i < TREE_LIMB_FIELDS && group.limb >= 0; i++ )
			views_tree_row ( made, TREE_FIELDS + group.limb * TREE_LIMB_FIELDS + i, wanted );

	}

	gui::end ( ui );

}

void workshop::views_tree_header ( shell& made, int32_t group ) {

	gui::context& ui = made.ui;
	planting_sheet& sheet = made.planting;
	bool folded = ( sheet.folded & 1u << group ) != 0;
	int32_t header = gui::row ( ui, tree_groups [ group ].title, made.look.space_small );

	ui.nodes [ header ].fill = gui::tone::RAISED;
	ui.nodes [ header ].inset = made.look.space;
	gui::size ( ui, header, 0.0f, TREE_VIEW_HEADER );
	gui::align ( ui, header, gui::node_align::CENTER );
	gui::with_icon ( ui, gui::label ( ui, tree_groups [ group ].title ), folded ? gui::glyph::RIGHT : gui::glyph::DOWN );
	gui::end ( ui );

	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ header ].id );

	if ( before && ui.nodes [ header ].hovered && ui.pointer.down && !ui.was_down )
		sheet.folded ^= 1u << group;

}

void workshop::views_tree_row ( shell& made, int32_t at, stock::text& wanted ) {

	models::tree_field field = models::trees_field ( at );

	if ( !field.row )
		return;

	views_tree_named ( made, models::trees_field_name ( at ).get ( ), views_tree_label ( at ).get ( ), field.row->tip );

	if ( field.row->kind == models::tree_kind::CHOICE )
		views_tree_choice ( made, at, wanted );
	else if ( field.row->kind == models::tree_kind::PICTURE )
		views_tree_picture ( made, at, wanted );
	else if ( field.row->kind == models::tree_kind::COLOR )
		views_tree_color ( made, at, wanted );
	else
		views_tree_number ( made, at, wanted );

	gui::end ( made.ui );

	stock::text line = views_tree_line ( made, at );

	if ( field.row->kind != models::tree_kind::COLOR || !made.picking.open || !( made.picking.key == line ) )
		return;

	float* values = reinterpret_cast < float* > ( reinterpret_cast < uint8_t* > ( &made.planting.laid ) + field.offset );
	double rgba [ 4 ] = { values [ 0 ], values [ 1 ], values [ 2 ], 1.0 };
	int32_t done = views_picker ( made, rgba );

	if ( done == PICKER_NONE )
		return;

	for ( int32_t i = 0; i < 3; i++ )
		values [ i ] = static_cast < float > ( stock::round ( stock::clamp ( rgba [ i ], 0.0, 1.0 ) * 1000.0 ) / 1000.0 );

	if ( done == PICKER_DONE )
		wanted = stock::writer ( ).add ( line ).add ( actions_quoted ( models::trees_field_value ( made.planting.laid, at ) ) ).take ( );

}

void workshop::views_tree_number ( shell& made, int32_t at, stock::text& wanted ) {

	gui::context& ui = made.ui;
	planting_sheet& sheet = made.planting;
	models::tree_field field = models::trees_field ( at );
	const models::tree_row& row = *field.row;
	uint8_t* into = reinterpret_cast < uint8_t* > ( &sheet.laid ) + field.offset;
	bool whole = row.kind == models::tree_kind::WHOLE;
	double value = whole ? static_cast < double > ( *reinterpret_cast < int32_t* > ( into ) ) : static_cast < double > ( *reinterpret_cast < float* > ( into ) );
	double fine = whole ? 1.0 : row.most - row.least >= 90.0f ? 10.0 : 1000.0;
	double out = value;
	int32_t slid = ui.nodes.count ( );

	if ( gui::slider ( ui, "slide", views_tree_spot ( row, value ), 0.0, 1.0, out ) ) {

		out = stock::round ( views_tree_value ( row, out ) * fine ) / fine;
		sheet.dragged = at;

	} else {

		out = value;

	}

	gui::grow ( ui, slid, 1.0f );
	ui.nodes [ slid ].want_width = 1.0f;

	int32_t typed = ui.nodes.count ( );
	double given = 0.0;
	int32_t done = gui::number ( ui, "value", whole ? stock::writer ( ).number ( static_cast < int64_t > ( value ) ).take ( ).get ( ) : stock::writer ( ).real ( static_cast < float > ( value ) ).take ( ).get ( ), value, 1.0 / fine, given );

	ui.nodes [ typed ].want_width = TREE_VIEW_NUMBER;

	if ( ui.nodes [ typed ].hovered && !ui.nodes [ typed ].focused )
		made.cursor = SHELL_CURSOR_ACROSS;

	if ( done == NUMBER_DRAGGING || done == NUMBER_DONE )
		out = stock::round ( given * stock::max ( fine, whole ? 1.0 : 1000.0 ) ) / stock::max ( fine, whole ? 1.0 : 1000.0 );

	if ( out != value ) {

		float kept = stock::clamp ( static_cast < float > ( out ), row.least, row.most );
		int32_t counted = static_cast < int32_t > ( stock::round ( kept ) );

		stock::bytes_copy ( into, whole ? static_cast < const void* > ( &counted ) : &kept, 4 );

	}

	if ( done == NUMBER_DONE )
		wanted = stock::writer ( ).add ( views_tree_line ( made, at ) ).add ( actions_quoted ( models::trees_field_value ( sheet.laid, at ) ) ).take ( );

}

void workshop::views_tree_color ( shell& made, int32_t at, stock::text& wanted ) {

	gui::context& ui = made.ui;
	planting_sheet& sheet = made.planting;
	float* values = reinterpret_cast < float* > ( reinterpret_cast < uint8_t* > ( &sheet.laid ) + models::trees_field ( at ).offset );
	stock::text line = views_tree_line ( made, at );
	const float shown [ 4 ] = { values [ 0 ], values [ 1 ], values [ 2 ], 1.0f };
	int32_t swatch = gui::swatch ( ui, "swatch", shown, CHECK_SIZE + 4.0f );

	if ( ui.pointer.down && !ui.was_down && ui.nodes [ swatch ].hovered ) {

		bool same = made.picking.open && made.picking.key == line;

		made.picking = color_picking ( );
		made.picking.open = !same;
		made.picking.key = line;

	}

	for ( int32_t i = 0; i < 3; i++ ) {

		double out = 0.0;
		int32_t node = ui.nodes.count ( );
		int32_t done = gui::number ( ui, "value", stock::writer ( ).real ( values [ i ] ).take ( ).get ( ), static_cast < double > ( values [ i ] ), 0.01, out, i );

		gui::grow ( ui, node, 1.0f );
		ui.nodes [ node ].want_width = 1.0f;

		if ( ui.nodes [ node ].hovered && !ui.nodes [ node ].focused )
			made.cursor = SHELL_CURSOR_ACROSS;

		if ( done != NUMBER_DRAGGING && done != NUMBER_DONE )
			continue;

		values [ i ] = stock::clamp ( static_cast < float > ( stock::round ( out * 1000.0 ) / 1000.0 ), 0.0f, 1.0f );

		if ( done == NUMBER_DONE )
			wanted = stock::writer ( ).add ( line ).add ( actions_quoted ( models::trees_field_value ( sheet.laid, at ) ) ).take ( );

	}

}

void workshop::views_tree_choice ( shell& made, int32_t at, stock::text& wanted ) {

	gui::context& ui = made.ui;
	models::tree_field field = models::trees_field ( at );
	int32_t now = *reinterpret_cast < const int32_t* > ( reinterpret_cast < const uint8_t* > ( &made.planting.laid ) + field.offset );
	stock::list < stock::text > choices;
	int32_t picked = -1;
	int32_t node = ui.nodes.count ( );

	for ( int32_t i = 0; i < models::trees_choices ( *field.row ); i++ )
		choices.push ( naming_label ( field.row->choices [ i ] ) );

	if ( gui::choice ( ui, "choice", choices [ now ].get ( ), choices, picked ) && picked >= 0 && picked != now )
		wanted = stock::writer ( ).add ( views_tree_line ( made, at ) ).add ( field.row->choices [ picked ] ).take ( );

	gui::grow ( ui, node, 1.0f );
	ui.nodes [ node ].want_width = 1.0f;

}

void workshop::views_tree_picture ( shell& made, int32_t at, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::text shown = models::trees_field_value ( made.planting.laid, at );
	stock::text typed;
	int32_t node = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "picture", shown.get ( ), typed ) ) && !( typed == shown ) )
		wanted = stock::writer ( ).add ( views_tree_line ( made, at ) ).add ( actions_quoted ( typed ) ).take ( );

	gui::field_hint ( ui, node, "Painted" );
	gui::grow ( ui, node, 1.0f );
	views_tree_browse ( made, models::trees_field_name ( at ).get ( ) );

}

void workshop::views_tree_named ( shell& made, const char* key, const char* words, const char* tip ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, key, made.look.space_small );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );

	int32_t name = gui::label ( ui, words, gui::tone::TEXT );

	ui.nodes [ name ].want_width = TREE_VIEW_NAME;
	ui.nodes [ name ].cut_end = true;
	gui::tip ( ui, name, tip );

}

bool workshop::views_tree_browse ( shell& made, const char* field ) {

	int32_t at = made.ui.nodes.count ( );
	bool clicked = shell_icon_tool ( made, "Browse", "", gui::glyph::FOLDER, gui::tone::NONE );

	gui::size ( made.ui, at, made.look.control_height, made.look.control_height );
	gui::tip ( made.ui, at, "Pick it with the system's file dialog" );

	if ( clicked )
		made.planting.browse = stock::text ( field );

	return clicked;

}

stock::text workshop::views_tree_line ( const shell& made, int32_t at ) {

	return stock::writer ( ).add ( action_line ( "tree_set" ).text ( "path", made.planting.path ).text ( "field", models::trees_field_name ( at ) ).take ( ) ).add ( " value=" ).take ( );

}

stock::text workshop::views_tree_label ( int32_t at ) {

	stock::text name = models::trees_field_name ( at );
	const char* heads [ 5 ] = { "trunk_", "branch_", "twig_", "leaf_", "bark_" };

	for ( const char* head : heads )
		if ( name.starts ( head ) )
			return naming_label ( name.part ( stock::length ( head ), name.size ( ) - stock::length ( head ) ).get ( ) );

	return naming_label ( name == "bark" ? "pattern" : name.get ( ) );

}

bool workshop::views_tree_curved ( const models::tree_row& row ) {

	return row.kind == models::tree_kind::METERS || row.kind == models::tree_kind::WHOLE;

}

double workshop::views_tree_spot ( const models::tree_row& row, double value ) {

	double share = stock::clamp ( ( value - row.least ) / ( row.most - row.least ), 0.0, 1.0 );

	return views_tree_curved ( row ) ? stock::pow ( share, 1.0 / 3.0 ) : share;

}

double workshop::views_tree_value ( const models::tree_row& row, double spot ) {

	return row.least + ( row.most - row.least ) * ( views_tree_curved ( row ) ? spot * spot * spot : spot );

}

void workshop::views_tree_drag ( shell& made, const gui::node& box ) {

	const gui::pointer_state& pointer = made.ui.pointer;
	planting_sheet& sheet = made.planting;
	bool inside = pointer.x >= box.x && pointer.y >= box.y && pointer.x < box.x + box.width && pointer.y < box.y + box.height;

	if ( pointer.down && !made.ui.was_down && inside )
		sheet.turning = true;

	if ( !pointer.down )
		sheet.turning = false;

	if ( sheet.turning ) {

		sheet.yaw += ( pointer.x - sheet.grip_x ) * TREE_VIEW_TURN;
		sheet.pitch = stock::clamp ( sheet.pitch + ( pointer.y - sheet.grip_y ) * TREE_VIEW_TURN, 0.0f, TREE_VIEW_PITCH_MOST );

	}

	if ( inside && pointer.wheel != 0.0f && !made.ui.wheel_used ) {

		sheet.away = stock::clamp ( sheet.away * stock::pow ( TREE_VIEW_ZOOM, -pointer.wheel ), TREE_VIEW_NEAREST, TREE_VIEW_FARTHEST );
		made.ui.wheel_used = true;

	}

	sheet.grip_x = pointer.x;
	sheet.grip_y = pointer.y;

}

float workshop::views_tree_age ( const planting_sheet& sheet ) {

	if ( !sheet.growing )
		return sheet.laid.age;

	float part = static_cast < float > ( os::clock_now ( ) - sheet.growing ) / 1000000000.0f / PLANTING_GROWS;

	return stock::clamp ( stock::floor ( part * PLANTING_STAGES + 1.0f ) / PLANTING_STAGES, 0.0f, 1.0f );

}

void workshop::views_tree_light ( const shell& made, graphics::scene_view& view, float reach ) {

	const float bright = made.dark ? 1.0f : 2.0f;
	const float top [ 3 ] = { 0.1f, 0.13f, 0.18f };
	const float middle [ 3 ] = { 0.34f, 0.36f, 0.38f };
	const float below [ 3 ] = { 0.08f, 0.08f, 0.07f };

	for ( int32_t i = 0; i < 3; i++ ) {

		view.light.sky_top [ i ] = top [ i ] * bright;
		view.light.sky_horizon [ i ] = middle [ i ] * bright;
		view.light.sky_ground [ i ] = below [ i ] * bright;

	}

	view.light.time = static_cast < float > ( os::clock_now ( ) / 1000000 % TREE_VIEW_LOOP ) * 0.001f;
	view.light.sky = true;
	view.light.sky_light = 1.0f;
	view.light.sun_shadows = true;
	view.light.rings = 2;
	view.light.shadow_reach = reach;

}

void workshop::views_tree_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	planting_sheet& sheet = made.planting;
	graphics::scene_view& view = sheet.view;
	float age = views_tree_age ( sheet );
	int32_t trees = sheet.row ? TREE_VIEW_ROW : 1;

	if ( width < 1.0f || height < 1.0f )
		return;

	if ( sheet.growing && age >= 1.0f )
		sheet.growing = 0;

	graphics::canvas_scene_clear ( view );

	float top = stock::max ( sheet.top, 0.1f );
	float reach = stock::max ( sheet.reach, 0.1f );
	float apart = reach * 1.05f;
	float across = reach + apart * static_cast < float > ( trees - 1 );
	float tangent = stock::tan ( TREE_VIEW_FIELD * 0.5f );
	float far = stock::max ( top * 0.56f / tangent, across * 0.54f / ( tangent * width / height ) ) + reach * 0.5f;
	float away = far * sheet.away;
	const stock::vector3 middle = { 0.0f, top * 0.5f, 0.0f };
	const stock::vector3 eye = middle + stock::vector3 { 0.0f, stock::sin ( sheet.pitch ), stock::cos ( sheet.pitch ) } * away;
	stock::matrix4 both = stock::perspective ( TREE_VIEW_FIELD, width / height, away * 0.02f, away * 12.0f ) * stock::look_at ( eye, middle, { 0.0f, 1.0f, 0.0f } );
	stock::matrix4 ground = stock::scaling ( { far * 8.0f, 1.0f, far * 8.0f } );
	stock::matrix4 person = stock::translation ( { across * 0.5f + 0.4f, TREE_VIEW_PERSON * 0.5f, 0.0f } ) * stock::scaling ( { 0.42f, TREE_VIEW_PERSON, 0.42f } );
	graphics::mesh_item floor;
	graphics::mesh_item post;

	stock::bytes_copy ( view.view_projection, &both, 64 );
	stock::bytes_copy ( view.eye, &eye, 12 );
	views_tree_light ( made, view, away * 2.0f );
	stock::bytes_copy ( floor.model, &ground, 64 );
	stock::bytes_copy ( post.model, &person, 64 );
	floor.shape = graphics::solid::PLANE;
	floor.rough = 1.0f;
	post.shape = graphics::solid::CAPSULE;
	post.rough = 0.8f;

	for ( int32_t i = 0; i < 3; i++ ) {

		floor.color [ i ] = made.dark ? 0.14f : 0.42f;
		post.color [ i ] = made.dark ? 0.5f : 0.3f;

	}

	view.items.push ( floor );
	view.items.push ( post );

	for ( int32_t i = 0; i < trees; i++ ) {

		graphics::mesh_item item;
		stock::matrix4 place = stock::translation ( { apart * ( static_cast < float > ( i ) - static_cast < float > ( trees - 1 ) * 0.5f ), 0.0f, 0.0f } ) * stock::rotation_y ( sheet.yaw );

		stock::bytes_copy ( item.model, &place, 64 );
		item.file = stock::name ( planting_path ( sheet, sheet.asked.variant + i, age ) );
		item.passing = true;
		view.items.push ( item );

	}

	graphics::canvas_scene ( paint, view, x, y, width, height );

}