#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/layout/layout.h"
#include "stock/math/scalar/scalar.h"

int32_t gui::scroller ( context& ui, const char* key, float gap, float padding, int32_t index ) {

	int32_t at = column ( ui, key, gap, padding, index );

	ui.nodes [ at ].grow = 1.0f;
	scroller_turn ( ui, at, ui.pointer.shift ? 0.0f : ui.pointer.wheel );

	return at;

}

int32_t gui::scroller_across ( context& ui, const char* key, float gap, float padding, int32_t index ) {

	int32_t at = row ( ui, key, gap, padding, index );

	scroller_turn ( ui, at, ui.pointer.wheel - ui.pointer.wheel_across );

	return at;

}

void gui::scroller_turn ( context& ui, int32_t at, float notches ) {

	node& one = ui.nodes [ at ];
	const node* before = nodes_before ( ui, one.id );

	one.scrolls = true;

	if ( !before )
		return;

	bool over = scroller_hidden ( *before ) > 0.0f;

	one.scroll = before->scroll;
	one.content = before->content;
	one.bar_room = over && one.axis == node_axis::ROW;

	if ( !over || !one.hovered || notches == 0.0f || ui.wheel_used )
		return;

	one.scroll -= notches * SCROLLER_STEP;
	ui.wheel_used = true;

}

float gui::scroller_hidden ( const node& one ) {

	float room = one.axis == node_axis::ROW ? one.width - one.inset * 2.0f : one.height;

	return stock::max ( 0.0f, one.content - room + one.padding * 2.0f );

}

void gui::scroller_heading ( context& ui, int32_t at, int32_t last ) {

	const node* before = nodes_before ( ui, ui.nodes [ at ].id );

	if ( before && scroller_hidden ( *before ) > 0.0f )
		ui.nodes [ last ].want_width += LAYOUT_SCROLL_ROOM;

}

int32_t gui::scroller_rows_begin ( context& ui, int32_t at, int32_t count, float height, int32_t& last ) {

	const node* before = nodes_before ( ui, ui.nodes [ at ].id );
	float room = before && before->height > 0.0f ? before->height : height * SCROLLER_ROWS_FIRST;
	float hidden = stock::max ( 0.0f, static_cast < float > ( count ) * height - room );
	float from = stock::clamp ( ui.nodes [ at ].scroll, 0.0f, hidden );
	int32_t first = stock::clamp ( static_cast < int32_t > ( from / height ) - 1, 0, count );

	last = stock::min ( count, first + static_cast < int32_t > ( room / height ) + 4 );

	if ( first > 0 ) {

		int32_t above = row ( ui, "rows above" );

		size ( ui, above, 0.0f, static_cast < float > ( first ) * height );
		end ( ui );

	}

	return first;

}

void gui::scroller_rows_end ( context& ui, int32_t count, float height, int32_t last ) {

	if ( last >= count )
		return;

	int32_t below = row ( ui, "rows below" );

	size ( ui, below, 0.0f, static_cast < float > ( count - last ) * height );
	end ( ui );

}

void gui::scroller_reveal ( context& ui, int32_t at, int32_t row, float height ) {

	const node* before = nodes_before ( ui, ui.nodes [ at ].id );
	float room = before ? before->height : 0.0f;
	float top = static_cast < float > ( row ) * height;

	if ( top < ui.nodes [ at ].scroll )
		ui.nodes [ at ].scroll = top;
	else if ( top + height > ui.nodes [ at ].scroll + room )
		ui.nodes [ at ].scroll = top + height - room;

}