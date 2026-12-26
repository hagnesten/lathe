#include "gui/game/wording/wording.h"
#include "gui/game/prompting/prompting.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "stock/characters/siding/siding.h"
#include "stock/characters/wrapping/wrapping.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"

bool gui::wording_tag ( const stock::list < skin >& skins, const stock::text& inside, int32_t& look, wording& out, int32_t& object ) {

	wording_look made;

	if ( inside == "/" ) {

		if ( look == WORDING_NONE )
			return false;

		look = out.looks [ look ].before;

		return true;

	}

	if ( inside.starts ( "icon " ) || inside.starts ( "prompt " ) ) {

		wording_object thing;
		int32_t from = inside.starts ( "icon " ) ? 5 : 7;

		thing.kind = from == 5 ? wording_kind::ICON : wording_kind::PROMPT;
		thing.name = inside.part ( from, inside.size ( ) - from );
		object = out.objects.count ( );
		out.objects.push ( stock::move ( thing ) );

		return true;

	}

	if ( look != WORDING_NONE )
		made = out.looks [ look ];

	made.before = look;

	if ( inside.starts ( "link " ) ) {

		wording_link link;

		link.name = inside.part ( 5, inside.size ( ) - 5 );
		made.link = out.links.count ( );
		out.links.push ( stock::move ( link ) );

	} else {

		int32_t skin = skin_find ( skins, inside.get ( ) );
		int32_t tone = skin < 0 ? sheet_tone ( inside.get ( ) ) : SKINS_NONE;

		if ( skin < 0 && tone < 0 )
			return false;

		made.skin = skin >= 0 ? skin : made.skin;
		made.tone = tone;

	}

	look = out.looks.count ( );
	out.looks.push ( made );

	return true;

}

void gui::wording_letters ( const stock::list < skin >& skins, const char* letters, int32_t size, wording& out, stock::list < wording_letter >& made ) {

	int32_t at = 0;
	int32_t look = WORDING_NONE;

	while ( at < size ) {

		wording_letter one;
		bool doubled = letters [ at ] == '[' && at + 1 < size && letters [ at + 1 ] == '[';

		if ( letters [ at ] == '[' && !doubled ) {

			int32_t end = at + 1;
			int32_t object = WORDING_NONE;

			while ( end < size && letters [ end ] != ']' && letters [ end ] != '[' )
				end++;

			if ( end < size && letters [ end ] == ']' && wording_tag ( skins, stock::text ( letters + at + 1, end - at - 1 ), look, out, object ) ) {

				if ( object != WORDING_NONE ) {

					one.code = WORDING_OBJECT;
					one.look = look;
					one.object = object;
					made.push ( one );

				}

				at = end + 1;

				continue;

			}

		}

		int32_t used = stock::utf8_read ( letters + at, size - at, one.code );

		one.from = at;
		one.size = used > 0 ? used : 1;
		one.look = look;
		made.push ( one );
		at += doubled ? 2 : one.size;

	}

}

void gui::wording_read ( const stock::list < skin >& skins, const char* letters, int32_t size, wording& out ) {

	stock::list < wording_letter > made;
	stock::list < uint32_t > codes;
	stock::list < stock::wrap_place > places;
	wording_piece now;
	int32_t spaces = 0;
	int32_t breaks = 0;
	int32_t from = 0;
	int32_t to = 0;
	bool open = false;
	bool sided = false;

	out = wording ( );
	wording_letters ( skins, letters, size, out, made );

	for ( const wording_letter& one : made )
		codes.push ( one.code );

	stock::wrapping_find ( codes.data ( ), codes.count ( ), places );

	auto flush = [ & ] ( ) {

		if ( !open )
			return;

		now.words = stock::text ( letters + from, to - from );
		out.pieces.push ( stock::move ( now ) );
		now = wording_piece ( );
		open = false;

	};

	for ( int32_t i = 0; i < made.count ( ); i++ ) {

		const wording_letter& one = made [ i ];

		if ( one.code == '\r' )
			continue;

		if ( one.code == '\n' || one.code == ' ' || one.code == '\t' ) {

			flush ( );

			if ( one.code == '\n' ) {

				breaks++;
				spaces = 0;

			} else {

				spaces++;

			}

			continue;

		}

		stock::side_kind side = stock::siding_kind ( one.code );

		if ( !sided && ( side == stock::side_kind::LEFT || side == stock::side_kind::RIGHT || side == stock::side_kind::ARABIC ) ) {

			sided = true;
			out.leftward = side != stock::side_kind::LEFT;

		}

		bool apart = i > 0 && places [ i ] != stock::wrap_place::NEVER;

		if ( open && ( apart || one.object != WORDING_NONE || one.look != now.look || one.from != to ) )
			flush ( );

		if ( !open ) {

			now.look = one.look;
			now.spaces = spaces;
			now.breaks = breaks;
			now.glued = i > 0 && breaks == 0 && !apart;
			from = one.from;
			open = true;
			spaces = 0;
			breaks = 0;

		}

		to = one.from + one.size;

		if ( one.object == WORDING_NONE )
			continue;

		now.kind = out.objects [ one.object ].kind;
		now.words = out.objects [ one.object ].name;
		out.pieces.push ( stock::move ( now ) );
		now = wording_piece ( );
		open = false;

	}

	flush ( );

}

