#include "workshop/views/measure/measure.h"
#include "workshop/latching/latching.h"
#include "workshop/measuring/measuring.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "stock/math/scalar/scalar.h"

bool workshop::views_measure_space ( shell& made, const world::world& in, const handle_view& view, bool over ) {

	measure_state& state = made.scene.measure;
	const gui::pointer_state& pointer = made.ui.pointer;

	state.over = false;
	state.cornered = false;

	if ( !state.held || made.play.playing )
		return false;

	if ( !over || made.scene.orbiting )
		return true;

	latch_spot spot;
	latch_spot corner;
	double from [ 3 ] = { };
	stock::vector3 toward;
	float cx = 0.0f;
	float cy = 0.0f;

	handling_ray ( view, pointer.x, pointer.y, from, toward );
	state.over = latching_surface ( made.latches, in, journal_span ( *made.doc ), world::entity ( ), from, toward, spot );

	if ( latching_corner_near ( made.latches, in, journal_span ( *made.doc ), world::entity ( ), view, pointer.x, pointer.y, corner ) && handling_screen ( view, corner.at, cx, cy ) && stock::abs ( cx - pointer.x ) <= MEASURE_SNAP && stock::abs ( cy - pointer.y ) <= MEASURE_SNAP && ( !state.over || corner.distance <= spot.distance * 1.02f ) ) {

		state.over = true;
		state.cornered = true;
		spot = corner;

	}

	if ( !state.over ) {

		const view_grid& grid = made.hiding.grid;
		stock::vector3 up = stock::rotate ( grid.turn, { 0.0f, 1.0f, 0.0f } );
		stock::vector3 away = { static_cast < float > ( grid.at [ 0 ] - from [ 0 ] ), static_cast < float > ( grid.at [ 1 ] - from [ 1 ] ), static_cast < float > ( grid.at [ 2 ] - from [ 2 ] ) };
		float facing = stock::dot ( up, toward );
		float far = facing != 0.0f ? stock::dot ( up, away ) / facing : -1.0f;

		if ( !( far > 0.0f && far < static_cast < float > ( MEASURING_FAR ) ) )
			return true;

		handling_offset ( from, toward, far, spot.at );
		state.over = true;

	}

	for ( int32_t a = 0; a < 3; a++ )
		state.at [ a ] = spot.at [ a ];

	return views_measure_click ( made );

}

bool workshop::views_measure_flat ( shell& made, float x, float y, float width, float height, bool over ) {

	measure_state& state = made.scene.measure;
	const gui::pointer_state& pointer = made.ui.pointer;

	state.over = state.held && over && !made.scene.panning;
	state.cornered = false;

	if ( !state.held || made.play.playing )
		return false;

	if ( !state.over )
		return true;

	views_scene_to_world ( made.scene.camera, x, y, width, height, pointer.x, pointer.y, state.at [ 0 ], state.at [ 1 ] );
	state.at [ 2 ] = 0.0;

	if ( pointer.control )
		for ( int32_t a = 0; a < 2; a++ )
			state.at [ a ] = views_scene_snap ( state.at [ a ], views_scene_step ( made.scene.camera.scale ) );

	return views_measure_click ( made );

}

bool workshop::views_measure_click ( shell& made ) {

	measure_state& state = made.scene.measure;

	if ( !made.ui.pointer.down || made.ui.was_down || made.ui.pointer.alt )
		return true;

	measuring_press ( state );
	shell_say ( made, state.points == 2 ? measuring_words ( state.from, state.to ).get ( ) : "click where to measure to" );

	return true;

}

bool workshop::views_measure_screen ( const shell& made, const double* point, float x, float y, float width, float height, float& sx, float& sy ) {

	if ( made.scene.space )
		return handling_screen ( views_space_view ( made.scene.orbit, x, y, width, height ), point, sx, sy );

	views_scene_to_screen ( made.scene.camera, x, y, width, height, point [ 0 ], point [ 1 ], sx, sy );

	return true;

}

void workshop::views_measure_dot ( const shell& made, graphics::canvas& paint, float x, float y ) {

	float left = stock::round ( x - MEASURE_DOT * 0.5f );
	float top = stock::round ( y - MEASURE_DOT * 0.5f );

	graphics::canvas_rectangle ( paint, left - 1.0f, top - 1.0f, MEASURE_DOT + 2.0f, MEASURE_DOT + 2.0f, gui::style_color ( made.look, gui::tone::RAISED ) );
	graphics::canvas_rectangle ( paint, left, top, MEASURE_DOT, MEASURE_DOT, gui::style_color ( made.look, gui::tone::ACCENT ) );

}

void workshop::views_measure_draw ( const shell& made, graphics::canvas& paint, float x, float y, float width, float height ) {

	const measure_state& state = made.scene.measure;
	const double* to = state.points == 2 ? state.to : state.at;
	float ax = 0.0f;
	float ay = 0.0f;
	float bx = 0.0f;
	float by = 0.0f;

	if ( !state.held || made.play.playing )
		return;

	if ( state.over && state.points != 1 && views_measure_screen ( made, state.at, x, y, width, height, ax, ay ) )
		views_measure_dot ( made, paint, ax, ay );

	if ( state.points == 0 || !views_measure_screen ( made, state.from, x, y, width, height, ax, ay ) )
		return;

	if ( state.points == 2 || state.over ) {

		if ( !views_measure_screen ( made, to, x, y, width, height, bx, by ) )
			return;

		graphics::canvas_line ( paint, ax, ay, bx, by, 2.0f, gui::style_color ( made.look, gui::tone::ACCENT ) );
		views_measure_dot ( made, paint, bx, by );
		views_scene_tag ( made, paint, measuring_words ( state.from, to ).get ( ), ( ax + bx ) * 0.5f + SPACE_TAG_GAP, ( ay + by ) * 0.5f - SPACE_TAG_GAP, x + width );

	}

	views_measure_dot ( made, paint, ax, ay );

}