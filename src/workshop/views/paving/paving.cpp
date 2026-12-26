#include "workshop/views/paving/paving.h"
#include "workshop/grounding/grounding.h"
#include "workshop/journal/journal.h"
#include "workshop/latching/latching.h"
#include "workshop/naming/naming.h"
#include "workshop/paving/paving.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/views/inspector/inspector.h"
#include "workshop/views/space/space.h"
#include "gui/input/input.h"
#include "gui/paint/paint.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/number/number.h"
#include "play/drawing/drawing.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "world/scenes/scenes.h"

world::entity workshop::views_paving_shown ( const shell& made, const world::world& in, lathe::path_3d& out ) {

	world::entity one = made.selected && made.chosen.count ( ) <= 1 && !made.play.playing && !made.network.running && made.scene.space ? world::scenes_find ( in, made.selected ) : world::entity ( );

	return paving_read ( in, one, out ) ? one : world::entity ( );

}

workshop::path_grip workshop::views_paving_grab ( const world::world& in, world::entity one, const lathe::path_3d& path, const handle_view& view, float px, float py ) {

	world::placed_transform placed = play::drawing_place ( in, one );
	int32_t count = static_cast < int32_t > ( path.count );

	auto near = [ & ] ( lathe::vector3 point ) {

		stock::vector3d spot = grounding_out ( placed, { point.x, point.y, point.z } );
		const double at [ 3 ] = { spot.x, spot.y, spot.z };
		float sx = 0.0f;
		float sy = 0.0f;

		return handling_screen ( view, at, sx, sy ) && stock::abs ( px - sx ) <= PAVING_VIEW_REACH && stock::abs ( py - sy ) <= PAVING_VIEW_REACH;

	};

	for ( int32_t i = 0; i < count; i++ )
		if ( near ( path.points [ i ] ) )
			return { i, false };

	for ( int32_t i = 0; count < LATHE_PATH_POINTS && i < lathe::path_parts ( path ); i++ )
		if ( near ( lathe::path_spot ( path, i, 0.5f ) ) )
			return { i + 1, true };

	return { };

}

bool workshop::views_paving_aim ( shell& made, const world::world& in, world::entity one, const lathe::path_3d& path, int32_t index, const handle_view& view, lathe::vector3& out ) {

	const gui::pointer_state& pointer = made.ui.pointer;
	world::placed_transform placed = play::drawing_place ( in, one );
	stock::vector3d was = grounding_out ( placed, { path.points [ index ].x, path.points [ index ].y, path.points [ index ].z } );
	double from [ 3 ] = { };
	stock::vector3 toward;
	stock::vector3d spot;
	latch_spot surface;
	stock::list < ground_plot > plots;
	float distance = 0.0f;
	bool found = false;

	handling_ray ( view, pointer.x, pointer.y, from, toward );

	if ( pointer.shift ) {

		stock::vector3 face = { view.forward.x, 0.0f, view.forward.z };
		float along = stock::dot ( toward, face );

		if ( stock::abs ( along ) < 1.0e-4f )
			return false;

		stock::vector3 away = stock::relative ( was, { from [ 0 ], from [ 1 ], from [ 2 ] } );

		distance = stock::dot ( away, face ) / along;
		spot = { was.x, from [ 1 ] + static_cast < double > ( toward.y * distance ), was.z };
		found = distance > 0.0f;

	} else {

		if ( path.ground )
			grounding_plots ( in, journal_span ( *made.doc ), plots );

		found = grounding_ray ( plots, from, toward, distance );

		if ( !found && path.ground && latching_surface ( made.latches, in, journal_span ( *made.doc ), one, from, toward, surface ) ) {

			distance = surface.distance;
			found = true;

		}

		if ( !found && stock::abs ( toward.y ) > 1.0e-4f ) {

			distance = static_cast < float > ( ( was.y - from [ 1 ] ) / static_cast < double > ( toward.y ) );
			found = distance > 0.0f && distance < 100000.0f;

		}

		spot = { from [ 0 ] + static_cast < double > ( toward.x * distance ), from [ 1 ] + static_cast < double > ( toward.y * distance ), from [ 2 ] + static_cast < double > ( toward.z * distance ) };

	}

	if ( !found )
		return false;

	if ( pointer.control || made.handles.snap ) {

		auto snapped = [ ] ( double value ) { return stock::round ( value / PAVING_VIEW_SNAP ) * PAVING_VIEW_SNAP; };

		spot = pointer.shift ? stock::vector3d { spot.x, snapped ( spot.y ), spot.z } : stock::vector3d { snapped ( spot.x ), spot.y, snapped ( spot.z ) };

	}

	stock::vector3 made_spot = grounding_into ( placed, spot );

	out = { made_spot.x, made_spot.y, made_spot.z };

	return true;

}