void gui::wording_ink ( stage& on, const wording& from, int32_t look, int32_t at ) {

	stage_dress ( on, at, skin_find ( on.styled.skins, "label" ) );

	if ( look == WORDING_NONE )
		return;

	stock::list < int32_t > order;
	node& one = on.ui.nodes [ at ];

	for ( int32_t i = look; i != WORDING_NONE; i = from.looks [ i ].before )
		order.push ( i );

	for ( int32_t i = order.count ( ) - 1; i >= 0; i-- ) {

		const wording_look& worn = from.looks [ order [ i ] ];
		int32_t before = worn.before != WORDING_NONE ? from.looks [ worn.before ].skin : SKINS_NONE;

		if ( worn.skin != before )
			stage_dress ( on, at, worn.skin );

	}

	const wording_look& worn = from.looks [ look ];
	int32_t tone = worn.tone;

	one.styled = worn.skin >= 0 || worn.tone >= 0 || worn.link != WORDING_NONE;

	if ( worn.link != WORDING_NONE ) {

		int32_t skin = skin_find ( on.styled.skins, "link" );

		one.underlined = true;

		if ( skin >= 0 )
			stage_dress ( on, at, skin );
		else if ( tone < 0 && worn.skin < 0 )
			tone = static_cast < int32_t > ( tone::ACCENT );

	}

	if ( tone < 0 )
		return;

	const float* ink = style_color ( on.scaled, static_cast < gui::tone > ( tone ) );

	one.skin = SKINS_NONE;
	one.inked = true;

	for ( int32_t i = 0; i < 4; i++ )
		one.color [ i ] = ink [ i ];

}

bool gui::wording_follow ( stage& on, const wording& from, int32_t link ) {

	context& ui = on.ui;
	const wording_link& one = from.links [ link ];
	bool clicked = false;
	bool over = false;
	bool held = false;

	if ( one.node == NODES_NONE || on.disabled )
		return false;

	for ( int32_t at = one.node; at != NODES_NONE; at = ui.nodes [ at ].next ) {

		if ( ui.nodes [ at ].link != link )
			continue;

		clicked = nodes_press ( ui, at ) || clicked;
		over = over || ui.nodes [ at ].hovered;
		held = held || ui.nodes [ at ].pressed;

	}

	for ( int32_t at = one.node; at != NODES_NONE; at = ui.nodes [ at ].next ) {

		if ( ui.nodes [ at ].link != link )
			continue;

		ui.nodes [ at ].hovered = over;
		ui.nodes [ at ].pressed = held;

		if ( over && ui.nodes [ at ].inked )
			ui.nodes [ at ].color [ 3 ] *= 0.75f;

	}

	if ( !stage_live ( on ) )
		return clicked;

	node& first = ui.nodes [ one.node ];

	first.steerable = true;

	if ( on.wish.id != 0 && first.id == on.wish.id ) {

		if ( on.wish.kind == stage_wish_kind::FOCUS ) {

			on.steered = first.id;
			on.steering = true;

		} else if ( on.wish.kind == stage_wish_kind::PRESS ) {

			clicked = true;

		}

	}

	if ( on.steering && first.id == on.steered ) {

		first.navigated = true;
		clicked = clicked || on.steer.confirm;

	}

	return clicked;

}

