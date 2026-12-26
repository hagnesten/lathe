#include "workshop/views/webbing/webbing.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "workshop/webbing/webbing.h"
#include "workshop/journal/journal.h"
#include "workshop/naming/naming.h"
#include "workshop/toolbar/toolbar.h"
#include "gui/input/input.h"
#include "gui/paint/paint.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/store/store.h"

world::entity workshop::views_webbing_sprite ( const shell& made, const world::world& in ) {

	if ( !made.doc || !made.selected || made.play.playing || made.scene.space )
		return world::entity ( );

	world::entity one = world::scenes_find ( in, made.selected );

	return one.valid ( ) && animation::skins_is ( in, one ) && in.types.sprite_2d >= 0 && world::world_has ( in, one, in.types.sprite_2d ) ? one : world::entity ( );

}

int32_t workshop::views_webbing_hit ( const shell& made, const animation::skin_mesh& mesh, float x, float y, float width, float height ) {

	int32_t found = -1;
	float nearest = WEBBING_VIEW_REACH * WEBBING_VIEW_REACH;

	for ( int32_t i = 0; i * 2 + 1 < mesh.points.count ( ); i++ ) {

		float sx = 0.0f;
		float sy = 0.0f;

		views_scene_to_screen ( made.scene.camera, x, y, width, height, mesh.points [ i * 2 ], mesh.points [ i * 2 + 1 ], sx, sy );

		float far = ( sx - made.ui.pointer.x ) * ( sx - made.ui.pointer.x ) + ( sy - made.ui.pointer.y ) * ( sy - made.ui.pointer.y );

		if ( far > nearest )
			continue;

		nearest = far;
		found = i;

	}

	return found;

}

void workshop::views_webbing_draw ( shell& made, const world::world& in, graphics::canvas& paint, float x, float y, float width, float height ) {

	const web_brush& brush = made.scene.webs;
	world::entity one = brush.held ? views_webbing_sprite ( made, in ) : world::entity ( );
	animation::skin_mesh mesh;
	stock::list < float > places;

	if ( !one.valid ( ) || !animation::skins_mesh ( in, one, mesh ) )
		return;

	const float* back = gui::style_color ( made.look, gui::tone::PANEL );
	const float* line = gui::style_color ( made.look, gui::tone::TEXT );
	const float* accent = gui::style_color ( made.look, gui::tone::MARK );
	const float* danger = gui::style_color ( made.look, gui::tone::DANGER );
	const float faint [ 4 ] = { accent [ 0 ], accent [ 1 ], accent [ 2 ], 0.55f };
	int32_t over = brush.stroking ? brush.point : views_webbing_hit ( made, mesh, x, y, width, height );

	for ( int32_t i = 0; i + 1 < mesh.points.count ( ); i += 2 ) {

		float sx = 0.0f;
		float sy = 0.0f;

		views_scene_to_screen ( made.scene.camera, x, y, width, height, mesh.points [ i ], mesh.points [ i + 1 ], sx, sy );
		places.push ( sx );
		places.push ( sy );

	}

	for ( int32_t i = 0; i < mesh.triangles.count ( ); i++ ) {

		int32_t from = mesh.triangles [ i ] * 2;
		int32_t to = mesh.triangles [ i / 3 * 3 + ( i + 1 ) % 3 ] * 2;

		if ( from < to )
			graphics::canvas_line ( paint, places [ from ], places [ from + 1 ], places [ to ], places [ to + 1 ], 1.0f, faint );

	}

	animation::web shape;
	stock::list < animation::web_side > sides;

	shape.corners = mesh.triangles;
	animation::webs_sides ( shape, sides );

	for ( const animation::web_side& side : sides )
		graphics::canvas_line ( paint, places [ side.from * 2 ], places [ side.from * 2 + 1 ], places [ side.to * 2 ], places [ side.to * 2 + 1 ], 1.5f, accent );

	for ( int32_t i = 0; i * 2 + 1 < places.count ( ); i++ ) {

		bool lit = i == over;
		float size = lit ? WEBBING_VIEW_LIT : WEBBING_VIEW_DOT;
		float sx = stock::round ( places [ i * 2 ] - size * 0.5f );
		float sy = stock::round ( places [ i * 2 + 1 ] - size * 0.5f );
		const float* ink = lit && brush.stroking && brush.blocked ? danger : lit ? accent : back;

		graphics::canvas_rounded ( paint, sx, sy, size, size, 0.0f, ink );
		graphics::canvas_frame ( paint, sx, sy, size, size, 0.0f, 1.0f, lit ? ink : line );

	}

}

