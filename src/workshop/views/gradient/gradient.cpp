#include "workshop/views/gradient/gradient.h"
#include "workshop/views/picker/picker.h"
#include "workshop/views/inspector/inspector.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/number/number.h"
#include "gui/widgets/viewport/viewport.h"
#include "gui/paint/paint.h"
#include "gui/style/style.h"
#include "graphics/canvas/canvas.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_gradient_order ( const world::ramp& from, int32_t* order ) {

	int32_t count = world::ramp_count ( from );

	for ( int32_t i = 0; i < count; i++ )
		order [ i ] = i;

	for ( int32_t i = 1; i < count; i++ ) {

		int32_t moving = order [ i ];
		int32_t j = i - 1;

		while ( j >= 0 && from.at [ order [ j ] ] > from.at [ moving ] ) {

			order [ j + 1 ] = order [ j ];
			j--;

		}

		order [ j + 1 ] = moving;

	}

}

void workshop::views_gradient_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	const ramp_seen& seen = *static_cast < const ramp_seen* > ( given );
	const world::ramp& shown = seen.shown;
	float light [ 4 ] = { 0.8f, 0.8f, 0.8f, 1.0f };
	float gray [ 4 ] = { 0.5f, 0.5f, 0.5f, 1.0f };
	float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	float black [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	float tall = height - GRADIENT_PIN_TALL * 0.5f;
	int32_t columns = static_cast < int32_t > ( stock::ceil ( width / GRADIENT_CHECKER ) );
	int32_t rows = static_cast < int32_t > ( stock::ceil ( tall / GRADIENT_CHECKER ) );

	for ( int32_t i = 0; i < columns; i++ ) {

		for ( int32_t j = 0; j < rows; j++ ) {

			float left = x + static_cast < float > ( i ) * GRADIENT_CHECKER;
			float top = y + static_cast < float > ( j ) * GRADIENT_CHECKER;

			graphics::canvas_rectangle ( paint, left, top, stock::min ( GRADIENT_CHECKER, x + width - left ), stock::min ( GRADIENT_CHECKER, y + tall - top ), ( i + j ) % 2 == 0 ? light : gray );

		}

	}

	int32_t count = world::ramp_count ( shown );
	int32_t order [ TYPES_GRADIENT_KEYS ] = { };

	views_gradient_order ( shown, order );

	if ( count == 0 ) {

		graphics::canvas_rectangle ( paint, x, y, width, tall, white );

	} else {

		const float* first = shown.colors [ order [ 0 ] ];
		const float* last = shown.colors [ order [ count - 1 ] ];
		float from = x + stock::clamp ( shown.at [ order [ 0 ] ], 0.0f, 1.0f ) * width;
		float to = x + stock::clamp ( shown.at [ order [ count - 1 ] ], 0.0f, 1.0f ) * width;

		if ( from > x )
			graphics::canvas_rectangle ( paint, x, y, from - x + 0.5f, tall, first );

		for ( int32_t k = 0; k + 1 < count; k++ ) {

			float left = x + stock::clamp ( shown.at [ order [ k ] ], 0.0f, 1.0f ) * width;
			float right = x + stock::clamp ( shown.at [ order [ k + 1 ] ], 0.0f, 1.0f ) * width;

			if ( right > left )
				views_picker_band ( paint, left, y, right - left + 0.5f, tall, shown.colors [ order [ k ] ], shown.colors [ order [ k + 1 ] ], false );

		}

		if ( to < x + width )
			graphics::canvas_rectangle ( paint, to, y, x + width - to, tall, last );

	}

	graphics::canvas_frame ( paint, x, y, width, tall, 0.0f, 1.0f, seen.edge );

	for ( int32_t k = 0; k < count; k++ ) {

		int32_t i = order [ k ];
		float middle = x + stock::clamp ( shown.at [ i ], 0.0f, 1.0f ) * width;
		float left = stock::clamp ( middle - GRADIENT_PIN, x, x + width - GRADIENT_PIN * 2.0f );
		float top = y + height - GRADIENT_PIN_TALL;
		float fill [ 4 ] = { shown.colors [ i ] [ 0 ], shown.colors [ i ] [ 1 ], shown.colors [ i ] [ 2 ], 1.0f };
		bool picked = i == seen.selected;

		graphics::canvas_rounded ( paint, left, top, GRADIENT_PIN * 2.0f, GRADIENT_PIN_TALL, 2.0f, fill );
		graphics::canvas_frame ( paint, left, top, GRADIENT_PIN * 2.0f, GRADIENT_PIN_TALL, 2.0f, 1.0f, black );
		graphics::canvas_frame ( paint, left + 1.0f, top + 1.0f, GRADIENT_PIN * 2.0f - 2.0f, GRADIENT_PIN_TALL - 2.0f, 1.5f, picked ? 2.0f : 1.0f, picked ? seen.mark : white );

	}

}

