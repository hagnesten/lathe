#include "workshop/views/wheels/wheels.h"
#include "workshop/views/inspector/inspector.h"
#include "workshop/views/picker/picker.h"
#include "workshop/picking/picking.h"
#include "graphics/canvas/canvas.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/viewport/viewport.h"
#include "gui/widgets/floating/floating.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void workshop::views_wheels_parts ( const float* color, float* place, float& middle ) {

	middle = ( color [ 0 ] + color [ 1 ] + color [ 2 ] ) / 3.0f;
	place [ 0 ] = ( color [ 0 ] - middle ) / WHEELS_REACH;
	place [ 1 ] = ( color [ 1 ] - color [ 2 ] ) / ( 1.7320508f * WHEELS_REACH );

}

void workshop::views_wheels_color ( const float* place, float middle, float usual, float* color ) {

	float red = place [ 0 ] * WHEELS_REACH;
	float side = place [ 1 ] * WHEELS_REACH * 0.8660254f;

	color [ 0 ] = middle + red;
	color [ 1 ] = middle - red * 0.5f + side;
	color [ 2 ] = middle - red * 0.5f - side;

	for ( int32_t i = 0; usual > 0.0f && i < 3; i++ )
		color [ i ] = stock::max ( color [ i ], 0.0f );

}

void workshop::views_wheels_disc ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	const wheel_view& one = *static_cast < const wheel_view* > ( given );
	float middle [ 2 ] = { x + width * 0.5f, y + height * 0.5f };
	float round = stock::min ( width, height ) * 0.5f;
	float edge = round - WHEELS_RIM * 0.5f;
	float reach = round - WHEELS_RIM - WHEELS_DOT;
	float place [ 2 ] = { };
	float level = 0.0f;
	float shade [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

	graphics::canvas_circle ( paint, middle [ 0 ], middle [ 1 ], round, one.ground );
	graphics::canvas_line ( paint, middle [ 0 ] - reach, middle [ 1 ], middle [ 0 ] + reach, middle [ 1 ], 1.0f, one.edge );
	graphics::canvas_line ( paint, middle [ 0 ], middle [ 1 ] - reach, middle [ 0 ], middle [ 1 ] + reach, 1.0f, one.edge );

	for ( int32_t i = 0; i < WHEELS_RIM_PARTS; i++ ) {

		float from = static_cast < float > ( i ) * 2.0f * stock::pi_float / WHEELS_RIM_PARTS;
		float to = static_cast < float > ( i + 1 ) * 2.0f * stock::pi_float / WHEELS_RIM_PARTS;

		picking_to_rgb ( ( static_cast < float > ( i ) + 0.5f ) / WHEELS_RIM_PARTS, 0.8f, 0.9f, shade );
		graphics::canvas_line ( paint, middle [ 0 ] + stock::cos ( from ) * edge, middle [ 1 ] - stock::sin ( from ) * edge, middle [ 0 ] + stock::cos ( to ) * edge, middle [ 1 ] - stock::sin ( to ) * edge, WHEELS_RIM, shade );

	}

	views_wheels_parts ( one.color, place, level );

	float far = stock::max ( stock::sqrt ( place [ 0 ] * place [ 0 ] + place [ 1 ] * place [ 1 ] ), 1.0f );
	float dot [ 2 ] = { middle [ 0 ] + place [ 0 ] / far * reach, middle [ 1 ] - place [ 1 ] / far * reach };

	for ( int32_t i = 0; i < 3; i++ )
		shade [ i ] = stock::clamp ( 0.5f + one.color [ i ] - level, 0.0f, 1.0f );

	graphics::canvas_circle ( paint, dot [ 0 ], dot [ 1 ], WHEELS_DOT + 1.5f, white );
	graphics::canvas_circle ( paint, dot [ 0 ], dot [ 1 ], WHEELS_DOT, shade );

}

void workshop::views_wheels_bar ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	const wheel_view& one = *static_cast < const wheel_view* > ( given );
	float line = stock::floor ( y + height * 0.5f ) - 1.0f;
	float middle = ( one.color [ 0 ] + one.color [ 1 ] + one.color [ 2 ] ) / 3.0f;
	float share = stock::clamp ( ( middle - one.usual + 1.0f ) * 0.5f, 0.0f, 1.0f );
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

	graphics::canvas_rounded ( paint, x, line, width, 2.0f, 1.0f, one.edge );
	graphics::canvas_rectangle ( paint, stock::floor ( x + width * 0.5f ), line - 2.0f, 1.0f, 6.0f, one.edge );
	graphics::canvas_circle ( paint, x + WHEELS_DOT + share * ( width - WHEELS_DOT * 2.0f ), line + 1.0f, WHEELS_DOT, white );

}

