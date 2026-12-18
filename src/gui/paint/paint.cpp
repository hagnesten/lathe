#include "gui/paint/paint.h"
#include "fonts/text/layout/layout.h"
#include "gui/layout/layout.h"
#include "gui/widgets/slider/slider.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/tab/tab.h"
#include "gui/widgets/grip/grip.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void gui::paint_all ( const context& ui, graphics::canvas& paint ) {

	if ( !ui.nodes.empty ( ) )
		paint_node ( ui, 0, paint );

}

void gui::paint_node ( const context& ui, int32_t at, graphics::canvas& paint ) {

	const node& one = ui.nodes [ at ];
	const theme& look = *ui.look;

	if ( one.kind == node_kind::BUTTON ) {

		tone fill = one.pressed ? tone::CONTROL_PRESS : one.hovered ? tone::CONTROL_HOVER : tone::CONTROL;

		graphics::canvas_rounded ( paint, one.x, one.y, one.width, one.height, look.radius, style_color ( look, fill ) );
		paint_words ( ui, one, one.words, one.ink, paint, true );

	} else if ( one.kind == node_kind::VIEWPORT ) {

		graphics::canvas_rounded ( paint, one.x, one.y, one.width, one.height, look.radius, style_color ( look, tone::BACKGROUND ) );

		if ( one.draw && one.width > 0.0f && one.height > 0.0f ) {

			graphics::canvas_clip_push ( paint, one.x, one.y, one.width, one.height );
			one.draw ( one.given, paint, one.x, one.y, one.width, one.height );
			graphics::canvas_clip_pop ( paint );

		}

		if ( one.focused )
			graphics::canvas_frame ( paint, one.x, one.y, one.width, one.height, look.radius, 1.0f, style_color ( look, tone::ACCENT ) );

	} else if ( one.kind == node_kind::FIELD ) {

		tone fill = one.focused ? tone::BACKGROUND : one.hovered ? tone::CONTROL_HOVER : tone::CONTROL;

		graphics::canvas_rounded ( paint, one.x, one.y, one.width, one.height, look.radius, style_color ( look, fill ) );

		if ( one.focused )
			graphics::canvas_frame ( paint, one.x, one.y, one.width, one.height, look.radius, 1.0f, style_color ( look, tone::ACCENT ) );

		if ( !one.focused && one.words.empty ( ) )
			paint_words ( ui, one, one.hint, tone::TEXT_DIM, paint, false );
		else
			paint_words ( ui, one, one.words, one.ink, paint, false );

		if ( one.focused && ui.font ) {

			float before = 0.0f;
			float tall = 0.0f;
			stock::text head = one.words.part ( 0, stock::min ( one.caret, one.words.size ( ) ) );

			layout_text ( ui, head.get ( ), one.text_size, before, tall );

			float x = one.x + one.padding + one.inset + before;

			graphics::canvas_rectangle ( paint, x, one.y + look.space_small, 1.0f, one.height - look.space_small * 2.0f, style_color ( look, tone::TEXT ) );

		}

	} else if ( one.kind == node_kind::SLIDER ) {

		float middle = one.y + stock::round ( ( one.height - SLIDER_TRACK ) * 0.5f );
		float thumb = one.x + stock::round ( one.amount * ( one.width - SLIDER_THUMB ) );
		float inset = look.space_small;

		graphics::canvas_rounded ( paint, one.x, middle, one.width, SLIDER_TRACK, SLIDER_TRACK * 0.5f, style_color ( look, tone::CONTROL ) );
		graphics::canvas_rounded ( paint, one.x, middle, thumb - one.x + SLIDER_THUMB * 0.5f, SLIDER_TRACK, SLIDER_TRACK * 0.5f, style_color ( look, tone::ACCENT ) );
		graphics::canvas_rounded ( paint, thumb, one.y + inset, SLIDER_THUMB, one.height - inset * 2.0f, look.radius, style_color ( look, one.pressed ? tone::ACCENT : one.hovered ? tone::TEXT : tone::TEXT_DIM ) );

	} else if ( one.kind == node_kind::SELECTABLE ) {

		tone fill = one.selected ? tone::ACCENT : one.pressed ? tone::CONTROL_PRESS : one.hovered ? tone::CONTROL_HOVER : tone::NONE;

		if ( fill != tone::NONE )
			graphics::canvas_rounded ( paint, one.x, one.y, one.width, one.height, look.radius, style_color ( look, fill ) );

		paint_words ( ui, one, one.words, one.ink, paint, false );

	} else if ( one.kind == node_kind::TAB ) {

		tone fill = one.selected ? tone::PANEL : one.hovered ? tone::CONTROL_HOVER : tone::NONE;
		float half = stock::round ( one.height * 0.5f );

		if ( fill != tone::NONE ) {

			graphics::canvas_rounded ( paint, one.x, one.y, one.width, one.height, look.radius, style_color ( look, fill ) );

			if ( one.selected )
				graphics::canvas_rectangle ( paint, one.x, one.y + half, one.width, one.height - half, style_color ( look, fill ) );

		}

		if ( one.focused )
			graphics::canvas_rectangle ( paint, one.x + look.radius, one.y, one.width - look.radius * 2.0f, TAB_MARK, style_color ( look, tone::ACCENT ) );

		paint_words ( ui, one, one.words, one.ink, paint, false );

	} else if ( one.kind == node_kind::MENU_ITEM ) {

		bool lit = one.selected && ( one.hovered || one.pressed );

		if ( lit )
			graphics::canvas_rounded ( paint, one.x, one.y, one.width, one.height, look.radius, style_color ( look, tone::ACCENT ) );

		paint_words ( ui, one, one.words, lit ? tone::ACCENT_TEXT : one.ink, paint, false );
		paint_keys ( ui, one, lit ? tone::ACCENT_TEXT : tone::TEXT_DIM, paint );

	} else if ( one.kind == node_kind::GRIP ) {

		if ( one.hovered || one.pressed ) {

			const float* color = style_color ( look, one.pressed ? tone::ACCENT : tone::BORDER );

			if ( one.axis == node_axis::ROW )
				graphics::canvas_rectangle ( paint, one.x + stock::round ( ( one.width - GRIP_LINE ) * 0.5f ), one.y, GRIP_LINE, one.height, color );
			else
				graphics::canvas_rectangle ( paint, one.x, one.y + stock::round ( ( one.height - GRIP_LINE ) * 0.5f ), one.width, GRIP_LINE, color );

		}

	} else {

		if ( one.fill != tone::NONE )
			graphics::canvas_rounded ( paint, one.x, one.y, one.width, one.height, one.radius, style_color ( look, one.fill ) );

		if ( one.blocks )
			graphics::canvas_frame ( paint, one.x, one.y, one.width, one.height, one.radius, 1.0f, style_color ( look, tone::BORDER ) );

		if ( one.kind == node_kind::TEXT )
			paint_words ( ui, one, one.words, one.ink, paint, false );

	}

	if ( one.scrolls )
		graphics::canvas_clip_push ( paint, one.x, one.y, one.width, one.height );

	for ( int32_t child = one.first; child != NODES_NONE; child = ui.nodes [ child ].next )
		paint_node ( ui, child, paint );

	if ( !one.scrolls )
		return;

	graphics::canvas_clip_pop ( paint );

	float inner = one.height - one.padding * 2.0f;

	if ( inner <= 0.0f || one.content <= inner + 0.5f )
		return;

	float tall = stock::max ( SCROLLER_BAR * 6.0f, stock::round ( one.height * inner / one.content ) );
	float top = one.y + stock::round ( ( one.height - tall ) * ( one.scroll / ( one.content - inner ) ) );

	graphics::canvas_rounded ( paint, one.x + one.width - SCROLLER_BAR - 1.0f, top, SCROLLER_BAR, tall, SCROLLER_BAR * 0.5f, style_color ( look, tone::BORDER ) );

}

