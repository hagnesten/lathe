#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/boxes/boxes.h"

int32_t gui::scroller ( context& ui, const char* key, float gap, float padding, int32_t index ) {

	int32_t at = column ( ui, key, gap, padding, index );
	node& one = ui.nodes [ at ];
	const node* before = nodes_before ( ui, one.id );

	one.scrolls = true;
	one.grow = 1.0f;

	if ( !before )
		return at;

	one.scroll = before->scroll;
	one.content = before->content;

	if ( one.hovered && ui.pointer.wheel != 0.0f && !ui.wheel_used ) {

		one.scroll -= ui.pointer.wheel * SCROLLER_STEP;
		ui.wheel_used = true;

	}

	return at;

}