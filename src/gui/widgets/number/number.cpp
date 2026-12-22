#include "gui/widgets/number/number.h"
#include "gui/widgets/field/field.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/numbers/reckoning/reckoning.h"
#include "stock/math/scalar/scalar.h"

int32_t gui::number ( context& ui, const char* key, const char* shown, double value, double step, double& out, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::FIELD, key, index );
	node& one = ui.nodes [ at ];
	bool started = ui.pointer.down && !ui.was_down;
	bool ended = !ui.pointer.down && ui.was_down;
	int32_t result = NUMBER_NONE;

	one.numeric = true;
	one.padding = ui.look ? ui.look->space_small : 4.0f;
	one.inset = one.padding;
	one.want_height = ui.look ? ui.look->control_height : 28.0f;

	if ( ui.focus == one.id ) {

		bool committed = false;

		field_fresh ( ui, one.id );

		if ( started && !one.hovered ) {

			committed = true;
			ui.focus = 0;

		} else if ( ui.keys.escape ) {

			ui.focus = 0;

		} else {

			field_edit ( ui );

			if ( ui.keys.enter ) {

				committed = true;
				ui.focus = 0;

			}

		}

		if ( committed )
			result = number_reckon ( ui.editing, value, out ) ? NUMBER_DONE : NUMBER_WRONG;

	} else {

		if ( started && one.hovered ) {

			ui.active = one.id;
			ui.drag_from_x = ui.pointer.x;
			ui.drag_value = value;
			ui.dragging = false;

		}

		float moved = ui.pointer.x - ui.drag_from_x;

		if ( ui.active == one.id && ui.pointer.down ) {

			if ( !ui.dragging && stock::abs ( moved ) >= NUMBER_DRAG_START )
				ui.dragging = true;

			if ( ui.dragging ) {

				out = ui.drag_value + static_cast < double > ( stock::round ( moved ) ) * step;
				result = NUMBER_DRAGGING;

			}

		}

		if ( ended && ui.active == one.id ) {

			if ( ui.dragging ) {

				out = ui.drag_value + static_cast < double > ( stock::round ( moved ) ) * step;
				result = NUMBER_DONE;

			} else if ( one.hovered ) {

				ui.focus = one.id;
				ui.editing = stock::text ( shown ? shown : "" );
				ui.caret = ui.editing.size ( );
				ui.anchor = -1;

			}

			ui.dragging = false;

		}

	}

	one.pressed = ui.active == one.id && ui.pointer.down;
	one.focused = ui.focus == one.id;
	one.words = one.focused ? ui.editing : stock::text ( shown ? shown : "" );
	one.caret = ui.caret;
	one.anchor = one.focused ? ui.anchor : -1;

	return result;

}

bool gui::number_reckon ( const stock::text& words, double current, double& out ) {

	stock::text why;

	if ( number_read ( words, out ) )
		return true;

	return stock::reckon ( words.get ( ), words.size ( ), current, out, why );

}

bool gui::number_read ( const stock::text& words, double& out ) {

	int32_t from = 0;
	int32_t until = words.size ( );

	while ( from < until && words [ from ] == ' ' )
		from++;

	while ( until > from && words [ until - 1 ] == ' ' )
		until--;

	if ( until <= from )
		return false;

	double value = 0.0;
	stock::scanned read = stock::scan_real ( words.get ( ) + from, until - from, value );

	if ( !read.fine || read.used != until - from )
		return false;

	out = value;

	return true;

}