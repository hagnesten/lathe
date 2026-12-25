#include "gui/widgets/field/field.h"
#include "gui/languages/phrases/phrases.h"
#include "gui/widgets/icon/icon.h"
#include "stock/characters/joining/joining.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"
#include "stock/essentials/basics/basics.h"

gui::field_end gui::text_field ( context& ui, const char* key, const char* shown, stock::text& out, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::FIELD, key, index );
	node& one = ui.nodes [ at ];
	bool started = ui.pointer.down && !ui.was_down;
	bool middle = ui.pointer.middle && one.hovered;
	const node* before = nodes_before ( ui, one.id );
	field_end how = field_end::NONE;

	one.padding = ui.look ? ui.look->space : 8.0f;
	one.want_height = ui.look ? ui.look->control_height : 28.0f;

	if ( ui.focus == one.id ) {

		field_fresh ( ui, one.id );

		if ( started && !one.hovered ) {

			how = field_end::LEFT;

		} else if ( ui.keys.escape ) {

			how = field_end::CANCELED;

		} else {

			if ( before )
				field_point ( ui, *before );

			field_edit ( ui );

			if ( middle )
				field_middle ( ui );

			field_share ( ui );

			if ( ui.keys.enter )
				how = field_end::ENTERED;

		}

		if ( field_kept ( how ) )
			out = ui.editing;

		if ( how != field_end::NONE )
			ui.focus = 0;

	} else if ( ( started || middle ) && one.hovered ) {

		ui.focus = one.id;
		ui.editing = stock::text ( shown ? shown : "" );
		ui.caret = ui.editing.size ( );
		ui.anchor = -1;
		ui.field_slide = 0.0f;
		ui.field_held = started && before;
		ui.field_from_x = ui.pointer.x;

		if ( before )
			ui.field_from = field_place ( ui, *before, ui.editing, ui.pointer.x );

		if ( middle )
			field_middle ( ui );

	}

	one.focused = ui.focus == one.id;

	if ( one.focused && before )
		field_follow ( ui, *before );

	one.slide = one.focused && before ? ui.field_slide : 0.0f;
	one.words = one.focused ? ui.editing : stock::text ( shown ? shown : "" );
	one.caret = ui.caret;
	one.anchor = one.focused ? ui.anchor : -1;

	return how;

}

bool gui::field_kept ( field_end how ) {

	return how == field_end::LEFT || how == field_end::ENTERED;

}

void gui::field_fresh ( context& ui, uint64_t id ) {

	const node* before = nodes_before ( ui, id );

	if ( before && before->focused )
		return;

	ui.anchor = -1;
	ui.field_held = false;
	ui.field_slide = 0.0f;

}

void gui::field_point ( context& ui, const node& before ) {

	bool started = ui.pointer.down && !ui.was_down;

	if ( !ui.pointer.down ) {

		ui.field_held = false;

		return;

	}

	if ( started && ui.pointer.twice ) {

		int32_t at = field_place ( ui, before, ui.editing, ui.pointer.x );
		int32_t end = at;

		while ( end < ui.editing.size ( ) && ui.editing [ end ] != ' ' )
			end++;

		ui.anchor = field_word_back ( ui.editing, end );
		ui.caret = end;
		ui.field_held = false;

		return;

	}

	if ( started ) {

		int32_t at = field_place ( ui, before, ui.editing, ui.pointer.x );
		int32_t kept = ui.anchor >= 0 ? ui.anchor : ui.caret;

		ui.field_held = true;
		ui.field_from = ui.pointer.shift ? kept : at;
		ui.field_from_x = ui.pointer.x;
		ui.caret = at;
		ui.anchor = ui.field_from;

		return;

	}

	if ( !ui.field_held || stock::abs ( ui.pointer.x - ui.field_from_x ) < FIELD_DRAG )
		return;

	ui.caret = field_place ( ui, before, ui.editing, ui.pointer.x );
	ui.anchor = ui.field_from;

}

void gui::field_follow ( context& ui, const node& before ) {

	fonts::text_layout made;
	float room = before.width - field_lead ( before ) - before.padding - before.inset - 1.0f;

	field_layout ( ui, before, ui.editing, made );

	float at = fonts::layout_caret ( made, ui.caret );
	float most = stock::max ( 0.0f, stock::ceil ( made.width ) - room );

	if ( room <= 0.0f )
		return;

	if ( at - ui.field_slide > room )
		ui.field_slide = stock::ceil ( at - room );

	if ( at < ui.field_slide )
		ui.field_slide = stock::floor ( at );

	ui.field_slide = stock::clamp ( ui.field_slide, 0.0f, most );

}

