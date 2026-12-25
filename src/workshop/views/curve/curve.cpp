#include "workshop/views/curve/curve.h"
#include "workshop/views/picker/picker.h"
#include "workshop/views/inspector/inspector.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/number/number.h"
#include "gui/widgets/viewport/viewport.h"
#include "gui/paint/paint.h"
#include "gui/style/style.h"
#include "graphics/canvas/canvas.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

float workshop::curve_box::across ( float at ) const {

	return x + stock::saturate ( at ) * width;

}

float workshop::curve_box::down ( float level ) const {

	return y + ( 1.0f - stock::saturate ( ( level - bottom ) / ( top - bottom ) ) ) * height;

}

float workshop::curve_box::level ( float down ) const {

	return bottom + stock::saturate ( 1.0f - ( down - y ) / height ) * ( top - bottom );

}

workshop::curve_box workshop::views_curve_box ( const world::curve& from, float x, float y, float width, float height ) {

	curve_box made;

	made.x = x + CURVE_INSET;
	made.y = y + CURVE_INSET;
	made.width = stock::max ( width - CURVE_INSET * 2.0f, 1.0f );
	made.height = stock::max ( height - CURVE_INSET * 2.0f, 1.0f );
	made.top = bending_top ( from );
	made.bottom = bending_bottom ( from );

	return made;

}

void workshop::views_curve_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	const curve_seen& seen = *static_cast < const curve_seen* > ( given );
	curve_box box = views_curve_box ( seen.shown, x, y, width, height );

	box.top = seen.top;
	box.bottom = seen.bottom;

	graphics::canvas_rounded ( paint, x, y, width, height, 4.0f, seen.back );

	for ( int32_t i = 0; !seen.small && i <= CURVE_LINES; i++ ) {

		float share = static_cast < float > ( i ) / CURVE_LINES;

		graphics::canvas_rectangle ( paint, stock::round ( box.x + share * box.width ), box.y, 1.0f, box.height, seen.grid );
		graphics::canvas_rectangle ( paint, box.x, stock::round ( box.y + share * box.height ), box.width, 1.0f, seen.grid );

	}

	if ( box.bottom < 0.0f )
		graphics::canvas_rectangle ( paint, box.x, stock::round ( box.down ( 0.0f ) ), box.width, 1.0f, seen.edge );

	float last = box.down ( world::curve_sample ( seen.shown, 0.0f ) );

	for ( int32_t i = 1; ( !seen.small || seen.shown.keys > 0 ) && i <= CURVE_STEPS; i++ ) {

		float at = static_cast < float > ( i ) / CURVE_STEPS;
		float next = box.down ( world::curve_sample ( seen.shown, at ) );

		graphics::canvas_line ( paint, box.across ( at - 1.0f / CURVE_STEPS ), last, box.across ( at ), next, 1.5f, seen.line );
		last = next;

	}

	for ( int32_t i = 0; !seen.small && i < world::curve_count ( seen.shown ); i++ ) {

		float across = box.across ( seen.shown.at [ i ] );
		float down = box.down ( seen.shown.level [ i ] );

		graphics::canvas_circle ( paint, across, down, CURVE_POINT, i == seen.selected ? seen.mark : seen.line );

		if ( i != seen.selected )
			graphics::canvas_circle ( paint, across, down, CURVE_POINT - 1.5f, seen.back );

	}

	graphics::canvas_frame ( paint, x, y, width, height, 4.0f, 1.0f, seen.edge );

}

int32_t workshop::views_curve_shown ( shell& made, const world::curve& shown, int32_t selected ) {

	gui::context& ui = made.ui;
	curve_editing& state = made.bending;
	curve_seen& seen = state.seen [ state.seen_count < BENDING_SEEN ? state.seen_count++ : BENDING_SEEN - 1 ];

	seen.shown = shown;
	seen.selected = selected;
	seen.small = false;
	seen.top = selected >= 0 && state.dragging >= 0 ? state.top : bending_top ( shown );
	seen.bottom = selected >= 0 && state.dragging >= 0 ? state.bottom : bending_bottom ( shown );
	stock::bytes_copy ( seen.edge, gui::style_color ( made.look, gui::tone::BORDER ), 16 );
	stock::bytes_copy ( seen.back, gui::style_color ( made.look, gui::tone::BACKGROUND ), 16 );
	stock::bytes_copy ( seen.grid, gui::style_color ( made.look, gui::tone::RAISED ), 16 );
	stock::bytes_copy ( seen.line, gui::style_color ( made.look, gui::tone::TEXT_DIM ), 16 );
	stock::bytes_copy ( seen.mark, gui::style_color ( made.look, gui::tone::ACCENT ), 16 );

	int32_t graph = gui::viewport ( ui, "curve", views_curve_draw, &seen );

	ui.nodes [ graph ].want_height = CURVE_TALL;

	return graph;

}

int32_t workshop::views_curve_small ( shell& made, const world::curve& shown, bool open ) {

	int32_t graph = views_curve_shown ( made, shown, -1 );
	curve_seen& seen = *static_cast < curve_seen* > ( made.ui.nodes [ graph ].given );

	seen.small = true;

	if ( open )
		stock::bytes_copy ( seen.edge, gui::style_color ( made.look, gui::tone::ACCENT ), 16 );

	return graph;

}

