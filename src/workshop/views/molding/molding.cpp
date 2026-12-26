#include "workshop/views/molding/molding.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/views/parameters/parameters.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "workshop/views/weights/weights.h"
#include "workshop/molding/molding.h"
#include "workshop/journal/journal.h"
#include "workshop/naming/naming.h"
#include "animation/skins/skins.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/number/number.h"
#include "gui/input/input.h"
#include "gui/paint/paint.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

world::entity workshop::views_molding_sprite ( const shell& made, const world::world& in ) {

	if ( !made.doc || !made.selected || made.play.playing || made.scene.space )
		return world::entity ( );

	world::entity one = world::scenes_find ( in, made.selected );

	return one.valid ( ) && animation::molds_is ( in, one ) && animation::skins_is ( in, one ) && in.types.sprite_2d >= 0 && world::world_has ( in, one, in.types.sprite_2d ) ? one : world::entity ( );

}

void workshop::views_molding_draw ( shell& made, const world::world& in, graphics::canvas& paint, float x, float y, float width, float height ) {

	world::entity one = views_molding_sprite ( made, in );
	animation::skin_data skin;
	animation::skin_mesh mesh;
	animation::mold_data data;
	stock::text why;

	if ( !made.scene.molds.held || !one.valid ( ) || !animation::skins_read ( in, one, skin, why ) || !animation::molds_read ( in, one, data, why ) || !animation::skins_mesh ( in, one, mesh ) )
		return;

	int32_t which = animation::molds_find ( data, made.scene.molds.shape.get ( ) );
	float most = 0.0f;

	animation::molds_fit ( data, skin.columns, skin.rows );

	for ( int32_t i = 0; which >= 0 && i < data.shapes [ which ].moves.count ( ); i++ )
		most = stock::max ( most, stock::abs ( data.shapes [ which ].moves [ i ] ) );

	for ( int32_t i = 0; i * 2 + 1 < mesh.points.count ( ); i++ ) {

		float share = 0.0f;
		float color [ 4 ] = { };
		float sx = 0.0f;
		float sy = 0.0f;

		if ( most > 0.0f )
			share = stock::max ( stock::abs ( data.shapes [ which ].moves [ i * 2 ] ), stock::abs ( data.shapes [ which ].moves [ i * 2 + 1 ] ) ) / most;

		views_weights_color ( share, color );
		views_scene_to_screen ( made.scene.camera, x, y, width, height, mesh.points [ i * 2 ], mesh.points [ i * 2 + 1 ], sx, sy );
		graphics::canvas_circle ( paint, sx, sy, MOLDING_VIEW_DOT, color );

	}

	float px = made.ui.pointer.x;
	float py = made.ui.pointer.y;

	if ( px < x || py < y || px >= x + width || py >= y + height )
		return;

	graphics::shape ring = graphics::shape_circle ( px, py, made.scene.molds.radius * static_cast < float > ( made.scene.camera.scale ), gui::style_color ( made.look, gui::tone::MARK ) );

	ring.outline = 1.5f;
	graphics::canvas_shape ( paint, ring );

}

