#include "gui/widgets/label/label.h"

int32_t gui::label ( context& ui, const char* words, tone ink, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::TEXT, words, index );

	ui.nodes [ at ].words = stock::text ( words ? words : "" );
	ui.nodes [ at ].ink = ink;

	return at;

}