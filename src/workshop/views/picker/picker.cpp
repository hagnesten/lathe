#include "workshop/views/picker/picker.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/viewport/viewport.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/number/number.h"
#include "gui/paint/paint.h"
#include "graphics/canvas/canvas.h"
#include "graphics/shapes/shapes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/exponential/exponential.h"
#include "stock/strings/writer/writer.h"

void workshop::views_picker_band ( graphics::canvas& paint, float x, float y, float width, float height, const float* from, const float* to, bool down ) {

	graphics::shape band = graphics::shape_rectangle ( x, y, width, height, from );

	band.fill = graphics::shape_fill::LINEAR;

	for ( int32_t i = 0; i < 4; i++ )
		band.second [ i ] = to [ i ];

	band.gradient [ 0 ] = down ? 0.0f : -width * 0.5f;
	band.gradient [ 1 ] = down ? -height * 0.5f : 0.0f;
	band.gradient [ 2 ] = down ? 0.0f : width * 0.5f;
	band.gradient [ 3 ] = down ? height * 0.5f : 0.0f;
	graphics::canvas_shape ( paint, band );

}

void workshop::views_picker_square ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	const color_picking& state = *static_cast < const color_picking* > ( given );
	float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	float pure [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
	float black [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	picking_to_rgb ( state.hue, 1.0f, 1.0f, pure );
	views_picker_band ( paint, x, y, width, height, white, pure, false );
	views_picker_band ( paint, x, y, width, height, clear, black, true );
	graphics::canvas_frame ( paint, x, y, width, height, 0.0f, 1.0f, state.edge );

	float mark_x = stock::clamp ( x + state.saturation * width, x + PICKER_MARK + 1.0f, x + width - PICKER_MARK - 1.0f );
	float mark_y = stock::clamp ( y + ( 1.0f - state.value ) * height, y + PICKER_MARK + 1.0f, y + height - PICKER_MARK - 1.0f );

	graphics::canvas_frame ( paint, mark_x - PICKER_MARK - 1.0f, mark_y - PICKER_MARK - 1.0f, PICKER_MARK * 2.0f + 2.0f, PICKER_MARK * 2.0f + 2.0f, PICKER_MARK + 1.0f, 1.0f, black );
	graphics::canvas_frame ( paint, mark_x - PICKER_MARK, mark_y - PICKER_MARK, PICKER_MARK * 2.0f, PICKER_MARK * 2.0f, PICKER_MARK, 1.5f, white );

}

void workshop::views_picker_hue ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	const color_picking& state = *static_cast < const color_picking* > ( given );
	float band = height / PICKER_HUES;

	for ( int32_t j = 0; j < PICKER_HUES; j++ ) {

		float from [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		float to [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		float top = y + static_cast < float > ( j ) * band;

		picking_to_rgb ( static_cast < float > ( j ) / PICKER_HUES, 1.0f, 1.0f, from );
		picking_to_rgb ( static_cast < float > ( j + 1 ) / PICKER_HUES, 1.0f, 1.0f, to );
		views_picker_band ( paint, x, top, width, j + 1 < PICKER_HUES ? band + 1.0f : band, from, to, true );

	}

	graphics::canvas_frame ( paint, x, y, width, height, 0.0f, 1.0f, state.edge );

	float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

	graphics::canvas_frame ( paint, x, stock::clamp ( y + state.hue * height - 2.0f, y, y + height - 4.0f ), width, 4.0f, 1.0f, 1.5f, white );

}

void workshop::views_picker_alpha ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	const color_picking& state = *static_cast < const color_picking* > ( given );
	float half = width * 0.5f;
	float light [ 4 ] = { 0.8f, 0.8f, 0.8f, 1.0f };
	float gray [ 4 ] = { 0.5f, 0.5f, 0.5f, 1.0f };
	float seen [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	float gone [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
	int32_t rows = static_cast < int32_t > ( stock::ceil ( height / stock::max ( half, 1.0f ) ) );

	for ( int32_t j = 0; j < rows; j++ ) {

		float top = y + static_cast < float > ( j ) * half;
		float tall = stock::min ( half, y + height - top );

		graphics::canvas_rectangle ( paint, x, top, half, tall, j % 2 == 0 ? light : gray );
		graphics::canvas_rectangle ( paint, x + half, top, width - half, tall, j % 2 == 0 ? gray : light );

	}

	picking_to_rgb ( state.hue, state.saturation, state.value, seen );

	for ( int32_t i = 0; i < 3; i++ )
		gone [ i ] = seen [ i ];

	views_picker_band ( paint, x, y, width, height, seen, gone, true );
	graphics::canvas_frame ( paint, x, y, width, height, 0.0f, 1.0f, state.edge );

	float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

	graphics::canvas_frame ( paint, x, stock::clamp ( y + ( 1.0f - state.alpha ) * height - 2.0f, y, y + height - 4.0f ), width, 4.0f, 1.0f, 1.5f, white );

}

int32_t workshop::views_picker_place ( shell& made, int32_t at, float width, float height ) {

	made.ui.nodes [ at ].grow = 0.0f;
	made.ui.nodes [ at ].want_width = width;
	made.ui.nodes [ at ].want_height = height;

	return at;

}

bool workshop::views_picker_inside ( const gui::context& ui, int32_t at ) {

	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ at ].id );

	return before && ui.pointer.x >= before->x && ui.pointer.x < before->x + before->width && ui.pointer.y >= before->y && ui.pointer.y < before->y + before->height;

}

bool workshop::views_picker_hex ( shell& made, double* rgba ) {

	gui::context& ui = made.ui;
	color_picking& state = made.picking;
	double scale = stock::exp2 ( static_cast < double > ( state.intensity ) );
	double base [ 4 ] = { rgba [ 0 ] / scale, rgba [ 1 ] / scale, rgba [ 2 ] / scale, rgba [ 3 ] };
	stock::text hex = picking_hex ( base );
	stock::text typed;
	bool changed = false;

	gui::label ( ui, "Hex", gui::tone::TEXT_DIM );

	int32_t field = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "picker hex", hex.get ( ), typed ) ) && !( typed == hex ) ) {

		double read [ 4 ] = { };

		if ( !picking_read_hex ( typed, read ) ) {

			shell_say ( made, "a color is written #RRGGBB or #RRGGBBAA" );
			made.status_wrong = true;

		} else if ( !( picking_hex ( read ) == hex ) ) {

			float rgb [ 3 ] = { static_cast < float > ( read [ 0 ] ), static_cast < float > ( read [ 1 ] ), static_cast < float > ( read [ 2 ] ) };

			picking_from_rgb ( rgb, state );
			state.alpha = static_cast < float > ( read [ 3 ] );
			picking_to_rgba ( state, rgba );
			picking_keep ( state, rgba );
			changed = true;

		}

	}

	gui::field_hint ( ui, field, "#RRGGBBAA" );

	return changed;

}