int32_t workshop::views_gradient_shown ( shell& made, const world::ramp& shown, int32_t selected ) {

	gui::context& ui = made.ui;
	ramp_editing& state = made.ramping;
	ramp_seen& seen = state.seen [ state.seen_count < RAMPING_SEEN ? state.seen_count++ : RAMPING_SEEN - 1 ];
	const float* edge = gui::style_color ( made.look, gui::tone::BORDER );
	const float* mark = gui::style_color ( made.look, gui::tone::ACCENT );

	seen.shown = shown;
	seen.selected = selected;

	for ( int32_t i = 0; i < 4; i++ ) {

		seen.edge [ i ] = edge [ i ];
		seen.mark [ i ] = mark [ i ];

	}

	int32_t bar = gui::viewport ( ui, "gradient", views_gradient_draw, &seen );

	ui.nodes [ bar ].want_height = GRADIENT_BAR;

	return bar;

}

int32_t workshop::views_gradient_bar ( shell& made, const char* key, world::ramp& edited ) {

	gui::context& ui = made.ui;
	ramp_editing& state = made.ramping;
	stock::text whose = views_inspector_picking ( made, key );
	bool mine = state.key == whose;
	bool started = ui.pointer.down && !ui.was_down;
	int32_t bar = views_gradient_shown ( made, edited, mine ? state.selected : -1 );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ bar ].id );

	if ( !before || before->width <= GRADIENT_PIN * 2.0f )
		return PICKER_NONE;

	float at = stock::clamp ( ( ui.pointer.x - before->x ) / before->width, 0.0f, 1.0f );
	float reach = GRADIENT_REACH / before->width;
	bool inside = ui.pointer.x >= before->x && ui.pointer.x < before->x + before->width && ui.pointer.y >= before->y && ui.pointer.y < before->y + before->height;
	int32_t count = world::ramp_count ( edited );

	at = static_cast < float > ( stock::round ( static_cast < double > ( at ) * 10000.0 ) / 10000.0 );

	if ( inside && !ui.pointer.down && ramping_nearest ( edited, at, reach ) >= 0 )
		made.cursor = SHELL_CURSOR_ACROSS;

	if ( started && inside ) {

		state.key = whose;
		state.moved = false;
		state.dragging = -1;

		if ( count == 0 ) {

			ramping_start ( edited );
			state.selected = at < 0.5f ? 0 : 1;

			return PICKER_DONE;

		}

		int32_t near = ramping_nearest ( edited, at, reach );

		if ( near >= 0 ) {

			state.selected = near;
			state.dragging = near;

			return PICKER_NONE;

		}

		int32_t added = ramping_add ( edited, at );

		if ( added < 0 ) {

			shell_say ( made, "a gradient holds at most eight keys" );
			made.status_wrong = true;

			return PICKER_NONE;

		}

		state.selected = added;

		return PICKER_DONE;

	}

	if ( !mine || state.dragging < 0 )
		return PICKER_NONE;

	if ( state.dragging >= count ) {

		state.dragging = -1;

		return PICKER_NONE;

	}

	if ( ui.pointer.down ) {

		if ( edited.at [ state.dragging ] == at )
			return PICKER_NONE;

		edited.at [ state.dragging ] = at;
		state.moved = true;

		return PICKER_DRAGGING;

	}

	bool moved = state.moved;

	edited.at [ state.dragging ] = moved ? at : edited.at [ state.dragging ];
	state.dragging = -1;
	state.moved = false;

	return moved ? PICKER_DONE : PICKER_NONE;

}