float gui::field_lead ( const node& one ) {

	float icon = one.icon_size > 0.0f ? one.icon_size : ICON_SIZE;

	return one.padding + one.inset + ( one.iconic ? icon + ICON_GAP : 0.0f );

}

void gui::field_layout ( const context& ui, const node& one, const stock::text& words, fonts::text_layout& out ) {

	const fonts::face* font = one.font ? one.font : ui.font;
	fonts::text_style style;

	out = fonts::text_layout ( );
	style.size = one.text_size;

	if ( font && !words.empty ( ) )
		fonts::layout_text ( *font, words.get ( ), words.size ( ), style, out );

}

int32_t gui::field_place ( const context& ui, const node& one, const stock::text& words, float x ) {

	fonts::text_layout made;
	float wanted = x - one.x - field_lead ( one ) + one.slide;
	int32_t best = 0;
	float nearest = 0.0f;

	field_layout ( ui, one, words, made );

	for ( int32_t at = 0; ; at = field_step_on ( words, at ) ) {

		float away = stock::abs ( fonts::layout_caret ( made, at ) - wanted );

		if ( at == 0 || away < nearest ) {

			best = at;
			nearest = away;

		}

		if ( at >= words.size ( ) )
			break;

	}

	return best;

}

void gui::field_hint ( context& ui, int32_t at, const char* words ) {

	if ( at >= 0 && at < ui.nodes.count ( ) && ui.nodes [ at ].kind == node_kind::FIELD )
		ui.nodes [ at ].hint = stock::text ( words ? phrases_say ( ui.phrases, words ) : "" );

}

void gui::field_edit ( context& ui ) {

	stock::text& words = ui.editing;
	int32_t& caret = ui.caret;
	int32_t& anchor = ui.anchor;
	bool word = ui.pointer.control || ui.keys.chord.starts ( "Ctrl+" );
	bool extend = ui.pointer.shift || ui.keys.chord.find ( "Shift+" ) >= 0;
	stock::text pasted;

	caret = caret < 0 ? 0 : caret > words.size ( ) ? words.size ( ) : caret;
	anchor = anchor < 0 || anchor > words.size ( ) ? -1 : anchor;

	if ( ui.keys.chord == "Ctrl+A" ) {

		anchor = 0;
		caret = words.size ( );

	}

	if ( ( ui.keys.chord == "Ctrl+C" || ui.keys.chord == "Ctrl+X" ) && field_has_selection ( ui ) && ui.clipboard.write && ui.clipboard.write ( ui.clipboard.given, field_selected ( ui ) ) && ui.keys.chord == "Ctrl+X" )
		field_cut ( ui );

	if ( ui.keys.chord == "Ctrl+V" && ui.clipboard.read && ui.clipboard.read ( ui.clipboard.given, pasted ) )
		pasted = field_one_line ( pasted );

	if ( ui.keys.backspace ) {

		if ( !field_has_selection ( ui ) ) {

			anchor = caret;
			caret = word ? field_word_back ( words, caret ) : field_step_back ( words, caret );

		}

		field_cut ( ui );

	}

	if ( ui.keys.erase ) {

		if ( !field_has_selection ( ui ) ) {

			anchor = caret;
			caret = word ? field_word_on ( words, caret ) : field_step_on ( words, caret );

		}

		field_cut ( ui );

	}

	if ( ui.keys.left || ui.keys.right || ui.keys.home || ui.keys.end ) {

		int32_t from = field_has_selection ( ui ) ? stock::min ( anchor, caret ) : caret;
		int32_t to = field_has_selection ( ui ) ? stock::max ( anchor, caret ) : caret;
		int32_t target = caret;

		if ( ui.keys.left )
			target = extend || from == to ? ( word ? field_word_back ( words, caret ) : field_step_back ( words, caret ) ) : from;
		else if ( ui.keys.right )
			target = extend || from == to ? ( word ? field_word_on ( words, caret ) : field_step_on ( words, caret ) ) : to;
		else if ( ui.keys.home )
			target = 0;
		else
			target = words.size ( );

		if ( extend && anchor < 0 )
			anchor = caret;
		else if ( !extend )
			anchor = -1;

		caret = target;

	}

	stock::text inserted ( stock::writer ( ).add ( ui.keys.typed ).add ( pasted ).get ( ) );

	if ( !inserted.empty ( ) ) {

		field_cut ( ui );

		stock::writer made;

		made.add ( words.get ( ), caret ).add ( inserted ).add ( words.get ( ) + caret, words.size ( ) - caret );
		words = stock::text ( made.get ( ), made.size ( ) );
		caret += inserted.size ( );

	}

	if ( anchor == caret )
		anchor = -1;

}