void gui::paint_words ( const context& ui, const node& one, const stock::text& words, tone ink, graphics::canvas& paint, bool centered ) {

	if ( !ui.font || words.empty ( ) )
		return;

	fonts::text_layout made;
	fonts::text_style style;
	stock::text shown = one.focused && one.kind == node_kind::FIELD ? words : paint_fit ( ui, words, one.text_size, one.width - ( one.padding + one.inset ) * 2.0f, one.cut_start );

	style.size = one.text_size;
	fonts::layout_text ( *ui.font, shown.get ( ), shown.size ( ), style, made );

	float x = one.x + one.padding + one.inset;
	float y = one.y + stock::round ( ( one.height - stock::ceil ( stock::max ( made.height, made.line_height ) ) ) * 0.5f );

	if ( centered )
		x = one.x + stock::round ( ( one.width - stock::ceil ( made.width ) ) * 0.5f );

	graphics::canvas_clip_push ( paint, one.x, one.y, one.width, one.height );
	graphics::canvas_text ( paint, *ui.font, ui.face, one.text_size, made, x, y, style_color ( *ui.look, ink ) );
	graphics::canvas_clip_pop ( paint );

}

void gui::paint_keys ( const context& ui, const node& one, tone ink, graphics::canvas& paint ) {

	if ( !ui.font || one.hint.empty ( ) )
		return;

	fonts::text_layout made;
	fonts::text_style style;

	style.size = one.text_size;
	fonts::layout_text ( *ui.font, one.hint.get ( ), one.hint.size ( ), style, made );

	float x = one.x + one.width - one.padding - one.inset - stock::ceil ( made.width );
	float y = one.y + stock::round ( ( one.height - stock::ceil ( stock::max ( made.height, made.line_height ) ) ) * 0.5f );

	graphics::canvas_clip_push ( paint, one.x, one.y, one.width, one.height );
	graphics::canvas_text ( paint, *ui.font, ui.face, one.text_size, made, x, y, style_color ( *ui.look, ink ) );
	graphics::canvas_clip_pop ( paint );

}

