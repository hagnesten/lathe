#include "workshop/views/pouring/pouring.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "workshop/grains/grains.h"
#include "workshop/journal/journal.h"
#include "workshop/naming/naming.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/input/input.h"
#include "play/drawing/drawing.h"
#include "play/graining/graining.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

world::entity workshop::views_pouring_field ( const shell& made, const world::world& in ) {

	if ( !made.doc || !made.selected || made.play.playing || made.scene.space )
		return world::entity ( );

	world::entity one = world::scenes_find ( in, made.selected );

	return one.valid ( ) && world::world_has ( in, one, in.types.grains_2d ) ? one : world::entity ( );

}

bool workshop::views_pouring_cell ( const shell& made, const world::world& in, world::entity one, float x, float y, float width, float height, double& cx, double& cy ) {

	play::graining_map map;
	double wx = 0.0;
	double wy = 0.0;

	views_scene_to_world ( made.scene.camera, x, y, width, height, made.ui.pointer.x, made.ui.pointer.y, wx, wy );

	return play::graining_read ( in, one, map ) && play::graining_cell_of ( map, play::drawing_place ( in, one ), wx, wy, cx, cy );

}

void workshop::views_pouring_draw ( const shell& made, const world::world& in, graphics::canvas& paint, float x, float y, float width, float height ) {

	world::entity one = views_pouring_field ( made, in );
	play::graining_map map;
	float px = made.ui.pointer.x;
	float py = made.ui.pointer.y;

	if ( !made.scene.grains.held || !one.valid ( ) || px < x || py < y || px >= x + width || py >= y + height || !play::graining_read ( in, one, map ) )
		return;

	float radius = static_cast < float > ( made.scene.grains.size ) * 0.5f / map.pixels * stock::abs ( play::drawing_place ( in, one ).scale.x ) * static_cast < float > ( made.scene.camera.scale );
	graphics::shape ring = graphics::shape_circle ( px, py, radius, gui::style_color ( made.look, made.scene.grains.kind == "air" ? gui::tone::TEXT : gui::tone::ACCENT ) );

	ring.outline = 1.5f;
	graphics::canvas_shape ( paint, ring );

}

bool workshop::views_pouring_input ( shell& made, float x, float y, float width, float height ) {

	gui::context& ui = made.ui;
	grain_brush& brush = made.scene.grains;
	double cx = 0.0;
	double cy = 0.0;

	if ( !made.doc || !made.doc->in || made.play.playing ) {

		brush.stroking = false;

		return false;

	}

	world::world& in = *made.doc->in;

	if ( brush.stroking ) {

		world::entity held = world::scenes_find ( in, brush.id );

		if ( !ui.pointer.down || !held.valid ( ) )
			views_pouring_finish ( made, in );
		else if ( views_pouring_cell ( made, in, held, x, y, width, height, cx, cy ) && ( cx != brush.last_x || cy != brush.last_y ) )
			views_pouring_stroke ( made, in, held, cx, cy );

		return true;

	}

	world::entity one = views_pouring_field ( made, in );
	bool started = ui.pointer.down && !ui.was_down && gui::input_hits ( ui.pointer, x, y, width, height ) && !gui::nodes_over_block ( ui );

	if ( !brush.held || !started || !one.valid ( ) || !views_pouring_cell ( made, in, one, x, y, width, height, cx, cy ) )
		return false;

	brush.id = made.selected;
	brush.before = journal_capture ( in, one, in.types.grains_2d );
	brush.stroking = true;
	brush.last_x = cx;
	brush.last_y = cy;
	views_pouring_stroke ( made, in, one, cx, cy );

	return true;

}

void workshop::views_pouring_stroke ( shell& made, world::world& in, world::entity one, double cx, double cy ) {

	grain_brush& brush = made.scene.grains;
	action_result out;
	int32_t kind = grains_kind ( in, one, brush.kind, out );
	double far = stock::max ( stock::abs ( cx - brush.last_x ), stock::abs ( cy - brush.last_y ) );
	int32_t dabs = static_cast < int32_t > ( stock::ceil ( far * 4.0 / brush.size ) );

	if ( kind < 0 ) {

		brush.stroking = false;
		shell_say ( made, out.message.get ( ) );

		return;

	}

	for ( int32_t i = 1; i <= stock::max ( dabs, 1 ); i++ ) {

		double share = static_cast < double > ( i ) / stock::max ( dabs, 1 );

		play::graining_paint ( in, one, stock::lerp ( brush.last_x, cx, share ), stock::lerp ( brush.last_y, cy, share ), static_cast < float > ( brush.size ) * 0.5f, static_cast < uint32_t > ( kind ), true );

	}

	brush.last_x = cx;
	brush.last_y = cy;

}

void workshop::views_pouring_finish ( shell& made, world::world& in ) {

	grain_brush& brush = made.scene.grains;
	world::entity held = world::scenes_find ( in, brush.id );

	brush.stroking = false;

	if ( !held.valid ( ) || journal_capture ( in, held, in.types.grains_2d ) == brush.before )
		return;

	journal_record ( *made.doc, brush.id, in.types.grains_2d, brush.before, "Paint grains" );
	shell_say ( made, stock::writer ( ).add ( "painted " ).add ( brush.kind ).add ( " in " ).add ( naming_title ( in, held ) ).get ( ) );

}

void workshop::views_pouring_tools ( shell& made ) {

	gui::context& ui = made.ui;
	const world::world* in = shell_world ( made );
	world::entity one = in ? views_pouring_field ( made, *in ) : world::entity ( );
	play::graining_map map;

	if ( !one.valid ( ) || !play::graining_read ( *in, one, map ) )
		return;

	const play::graining_kit& kit = *play::graining_kit_find ( map.kinds );
	const int32_t sizes [ POURING_SIZES ] = { 1, 2, 4, 8, 16, 32 };
	stock::list < stock::text > names;
	stock::list < stock::text > widths;
	int32_t kind = sim::kinds_find ( kit.kit, made.scene.grains.kind );
	int32_t size = -1;

	if ( views_space_tool_button ( made, "Grain brush", "grains_brush", gui::glyph::BRUSH, made.scene.grains.held ) )
		shell_act ( made, "grains_brush" );

	if ( !kit.problem.empty ( ) ) {

		gui::label ( ui, kit.problem.get ( ) );

		return;

	}

	if ( !made.scene.grains.held )
		return;

	for ( const sim::grain_kind& each : kit.kit.kinds )
		names.push ( each.name );

	for ( int32_t i = 0; i < POURING_SIZES; i++ ) {

		widths.push ( stock::text ( stock::writer ( ).number ( sizes [ i ] ).add ( " px" ).get ( ) ) );

		if ( sizes [ i ] == made.scene.grains.size )
			size = i;

	}

	if ( gui::choice ( ui, "grain kind", made.scene.grains.kind.get ( ), names, kind ) )
		shell_act ( made, action_line ( "grains_pick" ).text ( "kind", names [ kind ] ) );

	if ( gui::choice ( ui, "grain size", stock::writer ( ).number ( made.scene.grains.size ).add ( " px" ).get ( ), widths, size ) )
		shell_act ( made, action_line ( "grains_pick" ).number ( "size", sizes [ size ] ) );

}