void gui::field_middle ( context& ui ) {

	stock::text picked;

	if ( !ui.clipboard.selection || !ui.clipboard.selection ( ui.clipboard.given, picked ) )
		return;

	picked = field_one_line ( picked );

	int32_t caret = stock::clamp ( ui.caret, 0, ui.editing.size ( ) );
	stock::writer made;

	made.add ( ui.editing.get ( ), caret ).add ( picked ).add ( ui.editing.get ( ) + caret, ui.editing.size ( ) - caret );
	ui.editing = stock::text ( made.get ( ), made.size ( ) );
	ui.caret = caret + picked.size ( );
	ui.anchor = -1;

}

void gui::field_share ( context& ui ) {

	if ( !field_has_selection ( ui ) || !ui.clipboard.select )
		return;

	stock::text picked = field_selected ( ui );

	if ( picked == ui.clipboard.shared )
		return;

	ui.clipboard.shared = picked;
	ui.clipboard.select ( ui.clipboard.given, picked );

}

bool gui::field_has_selection ( const context& ui ) {

	return ui.anchor >= 0 && ui.anchor <= ui.editing.size ( ) && ui.anchor != ui.caret;

}

stock::text gui::field_selected ( const context& ui ) {

	if ( !field_has_selection ( ui ) )
		return stock::text ( );

	int32_t from = stock::min ( ui.anchor, ui.caret );
	int32_t to = stock::max ( ui.anchor, ui.caret );

	return ui.editing.part ( from, to - from );

}

void gui::field_cut ( context& ui ) {

	if ( !field_has_selection ( ui ) ) {

		ui.anchor = -1;

		return;

	}

	int32_t from = stock::min ( ui.anchor, ui.caret );
	int32_t to = stock::max ( ui.anchor, ui.caret );
	stock::writer kept;

	kept.add ( ui.editing.get ( ), from ).add ( ui.editing.get ( ) + to, ui.editing.size ( ) - to );
	ui.editing = stock::text ( kept.get ( ), kept.size ( ) );
	ui.caret = from;
	ui.anchor = -1;

}

stock::text gui::field_one_line ( const stock::text& words ) {

	stock::writer made;
	bool spaced = false;

	for ( int32_t i = 0; i < words.size ( ); i++ ) {

		uint8_t letter = static_cast < uint8_t > ( words [ i ] );
		bool breaks = letter == '\n' || letter == '\r' || letter == '\t';

		if ( breaks ) {

			if ( !spaced && made.size ( ) > 0 )
				made.letter ( ' ' );

			spaced = true;

			continue;

		}

		spaced = false;

		if ( letter >= 32 && letter != 127 )
			made.letter ( static_cast < char > ( letter ) );

	}

	int32_t end = made.size ( );

	while ( end > 0 && made.get ( ) [ end - 1 ] == ' ' && spaced )
		end--;

	return stock::text ( made.get ( ), end );

}

int32_t gui::field_word_back ( const stock::text& words, int32_t at ) {

	at = at > words.size ( ) ? words.size ( ) : at;

	while ( at > 0 && words [ at - 1 ] == ' ' )
		at--;

	while ( at > 0 && words [ at - 1 ] != ' ' )
		at--;

	return at;

}

int32_t gui::field_word_on ( const stock::text& words, int32_t at ) {

	at = at < 0 ? 0 : at;

	while ( at < words.size ( ) && words [ at ] != ' ' )
		at++;

	while ( at < words.size ( ) && words [ at ] == ' ' )
		at++;

	return at;

}

int32_t gui::field_step_back ( const stock::text& words, int32_t at ) {

	return at <= 0 ? 0 : stock::joining_before ( words.get ( ), words.size ( ), at );

}

int32_t gui::field_step_on ( const stock::text& words, int32_t at ) {

	return stock::joining_next ( words.get ( ), words.size ( ), at );

}