stock::text gui::paint_fit ( const context& ui, const stock::text& words, float size, float room, bool from_end ) {

	float width = 0.0f;
	float tall = 0.0f;

	layout_text ( ui, words.get ( ), size, width, tall );

	if ( width <= room + 0.5f || words.find ( "\n" ) >= 0 )
		return words;

	const uint8_t* letters = reinterpret_cast < const uint8_t* > ( words.get ( ) );

	if ( from_end ) {

		int32_t first = 0;
		int32_t last = words.size ( );

		while ( first < last ) {

			int32_t middle = ( first + last ) / 2;
			stock::text tried = stock::text ( stock::writer ( ).add ( PAINT_DOTS ).add ( words.part ( middle, words.size ( ) - middle ) ).get ( ) );

			layout_text ( ui, tried.get ( ), size, width, tall );

			if ( width <= room + 0.5f )
				last = middle;
			else
				first = middle + 1;

		}

		while ( first < words.size ( ) && ( letters [ first ] & 0xC0 ) == 0x80 )
			first++;

		return stock::text ( stock::writer ( ).add ( PAINT_DOTS ).add ( words.part ( first, words.size ( ) - first ) ).get ( ) );

	}

	int32_t low = 0;
	int32_t high = words.size ( );

	while ( low < high ) {

		int32_t middle = ( low + high + 1 ) / 2;
		stock::text tried = stock::text ( stock::writer ( ).add ( words.part ( 0, middle ) ).add ( PAINT_DOTS ).get ( ) );

		layout_text ( ui, tried.get ( ), size, width, tall );

		if ( width <= room + 0.5f )
			low = middle;
		else
			high = middle - 1;

	}

	while ( low > 0 && ( letters [ low ] & 0xC0 ) == 0x80 )
		low--;

	while ( low > 0 && letters [ low - 1 ] == ' ' )
		low--;

	return stock::text ( stock::writer ( ).add ( words.part ( 0, low ) ).add ( PAINT_DOTS ).get ( ) );

}