int32_t gui::wording_make ( stage& on, const lathe::ui_item& item, const char* key, bool& clicked, lathe::ui_result& out ) {

	context& ui = on.ui;
	wording made;
	stock::writer plain;
	const char* letters = item.words ? item.words : "";
	int32_t at = column ( ui, key, 0.0f, 0.0f, item.index );
	const node* before = nodes_before ( ui, ui.nodes [ at ].id );
	int32_t spaces = 0;
	int32_t breaks = 0;

	wording_read ( on.styled.skins, letters, stock::length ( letters ), made );
	ui.nodes [ at ].flows = true;
	ui.nodes [ at ].worded = true;
	ui.nodes [ at ].leftward = made.leftward;
	ui.nodes [ at ].last_width = before ? before->width : 0.0f;

	for ( int32_t i = 0; i < made.pieces.count ( ); i++ ) {

		const wording_piece& one = made.pieces [ i ];
		int32_t link = one.look != WORDING_NONE ? made.looks [ one.look ].link : WORDING_NONE;
		int32_t node = NODES_NONE;
		stock::text said = one.words;

		spaces += one.spaces;
		breaks += one.breaks;

		if ( one.kind == wording_kind::ICON ) {

			float side = stock::round ( on.scaled.text * WORDING_ICON );

			node = picture ( ui, "icon", one.words.get ( ), 0.0f, tone::TEXT_DIM, i );
			ui.nodes [ node ].rooted = true;
			ui.nodes [ node ].want_width = side;
			ui.nodes [ node ].want_height = side;
			said = stock::text ( );

		} else if ( one.kind == wording_kind::PROMPT ) {

			lathe::ui_item asked;

			asked.index = i;
			asked.width = on.scale > 0.0f ? on.scaled.text * WORDING_ICON / on.scale : 0.0f;
			node = prompting_make ( on, asked, one.words.get ( ) );
			said = prompting_words ( on, one.words.get ( ) );

			if ( node == NODES_NONE )
				continue;

		} else if ( link != WORDING_NONE ) {

			node = label_name ( ui, stock::writer ( ).add ( "link " ).add ( made.links [ link ].name ).get ( ), tone::TEXT, made.links [ link ].count );

		} else {

			node = label_name ( ui, "word", tone::TEXT, i );

		}

		if ( one.kind == wording_kind::WORDS ) {

			ui.nodes [ node ].words = one.words;
			wording_ink ( on, made, one.look, node );

		}

		ui.nodes [ node ].spaces = spaces;
		ui.nodes [ node ].breaks = breaks;
		ui.nodes [ node ].glued = one.glued && plain.size ( ) > 0;
		ui.nodes [ node ].disabled = on.disabled;

		if ( link != WORDING_NONE ) {

			wording_link& to = made.links [ link ];

			ui.nodes [ node ].link = link;
			to.node = to.node == NODES_NONE ? node : to.node;
			to.count++;
			to.words = stock::writer ( ).add ( to.words ).add ( to.count > 1 && ( spaces > 0 || breaks > 0 ) ? " " : "" ).add ( said ).take ( );

		}

		plain.add ( ( spaces > 0 || breaks > 0 ) && plain.size ( ) > 0 ? " " : "" ).add ( said );
		spaces = 0;
		breaks = 0;

	}

	end ( ui );
	on.links.clear ( );

	for ( int32_t i = 0; i < made.links.count ( ); i++ ) {

		if ( wording_follow ( on, made, i ) && !clicked ) {

			clicked = true;
			on.link = made.links [ i ].name;
			out.link = on.link.get ( );
			out.value = static_cast < float > ( i );

		}

		if ( made.links [ i ].node == NODES_NONE )
			continue;

		stage_link told;

		told.node = made.links [ i ].node;
		told.name = made.links [ i ].name;
		told.words = made.links [ i ].words;
		on.links.push ( stock::move ( told ) );

	}

	on.plain_words = plain.take ( );

	return at;

}

void gui::wording_dress ( stage& on, int32_t at, int32_t which ) {

	for ( int32_t child = on.ui.nodes [ at ].first; which >= 0 && child != NODES_NONE; child = on.ui.nodes [ child ].next ) {

		if ( on.ui.nodes [ child ].kind == node_kind::TEXT && !on.ui.nodes [ child ].styled )
			stage_dress ( on, child, which );

	}

}