bool workshop::views_molding_input ( shell& made, float x, float y, float width, float height ) {

	gui::context& ui = made.ui;
	mold_brush& brush = made.scene.molds;

	if ( !made.doc || !made.doc->in || made.play.playing ) {

		brush.stroking = false;

		return false;

	}

	world::world& in = *made.doc->in;
	molding_touch touch;
	stock::text why;

	views_scene_to_world ( made.scene.camera, x, y, width, height, ui.pointer.x, ui.pointer.y, touch.x, touch.y );
	touch.shape = brush.shape;
	touch.mode = brush.mode;
	touch.radius = brush.radius;
	touch.strength = brush.strength;

	if ( brush.stroking ) {

		world::entity held = world::scenes_find ( in, brush.id );

		if ( !ui.pointer.down || !held.valid ( ) ) {

			views_molding_finish ( made, in );

			return true;

		}

		touch.across = touch.x - brush.last_x;
		touch.up = touch.y - brush.last_y;

		if ( touch.mode == BRUSHES_MOLD_PULL )
			touch.grab = &brush.grab;

		if ( touch.mode != BRUSHES_MOLD_PULL || touch.across != 0.0 || touch.up != 0.0 )
			molding_dab ( in, held, touch, why );

		brush.last_x = touch.x;
		brush.last_y = touch.y;

		return true;

	}

	world::entity one = views_molding_sprite ( made, in );
	bool started = ui.pointer.down && !ui.was_down;
	bool over = gui::input_hits ( ui.pointer, x, y, width, height ) && !gui::nodes_over_block ( ui );
	animation::skin_mesh mesh;

	if ( !brush.held || !one.valid ( ) || !started || !over )
		return false;

	if ( stock::abs ( animation::molds_weight ( in, one, brush.shape.get ( ) ) ) < MOLDS_FAINT ) {

		shell_say ( made, stock::writer ( ).add ( brush.shape.empty ( ) ? "the shape" : brush.shape.get ( ) ).add ( " weighs nothing here; set its weight, or take the brush up again" ).get ( ) );

		return true;

	}

	if ( !animation::skins_mesh ( in, one, mesh ) || !animation::molds_reach ( mesh.points, touch.x, touch.y, static_cast < double > ( brush.radius ), brush.grab ) )
		return true;

	brush.id = made.selected;
	brush.before = journal_capture ( in, one, in.types.morph_2d );
	brush.stroking = true;
	brush.last_x = touch.x;
	brush.last_y = touch.y;

	if ( brush.mode != BRUSHES_MOLD_PULL )
		molding_dab ( in, one, touch, why );

	return true;

}

void workshop::views_molding_finish ( shell& made, world::world& in ) {

	mold_brush& brush = made.scene.molds;
	world::entity held = world::scenes_find ( in, brush.id );

	brush.stroking = false;

	if ( !held.valid ( ) || journal_capture ( in, held, in.types.morph_2d ) == brush.before )
		return;

	journal_record ( *made.doc, brush.id, in.types.morph_2d, brush.before, "Pull shape" );
	shell_say ( made, stock::writer ( ).add ( "changed " ).add ( naming_title ( in, held ) ).add ( "'s " ).add ( brush.shape ).get ( ) );

}

void workshop::views_molding_tools ( shell& made ) {

	gui::context& ui = made.ui;
	const world::world* in = shell_world ( made );
	world::entity one = in ? views_molding_sprite ( made, *in ) : world::entity ( );
	animation::mold_data data;
	stock::text why;

	if ( !one.valid ( ) || !animation::molds_read ( *in, one, data, why ) || data.shapes.empty ( ) )
		return;

	int32_t room = gui::row ( ui, "molds rule", 0.0f );

	ui.nodes [ room ].padding = 3.0f;

	int32_t rule = gui::column ( ui, "line" );

	ui.nodes [ rule ].fill = gui::tone::BORDER;
	ui.nodes [ rule ].want_width = 1.0f;
	ui.nodes [ rule ].want_height = made.look.control_height - 14.0f;
	gui::end ( ui );
	gui::end ( ui );

	const char* titles [ MOLDING_MODES ] = { "Pull shape", "Smooth shape", "Reset shape" };
	const gui::glyph marks [ MOLDING_MODES ] = { gui::glyph::BRUSH, gui::glyph::BUCKET, gui::glyph::ERASER };

	for ( int32_t i = 0; i < MOLDING_MODES; i++ )
		if ( views_space_tool_button ( made, titles [ i ], "morph_brush", marks [ i ], made.scene.molds.held && made.scene.molds.mode == i ) )
			shell_act ( made, action_line ( "morph_brush" ).text ( "mode", molding_mode_name ( i ) ) );

	if ( !made.scene.molds.held )
		return;

	stock::list < stock::text > names;

	for ( const animation::mold_shape& shape : data.shapes )
		names.push ( shape.name );

	int32_t chosen = stock::max ( animation::molds_find ( data, made.scene.molds.shape.get ( ) ), 0 );

	if ( gui::choice ( ui, "molds shape", names [ chosen ].get ( ), names, chosen ) )
		shell_act ( made, action_line ( "morph_brush" ).text ( "mode", molding_mode_name ( made.scene.molds.mode ) ).text ( "name", names [ chosen ] ) );

	double reach = stock::round ( static_cast < double > ( made.scene.molds.radius ) * 1000.0 ) / 1000.0;
	double typed = reach;
	int32_t field = ui.nodes.count ( );
	int32_t done = gui::number ( ui, "molds reach", stock::writer ( ).real ( reach ).get ( ), reach, MOLDING_VIEW_STEP, typed );

	gui::size ( ui, field, MOLDING_VIEW_NUMBER, made.look.control_height );
	gui::tip ( ui, field, "How far the brush reaches, in units" );

	if ( ui.nodes [ field ].hovered && !ui.nodes [ field ].focused )
		made.cursor = SHELL_CURSOR_ACROSS;

	if ( done == NUMBER_DRAGGING || done == NUMBER_DONE )
		made.scene.molds.radius = stock::clamp ( static_cast < float > ( typed ), MOLDING_REACH_LEAST, MOLDING_REACH_MOST );

}

