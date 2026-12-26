#include "gui/game/lengthy/lengthy.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/scroller/scroller.h"
#include "stock/math/scalar/scalar.h"

int32_t gui::lengthy_begin ( stage& on, const lathe::ui_item& item, const char* key, lathe::ui_result& out ) {

	context& ui = on.ui;
	int32_t count = stock::max ( item.edit_size, 0 );
	int32_t across = stock::max ( static_cast < int32_t > ( item.value ), 1 );
	stage_long made;
	int32_t last = 0;

	made.list = scroller ( ui, key, 0.0f, 0.0f, item.index );
	made.height = stock::max ( stage_length ( on, item.height ), 1.0f );
	made.rows = count / across + ( count % across != 0 ? 1 : 0 );

	int32_t first = scroller_rows_begin ( ui, made.list, made.rows, made.height, last );

	made.last = last;
	out.first = stock::min ( first * across, count );
	out.last = static_cast < int32_t > ( stock::min ( static_cast < int64_t > ( last ) * across, static_cast < int64_t > ( count ) ) );

	if ( item.value >= 1.0f ) {

		made.inner = grid ( ui, "cells", 0.0f, made.height, 0.0f );
		ui.nodes [ made.inner ].columns = across;

	}

	on.lengthy.push ( made );

	return made.list;

}

void gui::lengthy_close ( stage& on ) {

	if ( on.lengthy.empty ( ) )
		return;

	context& ui = on.ui;
	stage_long made = on.lengthy.back ( );
	int32_t open = ui.open.back ( );

	if ( open != made.list && open != made.inner )
		return;

	on.lengthy.pop ( );

	if ( made.inner != NODES_NONE )
		nodes_pop ( ui );

	ui.nodes [ made.list ].gap = 0.0f;
	scroller_rows_end ( ui, made.rows, made.height, made.last );

}

void gui::lengthy_reveal ( context& ui, uint64_t id ) {

	const node* found = nodes_find ( ui, id );

	if ( !found )
		return;

	float top = found->y;
	float height = found->height;

	for ( int32_t at = found->parent; at != NODES_NONE; at = ui.nodes [ at ].parent ) {

		node& one = ui.nodes [ at ];

		if ( !one.scrolls || one.axis == node_axis::ROW )
			continue;

		float above = one.y + one.padding - top;
		float below = top + height - ( one.y + one.height - one.padding );
		float move = above > 0.0f ? -above : below > 0.0f ? stock::min ( below, -above ) : 0.0f;

		one.scroll = stock::clamp ( one.scroll + move, 0.0f, scroller_hidden ( one ) );
		top -= move;

	}

}