bool workshop::views_paving_input ( shell& made, const handle_view& view, bool over ) {

	gui::context& ui = made.ui;
	path_drag& drag = made.scene.path;
	lathe::path_3d path;

	if ( !made.doc || !made.doc->in )
		return false;

	const world::world& in = *made.doc->in;
	world::entity one = views_paving_shown ( made, in, path );
	bool held = one.valid ( ) && drag.id == made.selected && drag.index < static_cast < int32_t > ( path.count );

	if ( drag.id && ( !held || !ui.pointer.down ) ) {

		if ( drag.moved && journal_end ( *made.doc ) && one.valid ( ) )
			shell_say ( made, stock::writer ( ).add ( "shaped " ).add ( naming_title ( in, one ) ).get ( ) );

		drag = path_drag ( );

		return true;

	}

	if ( !one.valid ( ) )
		return false;

	if ( drag.id ) {

		lathe::vector3 to;

		if ( !drag.moved && stock::abs ( ui.pointer.x - drag.from_x ) + stock::abs ( ui.pointer.y - drag.from_y ) < 2.0f )
			return true;

		if ( !drag.moved ) {

			journal_begin ( *made.doc, drag.between ? "Add path point" : "Move path point", made.at ? made.at->actor.get ( ) : "" );
			drag.moved = true;

			if ( drag.between ) {

				lathe::vector3 middle = lathe::path_spot ( path, drag.index - 1, 0.5f );

				paving_insert ( path, drag.index, { middle.x, middle.y, middle.z } );

			}

		}

		if ( views_paving_aim ( made, in, one, path, drag.index, view, to ) )
			path.points [ drag.index ] = to;

		paving_write ( *made.doc, drag.id, path );

		return true;

	}

	if ( !over || made.scene.orbiting || made.scene.handling.id || made.scene.lifting.id || !ui.pointer.down || ui.was_down )
		return false;

	path_grip grip = views_paving_grab ( in, one, path, view, ui.pointer.x, ui.pointer.y );

	if ( grip.index < 0 )
		return false;

	if ( ui.pointer.alt ) {

		if ( !grip.between )
			shell_act ( made, stock::writer ( ).add ( "path_point edit=remove id=@" ).natural ( made.selected ).add ( " index=" ).number ( grip.index ).get ( ) );

		return true;

	}

	drag.id = made.selected;
	drag.index = grip.index;
	drag.between = grip.between;
	drag.from_x = ui.pointer.x;
	drag.from_y = ui.pointer.y;

	return true;

}

void workshop::views_paving_lines ( const shell& made, const world::world& in, const double* eye, const float* color, stock::list < graphics::mesh_line >& out ) {

	lathe::path_3d path;
	world::entity one = views_paving_shown ( made, in, path );

	if ( !one.valid ( ) )
		return;

	world::placed_transform placed = play::drawing_place ( in, one );
	int32_t fine = path.smooth ? PAVING_VIEW_FINE : 1;

	auto spot = [ & ] ( int32_t part, int32_t step ) {

		lathe::vector3 point = lathe::path_spot ( path, part, static_cast < float > ( step ) / static_cast < float > ( fine ) );

		return grounding_out ( placed, { point.x, point.y, point.z } );

	};

	for ( int32_t part = 0; part < lathe::path_parts ( path ); part++ )
		for ( int32_t i = 0; i < fine; i++ ) {

			stock::vector3d a = spot ( part, i );
			stock::vector3d b = spot ( part, i + 1 );
			const double from [ 3 ] = { a.x, a.y, a.z };
			const double to [ 3 ] = { b.x, b.y, b.z };

			views_space_line ( out, eye, from, to, color );

		}

}

void workshop::views_paving_grips ( const shell& made, const world::world& in, const handle_view& view, stock::list < graphics::mesh_item >& out ) {

	lathe::path_3d path;
	world::entity one = views_paving_shown ( made, in, path );

	if ( !one.valid ( ) )
		return;

	world::placed_transform placed = play::drawing_place ( in, one );
	path_grip over = made.scene.path.id ? path_grip { made.scene.path.index, made.scene.path.between && !made.scene.path.moved } : views_paving_grab ( in, one, path, view, made.ui.pointer.x, made.ui.pointer.y );
	const float* accent = gui::style_color ( made.look, gui::tone::MARK );
	const float plain [ 4 ] = { 0.92f, 0.92f, 0.94f, 1.0f };

	auto mark = [ & ] ( lathe::vector3 point, float size, bool lit ) {

		stock::vector3d spot = grounding_out ( placed, { point.x, point.y, point.z } );
		const double at [ 3 ] = { spot.x, spot.y, spot.z };

		handling_block ( view.eye, at, stock::quaternion ( ), handling_arm ( view, at ) * size, lit ? accent : plain, graphics::solid::CUBE, out );

	};

	for ( int32_t i = 0; path.count < LATHE_PATH_POINTS && i < lathe::path_parts ( path ); i++ )
		mark ( lathe::path_spot ( path, i, 0.5f ), PAVING_VIEW_MIDDLE, over.between && over.index == i + 1 );

	for ( int32_t i = 0; i < static_cast < int32_t > ( path.count ); i++ )
		mark ( path.points [ i ], PAVING_VIEW_POINT, !over.between && over.index == i );

}

