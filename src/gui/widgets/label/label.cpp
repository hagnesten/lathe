#include "gui/widgets/label/label.h"
#include "gui/languages/phrases/phrases.h"
#include "gui/layout/layout.h"
#include "fonts/text/layout/layout.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"

int32_t gui::label ( context& ui, const char* words, tone ink, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::TEXT, words, index );

	ui.nodes [ at ].words = stock::text ( words ? phrases_say ( ui.phrases, words ) : "" );
	ui.nodes [ at ].ink = ink;

	return at;

}

int32_t gui::label_name ( context& ui, const char* name, tone ink, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::TEXT, name, index );

	ui.nodes [ at ].words = stock::text ( name ? name : "" );
	ui.nodes [ at ].ink = ink;

	return at;

}

stock::text gui::label_lines ( const context& ui, const stock::text& words, float room, float text_size, const fonts::face* font ) {

	float size = text_size > 0.0f ? text_size : ui.look ? ui.look->text : 16.0f;
	float width = 0.0f;
	float tall = 0.0f;
	int32_t from = 0;
	int32_t last = 0;
	int32_t at = 0;
	stock::list < uint32_t > codes;
	stock::list < stock::wrap_place > places;
	stock::writer out;

	fonts::layout_codes ( words.get ( ), words.size ( ), codes );
	stock::wrapping_find ( codes.data ( ), codes.count ( ), places );

	for ( int32_t i = 0; i <= codes.count ( ); i++ ) {

		stock::wrap_place place = i < codes.count ( ) ? places [ i ] : stock::wrap_place::MAY;

		if ( i > 0 && place != stock::wrap_place::NEVER ) {

			layout_text ( ui, label_line ( words, from, at ).get ( ), size, width, tall, font );

			if ( width > room + 0.5f && last > from ) {

				out.add ( label_line ( words, from, last ) ).letter ( '\n' );
				from = last;

			}

			last = at;

		}

		if ( i > 0 && place == stock::wrap_place::MUST ) {

			out.add ( label_line ( words, from, at ) ).letter ( '\n' );
			from = at;

		}

		uint32_t code = 0;

		if ( i < codes.count ( ) )
			at += stock::utf8_read ( words.get ( ) + at, words.size ( ) - at, code );

	}

	return out.add ( words.part ( from, words.size ( ) - from ) ).take ( );

}

stock::text gui::label_line ( const stock::text& words, int32_t from, int32_t to ) {

	while ( to > from && ( words [ to - 1 ] == ' ' || words [ to - 1 ] == '\n' || words [ to - 1 ] == '\r' ) )
		to--;

	return words.part ( from, to - from );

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