void workshop::views_wheels_drag ( const gui::node& held, float x, float y, bool disc, wheel_view& one ) {

	float place [ 2 ] = { };
	float middle = 0.0f;

	views_wheels_parts ( one.color, place, middle );

	if ( disc ) {

		float reach = stock::max ( stock::min ( held.width, held.height ) * 0.5f - WHEELS_RIM - WHEELS_DOT, 1.0f );

		place [ 0 ] = ( x - held.x - held.width * 0.5f ) / reach;
		place [ 1 ] = ( held.y + held.height * 0.5f - y ) / reach;

		float far = stock::max ( stock::sqrt ( place [ 0 ] * place [ 0 ] + place [ 1 ] * place [ 1 ] ), 1.0f );

		place [ 0 ] /= far;
		place [ 1 ] /= far;

	} else {

		middle = one.usual - 1.0f + 2.0f * stock::clamp ( ( x - held.x - WHEELS_DOT ) / stock::max ( held.width - WHEELS_DOT * 2.0f, 1.0f ), 0.0f, 1.0f );

	}

	views_wheels_color ( place, middle, one.usual, one.color );

}

void workshop::views_wheels ( shell& made, const uint8_t* cell, stock::text& pending ) {

	gui::context& ui = made.ui;
	grade_wheels& state = made.wheels;
	const lathe::grading_3d& from = *reinterpret_cast < const lathe::grading_3d* > ( cell );
	const lathe::vector3 colors [ 3 ] = { from.lift, from.gamma, from.gain };
	const char* names [ 3 ] = { "Lift", "Gamma", "Gain" };
	const char* keys [ 3 ] = { "grading_3d.lift", "grading_3d.gamma", "grading_3d.gain" };
	const float* edge = gui::style_color ( made.look, gui::tone::BORDER );
	const float* ground = gui::style_color ( made.look, gui::tone::BACKGROUND );
	bool started = ui.pointer.down && !ui.was_down;
	bool ended = !ui.pointer.down && ui.was_down;
	int32_t row = gui::row ( ui, "wheels", made.look.space, made.look.space );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ row ].id );
	float wide = before ? stock::floor ( before->width ) : WHEELS_SIDE * 3.0f + made.look.space * 4.0f;
	float side = stock::clamp ( stock::floor ( ( wide - made.look.space * 4.0f ) / 3.0f ), WHEELS_SIDE_LEAST, WHEELS_SIDE_MOST );
	int32_t held = NODES_NONE;

	if ( static_cast < int32_t > ( wide - side * 3.0f ) % 2 != 0 )
		side -= 1.0f;

	float gap = stock::floor ( ( wide - side * 3.0f ) * 0.25f );

	ui.nodes [ row ].gap = gap;
	ui.nodes [ row ].inset = ( wide - side * 3.0f ) * 0.5f - gap - made.look.space;

	for ( int32_t i = 0; i < 3; i++ ) {

		wheel_view& one = state.views [ i ];

		stock::bytes_copy ( one.color, &colors [ i ], 12 );
		stock::bytes_copy ( one.edge, edge, 16 );
		stock::bytes_copy ( one.ground, ground, 16 );
		one.usual = i == 0 ? 0.0f : 1.0f;

		int32_t column = gui::column ( ui, names [ i ], made.look.space_small );

		gui::size ( ui, column, side, 0.0f );
		gui::align ( ui, column, gui::node_align::CENTER );
		gui::label ( ui, names [ i ], gui::tone::TEXT_DIM );

		int32_t parts [ 2 ] = { views_picker_place ( made, gui::viewport ( ui, "disc", views_wheels_disc, &one ), side, side ), views_picker_place ( made, gui::viewport ( ui, "bar", views_wheels_bar, &one ), side, WHEELS_BAR ) };

		gui::tip ( ui, parts [ 0 ], "Drag toward a color to add it; press twice to take all color out" );
		gui::tip ( ui, parts [ 1 ], "Drag to move red, green and blue together; press twice to set them back" );

		for ( int32_t p = 0; p < 2; p++ ) {

			if ( started && views_picker_inside ( ui, parts [ p ] ) )
				state.active = i * 2 + p + 1;

			if ( state.active == i * 2 + p + 1 )
				held = parts [ p ];

		}

		gui::end ( ui );

	}

	gui::end ( ui );

	const gui::node* pulled = held != NODES_NONE ? gui::nodes_before ( ui, ui.nodes [ held ].id ) : nullptr;

	if ( !pulled || ( !ui.pointer.down && !ended ) ) {

		state.active = 0;

		return;

	}

	int32_t which = ( state.active - 1 ) / 2;
	bool disc = state.active % 2 == 1;
	wheel_view& one = state.views [ which ];

	if ( ui.pointer.twice ) {

		float place [ 2 ] = { };
		float middle = 0.0f;

		views_wheels_parts ( one.color, place, middle );

		if ( disc )
			place [ 0 ] = place [ 1 ] = 0.0f;
		else
			middle = one.usual;

		views_wheels_color ( place, middle, one.usual, one.color );

	} else {

		views_wheels_drag ( *pulled, ui.pointer.x, ui.pointer.y, disc, one );

	}

	stock::writer line;

	for ( int32_t i = 0; i < 3; i++ )
		line.add ( i > 0 ? " " : "" ).fixed ( static_cast < double > ( one.color [ i ] ), 4 );

	views_inspector_apply ( made, views_field_line ( made, keys [ which ], line.take ( ) ), ended || ui.pointer.twice ? PICKER_DONE : PICKER_DRAGGING, pending );

	if ( ended || ui.pointer.twice )
		state.active = 0;

}