int32_t workshop::views_curve_nearest ( const world::curve& from, const curve_box& box, float x, float y ) {

	int32_t best = -1;
	float closest = CURVE_REACH * CURVE_REACH;

	for ( int32_t i = 0; i < world::curve_count ( from ); i++ ) {

		float across = box.across ( from.at [ i ] ) - x;
		float down = box.down ( from.level [ i ] ) - y;
		float apart = across * across + down * down;

		if ( apart > closest )
			continue;

		best = i;
		closest = apart;

	}

	return best;

}

int32_t workshop::views_curve_graph ( shell& made, const char* key, world::curve& edited ) {

	gui::context& ui = made.ui;
	curve_editing& state = made.bending;
	stock::text whose = views_inspector_picking ( made, key );
	bool mine = state.key == whose;
	int32_t graph = views_curve_shown ( made, edited, mine ? state.selected : -1 );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ graph ].id );

	if ( !before || before->width <= CURVE_INSET * 2.0f )
		return PICKER_NONE;

	curve_box box = views_curve_box ( edited, before->x, before->y, before->width, before->height );

	if ( mine && state.dragging >= 0 ) {

		box.top = state.top;
		box.bottom = state.bottom;

	}

	float x = ui.pointer.x;
	float y = ui.pointer.y;
	bool inside = x >= before->x && x < before->x + before->width && y >= before->y && y < before->y + before->height;
	float at = bending_round ( stock::saturate ( ( x - box.x ) / box.width ) );
	float level = bending_round ( box.level ( y ) );
	int32_t count = world::curve_count ( edited );

	if ( ui.pointer.down && !ui.was_down && inside ) {

		state.key = whose;
		state.moved = false;
		state.dragging = -1;

		if ( count == 0 ) {

			bending_start ( edited );
			state.selected = at < 0.5f ? 0 : 1;

			return PICKER_DONE;

		}

		int32_t near = views_curve_nearest ( edited, box, x, y );

		if ( near >= 0 ) {

			state.selected = near;
			state.dragging = near;
			state.top = box.top;
			state.bottom = box.bottom;

			return PICKER_NONE;

		}

		int32_t added = bending_add ( edited, at, level );

		if ( added < 0 ) {

			shell_say ( made, "a curve holds at most eight keys" );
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

	if ( !ui.pointer.down ) {

		bool moved = state.moved;

		if ( moved ) {

			edited.at [ state.dragging ] = at;
			edited.level [ state.dragging ] = level;

		}

		state.dragging = -1;
		state.moved = false;

		return moved ? PICKER_DONE : PICKER_NONE;

	}

	if ( edited.at [ state.dragging ] == at && edited.level [ state.dragging ] == level )
		return PICKER_NONE;

	edited.at [ state.dragging ] = at;
	edited.level [ state.dragging ] = level;
	state.moved = true;

	return PICKER_DRAGGING;

}

int32_t workshop::views_curve_key ( shell& made, const char* key, world::curve& edited, bool led ) {

	gui::context& ui = made.ui;
	curve_editing& state = made.bending;
	int32_t count = world::curve_count ( edited );
	int32_t index = state.selected;

	if ( !( state.key == views_inspector_picking ( made, key ) ) || index < 0 || index >= count )
		return PICKER_NONE;

	const char* names [ 2 ] = { "Across", "Level" };
	const char* keys [ 2 ] = { "curve across", "curve level" };
	float* values [ 2 ] = { edited.at + index, edited.level + index };
	int32_t result = PICKER_NONE;

	gui::align ( ui, gui::row ( ui, "curve key", made.look.space ), gui::node_align::CENTER );

	if ( led ) {

		int32_t lead = gui::space ( ui, "curve lead", 0.0f );

		ui.nodes [ lead ].want_width = stock::max ( PAINT_ARROW + made.look.space_small - made.look.space, 0.0f );

	}

	for ( int32_t i = 0; i < 2; i++ ) {

		gui::label ( ui, names [ i ], gui::tone::TEXT_DIM );

		int32_t place = ui.nodes.count ( );
		double value = stock::round ( static_cast < double > ( *values [ i ] ) * 1000.0 ) / 1000.0;
		double changed = value;
		int32_t moved = gui::number ( ui, keys [ i ], stock::text ( stock::writer ( ).real ( value ).get ( ) ).get ( ), value, INSPECTOR_STEP, changed );

		gui::grow ( ui, place, 1.0f );

		if ( ui.nodes [ place ].hovered && !ui.nodes [ place ].focused )
			made.cursor = SHELL_CURSOR_ACROSS;

		if ( moved == NUMBER_WRONG ) {

			shell_say ( made, "a key of a curve is two numbers" );
			made.status_wrong = true;

		} else if ( moved != NUMBER_NONE ) {

			*values [ i ] = i == 0 ? stock::saturate ( static_cast < float > ( changed ) ) : static_cast < float > ( changed );
			result = moved == NUMBER_DRAGGING ? PICKER_DRAGGING : PICKER_DONE;

		}

	}

	bool removing = gui::button ( ui, "Remove key" );

	gui::end ( ui );

	if ( !removing )
		return result;

	bending_remove ( edited, index );
	state.selected = stock::min ( index, world::curve_count ( edited ) - 1 );

	return PICKER_DONE;

}