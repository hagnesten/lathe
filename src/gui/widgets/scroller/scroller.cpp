#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/boxes/boxes.h"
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