void workshop::views_picker_drag ( color_picking& state, const gui::node& held, float x, float y ) {

	float across = stock::clamp ( ( x - held.x ) / stock::max ( held.width, 1.0f ), 0.0f, 1.0f );
	float down = stock::clamp ( ( y - held.y ) / stock::max ( held.height, 1.0f ), 0.0f, 1.0f );

	if ( state.active == PICKING_SQUARE ) {

		state.saturation = across;
		state.value = 1.0f - down;

	} else if ( state.active == PICKING_HUE ) {

		state.hue = down;

	} else {

		state.alpha = 1.0f - down;

	}

}

int32_t workshop::views_picker ( shell& made, double* rgba ) {

	gui::context& ui = made.ui;
	color_picking& state = made.picking;
	bool started = ui.pointer.down && !ui.was_down;
	bool ended = !ui.pointer.down && ui.was_down;
	int32_t result = PICKER_NONE;

	if ( state.active == PICKING_NONE && !picking_kept ( state, rgba ) ) {

		picking_from_rgba ( rgba, state );
		picking_keep ( state, rgba );

	}

	const float* edge = gui::style_color ( made.look, gui::tone::BORDER );

	for ( int32_t i = 0; i < 4; i++ )
		state.edge [ i ] = edge [ i ];

	int32_t above = gui::space ( ui, "picker above", 0.0f );

	ui.nodes [ above ].want_height = made.look.space_small;
	gui::row ( ui, "picker", made.look.space );

	int32_t lead = gui::space ( ui, "picker lead", 0.0f );
	int32_t parts [ 3 ] = { PICKING_SQUARE, PICKING_HUE, PICKING_ALPHA };
	int32_t nodes [ 3 ] = { };

	ui.nodes [ lead ].want_width = stock::max ( PAINT_ARROW + made.look.space_small - made.look.space, 0.0f );
	nodes [ 0 ] = views_picker_place ( made, gui::viewport ( ui, "picker square", views_picker_square, &state ), PICKER_SQUARE, PICKER_SQUARE );
	nodes [ 1 ] = views_picker_place ( made, gui::viewport ( ui, "picker hue", views_picker_hue, &state ), PICKER_STRIP, PICKER_SQUARE );
	nodes [ 2 ] = views_picker_place ( made, gui::viewport ( ui, "picker alpha", views_picker_alpha, &state ), PICKER_STRIP, PICKER_SQUARE );

	int32_t side = gui::column ( ui, "picker side", made.look.space_small );

	gui::grow ( ui, side, 1.0f );

	if ( views_picker_hex ( made, rgba ) )
		result = PICKER_DONE;

	gui::label ( ui, "Intensity", gui::tone::TEXT_DIM );

	int32_t number = ui.nodes.count ( );
	double stops = static_cast < double > ( state.intensity );
	double changed = stops;
	int32_t moved = gui::number ( ui, "picker intensity", stock::writer ( ).fixed ( stops, 2 ).take ( ).get ( ), stops, PICKER_STEP, changed );

	if ( ui.nodes [ number ].hovered && !ui.nodes [ number ].focused )
		made.cursor = SHELL_CURSOR_ACROSS;

	float shade [ 4 ] = { static_cast < float > ( rgba [ 0 ] ), static_cast < float > ( rgba [ 1 ] ), static_cast < float > ( rgba [ 2 ] ), static_cast < float > ( rgba [ 3 ] ) };

	gui::swatch ( ui, "picker preview", shade, PICKER_PREVIEW );
	gui::end ( ui );
	gui::end ( ui );

	if ( moved == NUMBER_WRONG ) {

		shell_say ( made, stock::writer ( ).add ( "intensity is a number of stops from 0 to " ).number ( static_cast < int32_t > ( PICKING_STOPS_MOST ) ).get ( ) );
		made.status_wrong = true;

	} else if ( moved != NUMBER_NONE ) {

		state.intensity = stock::clamp ( static_cast < float > ( changed ), 0.0f, PICKING_STOPS_MOST );
		state.active = moved == NUMBER_DRAGGING ? PICKING_INTENSITY : PICKING_NONE;
		picking_to_rgba ( state, rgba );
		picking_keep ( state, rgba );

		return moved == NUMBER_DRAGGING ? PICKER_DRAGGING : PICKER_DONE;

	}

	if ( state.active == PICKING_INTENSITY && !ui.pointer.down )
		state.active = PICKING_NONE;

	for ( int32_t k = 0; k < 3 && started; k++ )
		if ( views_picker_inside ( ui, nodes [ k ] ) )
			state.active = parts [ k ];

	if ( state.active == PICKING_NONE || state.active == PICKING_INTENSITY )
		return result;

	const gui::node* held = gui::nodes_before ( ui, ui.nodes [ nodes [ state.active - 1 ] ].id );

	if ( !held || ( !ui.pointer.down && !ended ) ) {

		state.active = PICKING_NONE;

		return result;

	}

	views_picker_drag ( state, *held, ui.pointer.x, ui.pointer.y );
	picking_to_rgba ( state, rgba );
	picking_keep ( state, rgba );
	result = ended ? PICKER_DONE : PICKER_DRAGGING;

	if ( ended )
		state.active = PICKING_NONE;

	return result;

}