#include "workshop/measuring/measuring.h"
#include "workshop/landscaping/landscaping.h"
#include "workshop/aiming/aiming.h"
#include "workshop/hiding/hiding.h"
#include "workshop/naming/naming.h"
#include "play/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

void workshop::measuring_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "tool_measure",
			.title = "Measure tool",
			.shape = gui::glyph::RULER,
			.description = "Picks up the measure tool of the scene view, or puts it down: one click sets where to measure from, the next where to. Corners of meshes near the pointer are taken exactly.",
			.menu = "Edit/Tools/Measure tool",
			.shortcut = "M",
			.keywords = "distance length ruler tape units",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = measuring_tool
		},
		{
			.name = "measure_between",
			.title = "Measure between points",
			.shape = gui::glyph::RULER,
			.description = "Tells the distance between two points, and how far apart they are along each axis.",
			.keywords = "distance length ruler units",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = measuring_between,
			.arguments = {
				{ .name = "from", .tip = "The first point, as \"x y z\"", .required = true },
				{ .name = "to", .tip = "The second point, as \"x y z\"", .required = true }
			}
		},
		{
			.name = "view_grid_place",
			.title = "Place grid",
			.description = "Moves and turns the grid of the 3D scene view, which the handles line up with and snap to. Kept with the project's view, never in the scene.",
			.keywords = "grid origin rotate offset snap",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = measuring_grid,
			.arguments = {
				{ .name = "at", .tip = "Where its middle goes, as \"x y z\"", .fallback = "0 0 0" },
				{ .name = "turn", .tip = "Degrees it is turned about X, Y and Z, as \"x y z\"", .fallback = "0 0 0" }
			}
		},
		{
			.name = "view_grid_selected",
			.title = "Grid to selected",
			.description = "Moves and turns the grid of the 3D scene view to the selected entity's place and turn.",
			.menu = "Edit/Tools/Grid to selected",
			.keywords = "grid origin align snap",
			.needs = ACTION_NEEDS_WINDOW | ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_SELECTION,
			.journaled = false,
			.run = measuring_grid_selected
		},
		{
			.name = "view_grid_reset",
			.title = "Reset grid",
			.description = "Puts the grid of the 3D scene view back on the ground at the middle of the world.",
			.menu = "Edit/Tools/Reset grid",
			.keywords = "grid origin ground",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = measuring_grid_reset
		}
	};

	actions_rows ( registry, rows );

}

double workshop::measuring_length ( const double* from, const double* to ) {

	double x = to [ 0 ] - from [ 0 ];
	double y = to [ 1 ] - from [ 1 ];
	double z = to [ 2 ] - from [ 2 ];

	return stock::sqrt ( x * x + y * y + z * z );

}

stock::text workshop::measuring_words ( const double* from, const double* to ) {

	const char* names [ 3 ] = { "X ", "Y ", "Z " };
	stock::writer made;

	made.fixed ( measuring_length ( from, to ), 3 );

	for ( int32_t a = 0; a < 3; a++ )
		if ( stock::abs ( to [ a ] - from [ a ] ) >= 0.0005 )
			made.add ( "  " ).add ( names [ a ] ).fixed ( to [ a ] - from [ a ], 3 );

	return made.take ( );

}

void workshop::measuring_press ( measure_state& state ) {

	double* into = state.points == 1 ? state.to : state.from;

	for ( int32_t a = 0; a < 3; a++ )
		into [ a ] = state.at [ a ];

	state.points = state.points == 1 ? 2 : 1;

}

bool workshop::measuring_numbers ( const char* letters, double* out ) {

	int32_t size = stock::length ( letters );
	int32_t at = 0;

	for ( int32_t i = 0; i < 3; i++ ) {

		while ( at < size && ( letters [ at ] == ' ' || letters [ at ] == ',' ) )
			at++;

		stock::scanned read = stock::scan_real ( letters + at, size - at, out [ i ] );

		if ( !read.fine || !( stock::abs ( out [ i ] ) <= MEASURING_FAR ) )
			return false;

		at += read.used;

	}

	while ( at < size && letters [ at ] == ' ' )
		at++;

	return at == size;

}

bool workshop::measuring_tool ( action_context& at, const action_values& given, action_result& out ) {

	bool held = !at.measure->held;

	*at.measure = measure_state ( );
	at.measure->held = held;

	if ( held && at.aims )
		aiming_drop ( *at.aims );

	if ( held && at.cells )
		at.cells->held = false;

	if ( held && at.grounds )
		at.grounds->held = false;

	out.message = stock::text ( held ? "click where to measure from" : "put the measure tool down" );

	return true;

}

bool workshop::measuring_between ( action_context& at, const action_values& given, action_result& out ) {

	double from [ 3 ] = { };
	double to [ 3 ] = { };

	if ( !measuring_numbers ( given.get ( "from" ), from ) || !measuring_numbers ( given.get ( "to" ), to ) ) {

		out.message = stock::text ( "a point is three numbers, as \"1 0.5 -2\"" );

		return false;

	}

	out.message = measuring_words ( from, to );
	out.value = stock::writer ( ).fixed ( measuring_length ( from, to ), 6 ).take ( );

	return true;

}

bool workshop::measuring_grid ( action_context& at, const action_values& given, action_result& out ) {

	view_grid grid;
	double turn [ 3 ] = { };

	if ( !measuring_numbers ( given.get ( "at" ), grid.at ) || !measuring_numbers ( given.get ( "turn" ), turn ) ) {

		out.message = stock::text ( "at and turn are three numbers each, as \"1 0.5 -2\"" );

		return false;

	}

	grid.turn = stock::normalize ( stock::from_euler ( static_cast < float > ( turn [ 1 ] ) * stock::radians_per_degree_float, static_cast < float > ( turn [ 0 ] ) * stock::radians_per_degree_float, static_cast < float > ( turn [ 2 ] ) * stock::radians_per_degree_float ) );
	at.hiding->grid = grid;
	out.message = stock::text ( "placed the grid" );

	return hiding_keep ( at, out );

}

bool workshop::measuring_grid_selected ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	world::entity one = journal_entity ( *at.doc, at.selection.back ( ) );

	if ( !one.valid ( ) )
		return false;

	world::placed_transform placed = play::drawing_place ( in, one );
	const double middle [ 3 ] = { placed.position.x, placed.position.y, placed.position.z };

	for ( int32_t a = 0; a < 3; a++ )
		at.hiding->grid.at [ a ] = middle [ a ];

	at.hiding->grid.turn = stock::normalize ( placed.rotation );
	out.message = stock::writer ( ).add ( "placed the grid at " ).add ( naming_title ( in, one ) ).take ( );

	return hiding_keep ( at, out );

}

bool workshop::measuring_grid_reset ( action_context& at, const action_values& given, action_result& out ) {

	at.hiding->grid = view_grid ( );
	out.message = stock::text ( "the grid is on the ground again" );

	return hiding_keep ( at, out );

}