int32_t workshop::views_gradient_key ( shell& made, const char* key, world::ramp& edited ) {

	gui::context& ui = made.ui;
	ramp_editing& state = made.ramping;
	stock::text whose = views_inspector_picking ( made, key );
	int32_t count = world::ramp_count ( edited );
	int32_t index = state.selected;
	int32_t result = PICKER_NONE;

	if ( !( state.key == whose ) || index < 0 || index >= count )
		return PICKER_NONE;

	stock::text picking ( stock::writer ( ).add ( whose ).letter ( '#' ).number ( index ).get ( ) );

	gui::align ( ui, gui::row ( ui, "gradient key", made.look.space ), gui::node_align::CENTER );

	int32_t lead = gui::space ( ui, "gradient lead", 0.0f );
	float shade [ 4 ] = { edited.colors [ index ] [ 0 ], edited.colors [ index ] [ 1 ], edited.colors [ index ] [ 2 ], edited.colors [ index ] [ 3 ] };

	ui.nodes [ lead ].want_width = stock::max ( PAINT_ARROW + made.look.space_small - made.look.space, 0.0f );
	gui::label ( ui, stock::text ( stock::writer ( ).add ( "Key " ).number ( index + 1 ).add ( " of " ).number ( count ).get ( ) ).get ( ), gui::tone::TEXT_DIM );

	int32_t swatch = gui::swatch ( ui, "gradient swatch", shade, CHECK_SIZE + 4.0f );

	if ( ui.pointer.down && !ui.was_down && ui.nodes [ swatch ].hovered )
		views_inspector_toggle_picker ( made, picking );

	gui::label ( ui, "Location %", gui::tone::TEXT_DIM );

	int32_t place = ui.nodes.count ( );
	double percent = stock::round ( static_cast < double > ( edited.at [ index ] ) * 1000.0 ) / 10.0;
	double changed = percent;
	int32_t moved = gui::number ( ui, "gradient location", stock::text ( stock::writer ( ).real ( percent ).get ( ) ).get ( ), percent, GRADIENT_STEP, changed );

	gui::grow ( ui, place, 1.0f );

	if ( ui.nodes [ place ].hovered && !ui.nodes [ place ].focused )
		made.cursor = SHELL_CURSOR_ACROSS;

	bool removing = gui::button ( ui, "Remove key" );

	gui::end ( ui );

	if ( moved == NUMBER_WRONG ) {

		shell_say ( made, "a key's location is a percent from 0 to 100" );
		made.status_wrong = true;

	} else if ( moved != NUMBER_NONE ) {

		edited.at [ index ] = static_cast < float > ( stock::clamp ( changed, 0.0, 100.0 ) / 100.0 );
		result = moved == NUMBER_DRAGGING ? PICKER_DRAGGING : PICKER_DONE;

	}

	if ( removing ) {

		ramping_remove ( edited, index );
		state.selected = world::ramp_count ( edited ) > 0 ? stock::min ( index, world::ramp_count ( edited ) - 1 ) : -1;
		made.picking.open = false;

		return PICKER_DONE;

	}

	if ( !made.picking.open || !( made.picking.key == picking ) )
		return result;

	double rgba [ 4 ] = { shade [ 0 ], shade [ 1 ], shade [ 2 ], shade [ 3 ] };
	int32_t picked = views_picker ( made, rgba );

	if ( picked == PICKER_NONE )
		return result;

	for ( int32_t c = 0; c < 4; c++ )
		edited.colors [ index ] [ c ] = static_cast < float > ( rgba [ c ] );

	return picked;

}