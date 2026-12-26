#include "workshop/views/contour/contour.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/views/inspector/inspector.h"
#include "workshop/views/scene/scene.h"
#include "workshop/contouring/contouring.h"
#include "workshop/journal/journal.h"
#include "workshop/naming/naming.h"
#include "play/attaching/attaching.h"
#include "play/drawing/drawing.h"
#include "play/outlining/outlining.h"
#include "gui/paint/paint.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/number/number.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"

void workshop::views_contour_rows ( shell& made, const world::world& in, world::entity one, stock::text& pending ) {

	gui::context& ui = made.ui;
	lathe::outline_2d outline;
	stock::list < stock::vector2 > used;
	bool closed = true;

	if ( !contouring_read ( in, one, outline ) )
		return;

	int32_t row = gui::row ( ui, "points", made.look.space );

	gui::align ( ui, row, gui::node_align::CENTER );

	int32_t title = gui::label ( ui, "Points", gui::tone::TEXT_DIM );

	gui::size ( ui, title, INSPECTOR_NAME_WIDTH, 0.0f );
	ui.nodes [ title ].inset = PAINT_ARROW + made.look.space_small;

	if ( made.chosen.count ( ) > 1 ) {

		gui::grow ( ui, gui::label ( ui, "Select one outline to see them", gui::tone::TEXT_DIM ), 1.0f );
		gui::end ( ui );

		return;

	}

	gui::grow ( ui, gui::label ( ui, stock::writer ( ).natural ( outline.count ).add ( " of " ).number ( LATHE_OUTLINE_POINTS ).get ( ), gui::tone::TEXT_DIM ), 1.0f );

	if ( !made.play.playing && outline.count < LATHE_OUTLINE_POINTS && shell_icon_tool ( made, "Add a point after the last", "outline_point", gui::glyph::ADD, gui::tone::NONE ) )
		pending = stock::text ( stock::writer ( ).add ( "outline_point edit=insert id=@" ).natural ( made.selected ).get ( ) );

	gui::end ( ui );

	const uint8_t* rigid = play::attaching_rigid ( in, one, true );
	uint32_t kind = lathe::BODY_STATIC;
	const char* wrong = nullptr;

	if ( rigid )
		stock::bytes_copy ( &kind, rigid, 4 );

	if ( !views_contour_used ( in, one ) )
		wrong = "Not used: the collider's shape is not outline, and no ribbon_2d draws it";
	else if ( !play::outlining_points ( in, one, { 1.0f, 1.0f, 1.0f }, used, closed ) )
		wrong = "Its sides cross or enclose nothing";
	else if ( !closed && kind == lathe::BODY_DYNAMIC )
		wrong = "An open outline needs a still body";

	if ( wrong )
		ui.nodes [ gui::label ( ui, wrong, gui::tone::DANGER ) ].inset = PAINT_ARROW + made.look.space_small;

	for ( int32_t i = 0; i < static_cast < int32_t > ( outline.count ); i++ )
		views_contour_row ( made, outline, i, pending );

}

void workshop::views_contour_row ( shell& made, const lathe::outline_2d& outline, int32_t index, stock::text& pending ) {

	gui::context& ui = made.ui;
	const char* names [ 2 ] = { "x", "y" };
	const float values [ 2 ] = { outline.points [ index ].x, outline.points [ index ].y };
	int32_t row = gui::row ( ui, "point", made.look.space, 0.0f, index );
	int32_t name = gui::label ( ui, stock::writer ( ).number ( index ).get ( ), made.scene.contour.id == made.selected && made.scene.contour.index == index ? gui::tone::MARK : gui::tone::TEXT_DIM, index );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, name, INSPECTOR_NAME_WIDTH, 0.0f );
	ui.nodes [ name ].inset = PAINT_ARROW + made.look.space_small + made.look.space;

	for ( int32_t i = 0; i < 2; i++ ) {

		stock::text shown = stock::writer ( ).real ( stock::round ( static_cast < double > ( values [ i ] ) * 1000.0 ) / 1000.0 ).take ( );

		if ( made.play.playing ) {

			gui::grow ( ui, gui::label ( ui, shown.get ( ), gui::tone::TEXT, i ), 1.0f );

			continue;

		}

		int32_t pair = gui::row ( ui, names [ i ], made.look.space_small );
		stock::writer line;

		gui::grow ( ui, pair, 1.0f );
		gui::align ( ui, pair, gui::node_align::CENTER );
		gui::label ( ui, names [ i ], gui::tone::TEXT_DIM );
		line.add ( "outline_point id=@" ).natural ( made.selected ).add ( " index=" ).number ( index ).letter ( ' ' ).add ( names [ i ] ).letter ( '=' );

		double changed = static_cast < double > ( values [ i ] );
		int32_t place = ui.nodes.count ( );
		int32_t done = gui::number ( ui, "place", shown.get ( ), changed, INSPECTOR_STEP, changed );

		gui::grow ( ui, place, 1.0f );
		gui::end ( ui );

		if ( ui.nodes [ place ].hovered && !ui.nodes [ place ].focused )
			made.cursor = SHELL_CURSOR_ACROSS;

		if ( done == NUMBER_WRONG )
			pending = line.add ( actions_quoted ( ui.editing ) ).take ( );
		else if ( done != NUMBER_NONE )
			views_inspector_apply ( made, line.real ( stock::round ( changed * 1000.0 ) / 1000.0 ).take ( ), done, pending );

	}

	int32_t remove = ui.nodes.count ( );

	if ( !made.play.playing && shell_icon_tool ( made, "Remove this point", "outline_point", gui::glyph::REMOVE, gui::tone::TEXT_DIM ) )
		pending = stock::text ( stock::writer ( ).add ( "outline_point edit=remove id=@" ).natural ( made.selected ).add ( " index=" ).number ( index ).get ( ) );

	if ( remove < ui.nodes.count ( ) )
		gui::size ( ui, remove, made.look.control_height, made.look.control_height );

	gui::end ( ui );

}