bool workshop::views_webbing_input ( shell& made, float x, float y, float width, float height ) {

	gui::context& ui = made.ui;
	web_brush& brush = made.scene.webs;
	animation::skin_mesh mesh;
	double wx = 0.0;
	double wy = 0.0;

	if ( !made.doc || !made.doc->in || made.play.playing ) {

		brush.stroking = false;

		return false;

	}

	world::world& in = *made.doc->in;

	views_scene_to_world ( made.scene.camera, x, y, width, height, ui.pointer.x, ui.pointer.y, wx, wy );

	if ( brush.stroking ) {

		world::entity held = world::scenes_find ( in, brush.id );

		if ( !ui.pointer.down || !held.valid ( ) )
			views_webbing_finish ( made, in );
		else if ( wx != brush.last_x || wy != brush.last_y || brush.added )
			views_webbing_drag ( made, in, held, wx, wy );

		return true;

	}

	world::entity one = brush.held ? views_webbing_sprite ( made, in ) : world::entity ( );

	if ( !one.valid ( ) || !ui.pointer.down || ui.was_down || !gui::input_hits ( ui.pointer, x, y, width, height ) || gui::nodes_over_block ( ui ) || !animation::skins_mesh ( in, one, mesh ) )
		return false;

	int32_t point = views_webbing_hit ( made, mesh, x, y, width, height );

	if ( ui.pointer.alt ) {

		if ( point >= 0 )
			shell_act ( made, action_line ( "skin_point_remove" ).entity ( "id", made.selected ).number ( "point", point ) );

		return true;

	}

	return views_webbing_start ( made, in, one, point, wx, wy );

}

bool workshop::views_webbing_start ( shell& made, world::world& in, world::entity one, int32_t point, double x, double y ) {

	web_brush& brush = made.scene.webs;
	webbing_work work;
	webbing_before before;
	stock::vector2 place;
	stock::text why;

	webbing_capture ( in, one, before );

	if ( !webbing_read ( in, one, work, why ) ) {

		shell_say ( made, why.get ( ) );

		return true;

	}

	if ( point < 0 ) {

		if ( !webbing_place ( in, one, work.skin, x, y, place ) || place.x < 0.0f || place.y < 0.0f || place.x > 1.0f || place.y > 1.0f )
			return false;

		if ( !webbing_add ( work, place, why ) || !webbing_store ( in, one, work, why ) ) {

			shell_say ( made, why.get ( ) );

			return true;

		}

	}

	brush.added = point < 0;
	brush.stroking = true;
	brush.blocked = false;
	brush.point = point < 0 ? work.skin.mesh.points.count ( ) - 1 : point;
	brush.id = made.selected;
	brush.skin_before = before.skin;
	brush.shapes_before = before.shapes;
	brush.from = stock::move ( work.skin );
	brush.shapes = stock::move ( work.shapes );
	brush.shaped = work.shaped;
	brush.last_x = x;
	brush.last_y = y;
	brush.from_x = x;
	brush.from_y = y;

	return true;

}

void workshop::views_webbing_drag ( shell& made, world::world& in, world::entity one, double x, double y ) {

	web_brush& brush = made.scene.webs;
	webbing_work work;
	stock::vector2 place;
	stock::text why;

	work.skin = brush.from;
	work.shapes = brush.shapes;
	work.shaped = brush.shaped;
	brush.added = false;
	brush.last_x = x;
	brush.last_y = y;
	brush.blocked = !webbing_shift ( in, one, brush.from, brush.point, x - brush.from_x, y - brush.from_y, place ) || !animation::webs_move ( work.skin.mesh, brush.point, place );

	if ( !brush.blocked )
		brush.blocked = !webbing_store ( in, one, work, why );

}