void workshop::views_paving_rows ( shell& made, const world::world& in, world::entity one, stock::text& pending ) {

	gui::context& ui = made.ui;
	lathe::path_3d path;

	if ( !paving_read ( in, one, path ) )
		return;

	int32_t row = gui::row ( ui, "path points", made.look.space );

	gui::align ( ui, row, gui::node_align::CENTER );

	int32_t title = gui::label ( ui, "Points", gui::tone::TEXT_DIM );

	gui::size ( ui, title, INSPECTOR_NAME_WIDTH, 0.0f );
	ui.nodes [ title ].inset = PAINT_ARROW + made.look.space_small;

	if ( made.chosen.count ( ) > 1 ) {

		gui::grow ( ui, gui::label ( ui, "Select one path to see them", gui::tone::TEXT_DIM ), 1.0f );
		gui::end ( ui );

		return;

	}

	gui::grow ( ui, gui::label ( ui, stock::writer ( ).natural ( path.count ).add ( " of " ).number ( LATHE_PATH_POINTS ).get ( ), gui::tone::TEXT_DIM ), 1.0f );

	if ( !made.play.playing && path.count < LATHE_PATH_POINTS && shell_icon_tool ( made, "Add a point after the last", "path_point", gui::glyph::ADD, gui::tone::NONE ) )
		pending = stock::writer ( ).add ( "path_point edit=insert id=@" ).natural ( made.selected ).take ( );

	gui::end ( ui );

	for ( int32_t i = 0; i < static_cast < int32_t > ( path.count ); i++ )
		views_paving_row ( made, path, i, pending );

}

void workshop::views_paving_row ( shell& made, const lathe::path_3d& path, int32_t index, stock::text& pending ) {

	gui::context& ui = made.ui;
	const char* names [ 3 ] = { "x", "y", "z" };
	const float values [ 3 ] = { path.points [ index ].x, path.points [ index ].y, path.points [ index ].z };
	int32_t row = gui::row ( ui, "path point", made.look.space, 0.0f, index );
	int32_t name = gui::label ( ui, stock::writer ( ).number ( index ).get ( ), made.scene.path.id == made.selected && made.scene.path.index == index ? gui::tone::MARK : gui::tone::TEXT_DIM, index );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, name, INSPECTOR_NAME_WIDTH, 0.0f );
	ui.nodes [ name ].inset = PAINT_ARROW + made.look.space_small + made.look.space;

	for ( int32_t i = 0; i < 3; i++ ) {

		stock::text shown = stock::writer ( ).real ( stock::round ( static_cast < double > ( values [ i ] ) * 1000.0 ) / 1000.0 ).take ( );

		if ( made.play.playing ) {

			gui::grow ( ui, gui::label ( ui, shown.get ( ), gui::tone::TEXT, i ), 1.0f );

			continue;

		}

		int32_t pair = gui::row ( ui, names [ i ], made.look.space_small );
		stock::writer line;
		double changed = static_cast < double > ( values [ i ] );

		gui::grow ( ui, pair, 1.0f );
		gui::align ( ui, pair, gui::node_align::CENTER );
		gui::label ( ui, names [ i ], gui::tone::TEXT_DIM );
		line.add ( "path_point id=@" ).natural ( made.selected ).add ( " index=" ).number ( index ).letter ( ' ' ).add ( names [ i ] ).letter ( '=' );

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

	if ( !made.play.playing && path.count > PAVING_LEAST && shell_icon_tool ( made, "Remove this point", "path_point", gui::glyph::REMOVE, gui::tone::TEXT_DIM ) )
		pending = stock::writer ( ).add ( "path_point edit=remove id=@" ).natural ( made.selected ).add ( " index=" ).number ( index ).take ( );

	if ( remove < ui.nodes.count ( ) )
		gui::size ( ui, remove, made.look.control_height, made.look.control_height );

	gui::end ( ui );

}