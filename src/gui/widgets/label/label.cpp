#include "gui/widgets/label/label.h"

int32_t gui::label ( context& ui, const char* words, tone ink, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::TEXT, words, index );

	ui.nodes [ at ].words = stock::text ( words ? words : "" );
	ui.nodes [ at ].ink = ink;

	return at;

}

void gui::keep_end ( context& ui, int32_t at ) {

	if ( at >= 0 && at < ui.nodes.count ( ) )
		ui.nodes [ at ].cut_start = true;

}

void gui::keep_start ( context& ui, int32_t at ) {

	if ( at >= 0 && at < ui.nodes.count ( ) )
		ui.nodes [ at ].cut_end = true;

}