void workshop::views_webbing_finish ( shell& made, world::world& in ) {

	web_brush& brush = made.scene.webs;
	webbing_before before;
	world::entity held = world::scenes_find ( in, brush.id );

	before.skin = brush.skin_before;
	before.shapes = brush.shapes_before;
	brush.stroking = false;

	if ( held.valid ( ) && webbing_record ( *made.doc, brush.id, before, "Edit mesh" ) )
		shell_say ( made, stock::writer ( ).add ( "changed the mesh of " ).add ( naming_title ( in, held ) ).get ( ) );

	brush.from = animation::skin_data ( );
	brush.shapes = animation::mold_data ( );

}

void workshop::views_webbing_tools ( shell& made ) {

	gui::context& ui = made.ui;
	const world::world* in = shell_world ( made );

	if ( !in || !views_webbing_sprite ( made, *in ).valid ( ) )
		return;

	int32_t room = gui::row ( ui, "webs rule", 0.0f );

	ui.nodes [ room ].padding = 3.0f;

	int32_t rule = gui::column ( ui, "line" );

	ui.nodes [ rule ].fill = gui::tone::BORDER;
	ui.nodes [ rule ].want_width = 1.0f;
	ui.nodes [ rule ].want_height = made.look.control_height - 14.0f;
	gui::end ( ui );
	gui::end ( ui );

	if ( views_space_tool_button ( made, "Edit mesh", "skin_edit", gui::glyph::PEN, made.scene.webs.held ) )
		shell_act ( made, made.scene.webs.held ? "skin_edit shown=off" : "skin_edit shown=on" );

	if ( views_space_tool_button ( made, "Outline mesh", "skin_outline", gui::glyph::OUTLINE, false ) )
		shell_act ( made, action_line ( "skin_outline" ).entity ( "id", made.selected ) );

}

bool workshop::views_webbing_own ( const world::world& in, world::entity one ) {

	lathe::skin_2d held;

	return world::cells_read ( in, one, in.types.skin_2d, held ) && world::store_size ( in.data, world::cells_handle ( held.mesh ) ) > 0;

}

void workshop::views_webbing_rows ( shell& made, const world::world& in, world::entity one, stock::text& pending ) {

	gui::context& ui = made.ui;
	bool many = made.chosen.count ( ) > 1;
	animation::skin_data data;
	stock::text why;
	stock::writer words;
	bool fine = animation::skins_read ( in, one, data, why );
	int32_t row = gui::row ( ui, "web", made.look.space );

	if ( many )
		words.add ( "Select one sprite to see its mesh" );
	else if ( !fine )
		words.add ( why );
	else if ( data.own )
		words.number ( data.mesh.points.count ( ) ).add ( " points, " ).number ( data.mesh.corners.count ( ) / 3 ).add ( " triangles" );
	else
		words.add ( "A grid of " ).natural ( data.columns ).add ( " by " ).natural ( data.rows );

	int32_t title = gui::label ( ui, words.get ( ), fine || many ? gui::tone::TEXT_DIM : gui::tone::DANGER );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );
	gui::grow ( ui, title, 1.0f );
	gui::keep_start ( ui, title );
	ui.nodes [ title ].inset = PAINT_ARROW + made.look.space_small;

	if ( !many && !made.play.playing && shell_icon_tool ( made, "Outline mesh", "skin_outline", gui::glyph::OUTLINE, gui::tone::NONE ) )
		pending = action_line ( "skin_outline" ).entity ( "id", made.selected ).take ( );

	if ( fine && !many && !made.play.playing && !made.scene.space && shell_icon_tool ( made, "Edit mesh", "skin_edit", gui::glyph::PEN, made.scene.webs.held ? gui::tone::ACCENT : gui::tone::NONE ) )
		pending = stock::text ( made.scene.webs.held ? "skin_edit shown=off" : "skin_edit shown=on" );

	gui::end ( ui );

}