world::entity workshop::views_contour_shown ( const shell& made, const world::world& in, lathe::outline_2d& out ) {

	world::entity one = made.selected && made.chosen.count ( ) <= 1 && !made.play.playing ? world::scenes_find ( in, made.selected ) : world::entity ( );

	return one.valid ( ) && views_contour_used ( in, one ) && contouring_read ( in, one, out ) ? one : world::entity ( );

}

bool workshop::views_contour_used ( const world::world& in, world::entity one ) {

	return play::outlining_used ( in, one ) || ( in.types.ribbon_2d >= 0 && world::world_has ( in, one, in.types.ribbon_2d ) );

}

stock::vector2 workshop::views_contour_center ( const world::world& in, world::entity one ) {

	lathe::collider_2d collider;

	world::cells_read ( in, one, in.types.collider_2d, collider );

	return { collider.center.x, collider.center.y };

}

void workshop::views_contour_to_screen ( const shell& made, const world::world& in, world::entity one, stock::vector2 point, float x, float y, float width, float height, float& sx, float& sy ) {

	world::placed_transform placed = play::drawing_place ( in, one );
	stock::vector2 from = ( point + views_contour_center ( in, one ) ) * stock::vector2 { placed.scale.x, placed.scale.y };
	float angle = play::drawing_turn ( placed.rotation );
	float c = stock::cos ( angle );
	float s = stock::sin ( angle );

	views_scene_to_screen ( made.scene.camera, x, y, width, height, placed.position.x + static_cast < double > ( from.x * c - from.y * s ), placed.position.y + static_cast < double > ( from.x * s + from.y * c ), sx, sy );

}

stock::vector2 workshop::views_contour_to_point ( const shell& made, const world::world& in, world::entity one, float x, float y, float width, float height, float px, float py, bool snap ) {

	world::placed_transform placed = play::drawing_place ( in, one );
	stock::vector2 center = views_contour_center ( in, one );
	double angle = static_cast < double > ( play::drawing_turn ( placed.rotation ) );
	double c = stock::cos ( angle );
	double s = stock::sin ( angle );
	double wx = 0.0;
	double wy = 0.0;

	views_scene_to_world ( made.scene.camera, x, y, width, height, px, py, wx, wy );
	wx -= placed.position.x;
	wy -= placed.position.y;

	double across = placed.scale.x != 0.0f ? ( wx * c + wy * s ) / static_cast < double > ( placed.scale.x ) : 0.0;
	double up = placed.scale.y != 0.0f ? ( wy * c - wx * s ) / static_cast < double > ( placed.scale.y ) : 0.0;

	across = views_scene_snap ( across - static_cast < double > ( center.x ), snap ? SCENE_SIZE_SNAP : 0.001 );
	up = views_scene_snap ( up - static_cast < double > ( center.y ), snap ? SCENE_SIZE_SNAP : 0.001 );

	return { static_cast < float > ( across ), static_cast < float > ( up ) };

}

workshop::contour_grip workshop::views_contour_grab ( const shell& made, const world::world& in, world::entity one, const lathe::outline_2d& outline, float x, float y, float width, float height, float px, float py ) {

	int32_t count = static_cast < int32_t > ( outline.count );
	float sx = 0.0f;
	float sy = 0.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		views_contour_to_screen ( made, in, one, { outline.points [ i ].x, outline.points [ i ].y }, x, y, width, height, sx, sy );

		if ( stock::abs ( px - sx ) <= CONTOUR_REACH && stock::abs ( py - sy ) <= CONTOUR_REACH )
			return { i, false };

	}

	for ( int32_t i = 1; count < LATHE_OUTLINE_POINTS && i < count + ( outline.closed ? 1 : 0 ); i++ ) {

		views_contour_to_screen ( made, in, one, contouring_between ( outline, i ), x, y, width, height, sx, sy );

		if ( stock::abs ( px - sx ) <= CONTOUR_REACH && stock::abs ( py - sy ) <= CONTOUR_REACH )
			return { i, true };

	}

	return { };

}