void workshop::views_molding_rows ( shell& made, const world::world& in, world::entity one, inspector_keying& keying, stock::text& pending ) {

	gui::context& ui = made.ui;
	bool many = made.chosen.count ( ) > 1;
	animation::mold_data data;
	stock::text why;
	lathe::morph_2d kept;

	if ( !world::cells_read ( in, one, in.types.morph_2d, kept ) )
		return;

	bool fine = animation::molds_read ( in, one, data, why );
	int32_t row = gui::row ( ui, "shapes", made.look.space );
	int32_t title = gui::label ( ui, many ? "Select one sprite to see its shapes" : fine ? "Shapes" : why.get ( ), fine ? gui::tone::TEXT_DIM : gui::tone::DANGER );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );
	gui::grow ( ui, title, 1.0f );
	gui::keep_start ( ui, title );
	ui.nodes [ title ].inset = PAINT_ARROW + made.look.space_small;

	if ( fine && !many && !made.play.playing && shell_icon_tool ( made, "Add a shape", "morph_add", gui::glyph::ADD, gui::tone::NONE ) )
		pending = action_line ( "morph_add" ).entity ( "id", made.selected ).take ( );

	gui::end ( ui );

	if ( many || !fine )
		return;

	for ( int32_t s = 0; s < data.shapes.count ( ); s++ ) {

		value_row shown;
		bool held = made.scene.molds.held && made.scene.molds.shape == data.shapes [ s ].name;

		shown.name = data.shapes [ s ].name;
		shown.value = kept.get ( shown.name.get ( ) );
		shown.own = shown.value != 0.0f;
		shown.index = s;
		shown.action = "morph_set";
		shown.reset = "Back to 0";

		if ( !made.play.playing ) {

			shown.brush = action_line ( "morph_brush" ).text ( "mode", molding_mode_name ( made.scene.molds.mode ) ).text ( "name", shown.name ).take ( );
			shown.brushing = held;
			shown.drop = action_line ( "morph_drop" ).entity ( "id", made.selected ).text ( "name", shown.name ).take ( );

		}

		if ( keying.shown ) {

			stock::list < stock::text > parts;

			shown.field = stock::writer ( ).add ( "morph_2d." ).add ( shown.name ).take ( );
			parts.push ( shown.field );
			shown.keyed = views_inspector_keyed ( made, in, one, keying, parts );

		}

		views_parameters_row ( made, shown, pending );

	}

}