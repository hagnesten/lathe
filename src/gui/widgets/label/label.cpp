#include "gui/widgets/label/label.h"
#include "gui/layout/layout.h"
#include "stock/strings/writer/writer.h"

int32_t gui::label ( context& ui, const char* words, tone ink, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::TEXT, words, index );

	ui.nodes [ at ].words = stock::text ( words ? words : "" );
	ui.nodes [ at ].ink = ink;

	return at;

}

stock::text gui::label_lines ( const context& ui, const stock::text& words, float room ) {

	float size = ui.look ? ui.look->text : 16.0f;
	float width = 0.0f;
	float tall = 0.0f;
	int32_t from = 0;
	int32_t space = 0;
	stock::writer out;

	for ( int32_t i = 1; i <= words.size ( ); i++ ) {

		if ( i < words.size ( ) && words [ i ] != ' ' )
			continue;

		layout_text ( ui, words.part ( from, i - from ).get ( ), size, width, tall );

		if ( width > room + 0.5f && space > from ) {

			out.add ( words.part ( from, space - from ) ).letter ( '\n' );
			from = space + 1;

		}

		space = i;

	}

	return out.add ( words.part ( from, words.size ( ) - from ) ).take ( );

}

int32_t gui::paragraph ( context& ui, const char* words, tone ink ) {

	int32_t at = label ( ui, words, ink );
	const node* before = nodes_before ( ui, ui.nodes [ at ].id );

	if ( before )
		ui.nodes [ at ].words = label_lines ( ui, ui.nodes [ at ].words, before->width );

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