#include "gui/widgets/tree/tree.h"

int32_t gui::tree_row ( context& ui, const char* words, glyph shape, int32_t depth, int32_t fold, bool selected, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::SELECTABLE, words, index );
	node& one = ui.nodes [ at ];
	const node* before = nodes_before ( ui, one.id );
	bool started = ui.pointer.down && !ui.was_down;
	float lead = static_cast < float > ( depth ) * TREE_INDENT;

	one.words = stock::text ( words ? words : "" );
	one.selected = selected;
	one.ink = tone::TEXT;
	one.padding = ui.look ? ui.look->space_small : 4.0f;
	one.inset = lead + TREE_FOLD;
	one.left_inset = true;
	one.want_height = TREE_ROW;
	one.iconic = true;
	one.shape = shape;
	one.icon_ink = tone::TEXT_DIM;
	one.fold = fold;
	one.fold_at = lead;
	one.cut_end = true;

	if ( before && fold != TREE_LEAF && one.hovered ) {

		float from = before->x + before->padding + lead;

		if ( ui.pointer.x >= from && ui.pointer.x < from + TREE_FOLD ) {

			one.pressed = false;

			return started ? TREE_FOLDED : TREE_NONE;

		}

	}

	return nodes_press ( ui, at ) ? TREE_PICKED : TREE_NONE;

}

float gui::tree_lead ( int32_t depth ) {

	return static_cast < float > ( depth ) * TREE_INDENT + TREE_FOLD;

}