bool workshop::views_contour_input ( shell& made, float x, float y, float width, float height ) {

	gui::context& ui = made.ui;
	contour_drag& drag = made.scene.contour;
	lathe::outline_2d outline;

	if ( !made.doc || !made.doc->in )
		return false;

	const world::world& in = *made.doc->in;
	world::entity one = views_contour_shown ( made, in, outline );
	bool held = one.valid ( ) && drag.id == made.selected && drag.index < static_cast < int32_t > ( outline.count );

	if ( drag.id && ( !held || !ui.pointer.down ) ) {

		if ( drag.moved && journal_end ( *made.doc ) && one.valid ( ) )
			shell_say ( made, stock::writer ( ).add ( "shaped " ).add ( naming_title ( in, one ) ).get ( ) );

		drag = contour_drag ( );

		return true;

	}

	if ( !one.valid ( ) )
		return false;

	if ( drag.id ) {

		if ( !drag.moved && stock::abs ( ui.pointer.x - drag.from_x ) + stock::abs ( ui.pointer.y - drag.from_y ) < 2.0f )
			return true;

		stock::vector2 to = views_contour_to_point ( made, in, one, x, y, width, height, ui.pointer.x, ui.pointer.y, ui.pointer.control );

		if ( !drag.moved ) {

			journal_begin ( *made.doc, drag.between ? "Add outline point" : "Move outline point", made.at ? made.at->actor.get ( ) : "" );
			drag.moved = true;

			if ( drag.between )
				contouring_insert ( outline, drag.index, to );

		}

		outline.points [ drag.index ] = { to.x, to.y };
		contouring_write ( *made.doc, drag.id, outline );

		return true;

	}

	if ( !ui.pointer.down || ui.was_down || !gui::input_hits ( ui.pointer, x, y, width, height ) || gui::nodes_over_block ( ui ) )
		return false;

	contour_grip grip = views_contour_grab ( made, in, one, outline, x, y, width, height, ui.pointer.x, ui.pointer.y );

	if ( grip.index < 0 )
		return false;

	if ( ui.pointer.alt ) {

		if ( !grip.between )
			shell_act ( made, stock::writer ( ).add ( "outline_point edit=remove id=@" ).natural ( made.selected ).add ( " index=" ).number ( grip.index ).get ( ) );

		return true;

	}

	drag.id = made.selected;
	drag.index = grip.index;
	drag.between = grip.between;
	drag.from_x = ui.pointer.x;
	drag.from_y = ui.pointer.y;

	return true;

}

void workshop::views_contour_draw ( const shell& made, const world::world& in, graphics::canvas& paint, float x, float y, float width, float height ) {

	lathe::outline_2d outline;
	world::entity one = views_contour_shown ( made, in, outline );

	if ( !one.valid ( ) )
		return;

	const float* back = gui::style_color ( made.look, gui::tone::PANEL );
	const float* line = gui::style_color ( made.look, gui::tone::TEXT );
	const float* accent = gui::style_color ( made.look, gui::tone::MARK );
	int32_t count = static_cast < int32_t > ( outline.count );
	contour_grip over = made.scene.contour.id ? contour_grip { made.scene.contour.index, made.scene.contour.between && !made.scene.contour.moved } : views_contour_grab ( made, in, one, outline, x, y, width, height, made.ui.pointer.x, made.ui.pointer.y );

	auto mark = [ & ] ( stock::vector2 point, float size, bool lit ) {

		float sx = 0.0f;
		float sy = 0.0f;

		views_contour_to_screen ( made, in, one, point, x, y, width, height, sx, sy );
		sx = stock::round ( sx - size * 0.5f );
		sy = stock::round ( sy - size * 0.5f );
		graphics::canvas_rounded ( paint, sx, sy, size, size, 0.0f, lit ? accent : back );
		graphics::canvas_frame ( paint, sx, sy, size, size, 0.0f, 1.0f, lit ? accent : line );

	};

	for ( int32_t i = 1; count < LATHE_OUTLINE_POINTS && i < count + ( outline.closed ? 1 : 0 ); i++ )
		mark ( contouring_between ( outline, i ), CONTOUR_MIDDLE, over.between && over.index == i );

	for ( int32_t i = 0; i < count; i++ )
		mark ( { outline.points [ i ].x, outline.points [ i ].y }, CONTOUR_POINT, !over.between && over.index == i );

}