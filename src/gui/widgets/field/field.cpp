#include "gui/widgets/field/field.h"
#include "stock/strings/writer/writer.h"

bool gui::text_field ( context& ui, const char* key, const char* shown, stock::text& out, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::FIELD, key, index );
	node& one = ui.nodes [ at ];
	bool started = ui.pointer.down && !ui.was_down;
	bool committed = false;

	one.padding = ui.look ? ui.look->space : 8.0f;
	one.want_height = ui.look ? ui.look->control_height : 28.0f;

	if ( ui.focus == one.id ) {

		if ( started && !one.hovered ) {

			out = ui.editing;
			ui.focus = 0;
			committed = true;

		} else if ( ui.keys.escape ) {

			ui.focus = 0;

		} else {

			field_edit ( ui );

			if ( ui.keys.enter ) {

				out = ui.editing;
				ui.focus = 0;
				committed = true;

			}

		}

	} else if ( started && one.hovered ) {

		ui.focus = one.id;
		ui.editing = stock::text ( shown ? shown : "" );
		ui.caret = ui.editing.size ( );

	}

	one.focused = ui.focus == one.id;
	one.words = one.focused ? ui.editing : stock::text ( shown ? shown : "" );
	one.caret = ui.caret;

	return committed;

}

void gui::field_hint ( context& ui, int32_t at, const char* words ) {

	if ( at >= 0 && at < ui.nodes.count ( ) && ui.nodes [ at ].kind == node_kind::FIELD )
		ui.nodes [ at ].hint = stock::text ( words ? words : "" );

}

void gui::field_edit ( context& ui ) {

	stock::text& words = ui.editing;
	int32_t& caret = ui.caret;

	caret = caret < 0 ? 0 : caret > words.size ( ) ? words.size ( ) : caret;

	if ( ui.keys.backspace && caret > 0 ) {

		int32_t from = field_step_back ( words, caret );
		stock::writer kept;

		kept.add ( words.get ( ), from ).add ( words.get ( ) + caret, words.size ( ) - caret );
		words = stock::text ( kept.get ( ), kept.size ( ) );
		caret = from;

	}

	if ( ui.keys.erase && caret < words.size ( ) ) {

		int32_t to = field_step_on ( words, caret );
		stock::writer kept;

		kept.add ( words.get ( ), caret ).add ( words.get ( ) + to, words.size ( ) - to );
		words = stock::text ( kept.get ( ), kept.size ( ) );

	}

	if ( ui.keys.left )
		caret = field_step_back ( words, caret );

	if ( ui.keys.right )
		caret = field_step_on ( words, caret );

	if ( ui.keys.home )
		caret = 0;

	if ( ui.keys.end )
		caret = words.size ( );

	if ( !ui.keys.typed.empty ( ) ) {

		stock::writer made;

		made.add ( words.get ( ), caret ).add ( ui.keys.typed ).add ( words.get ( ) + caret, words.size ( ) - caret );
		words = stock::text ( made.get ( ), made.size ( ) );
		caret += ui.keys.typed.size ( );

	}

}

int32_t gui::field_step_back ( const stock::text& words, int32_t at ) {

	if ( at <= 0 )
		return 0;

	at--;

	while ( at > 0 && ( static_cast < uint8_t > ( words [ at ] ) & 0xC0u ) == 0x80u )
		at--;

	return at;

}

int32_t gui::field_step_on ( const stock::text& words, int32_t at ) {

	if ( at >= words.size ( ) )
		return words.size ( );

	at++;

	while ( at < words.size ( ) && ( static_cast < uint8_t > ( words [ at ] ) & 0xC0u ) == 0x80u )
		at++;

	return at;

}