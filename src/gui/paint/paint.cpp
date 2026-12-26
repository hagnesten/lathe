#include "gui/paint/paint.h"
#include "gui/widgets/number/number.h"
#include "fonts/text/layout/layout.h"
#include "gui/layout/layout.h"
#include "gui/widgets/slider/slider.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/tab/tab.h"
#include "gui/widgets/grip/grip.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/languages/flags/flags.h"
#include "gui/logos/logos.h"
#include "gui/strokes/strokes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"
#include "stock/strings/utf/utf.h"

void gui::paint_all ( const context& ui, graphics::canvas& paint ) {

	if ( ui.nodes.empty ( ) )
		return;

	if ( ui.areas.empty ( ) ) {

		paint_node ( ui, 0, paint );

		return;

	}

	paint_self ( ui, ui.nodes [ 0 ], paint );

	for ( int32_t child = ui.nodes [ 0 ].first; child != NODES_NONE; child = ui.nodes [ child ].next )
		if ( !ui.nodes [ child ].placed || ui.nodes [ child ].x < ui.width )
			paint_node ( ui, child, paint );

}

void gui::paint_area ( const context& ui, const block& area, graphics::canvas& paint ) {

	if ( ui.nodes.empty ( ) )
		return;

	for ( int32_t child = ui.nodes [ 0 ].first; child != NODES_NONE; child = ui.nodes [ child ].next )
		if ( ui.nodes [ child ].placed && ui.nodes [ child ].x >= area.x && ui.nodes [ child ].x < area.x + area.width )
			paint_node ( ui, child, paint );

}

void gui::paint_node ( const context& ui, int32_t at, graphics::canvas& paint ) {

	const node& one = ui.nodes [ at ];
	const theme& look = *ui.look;

	if ( !paint_skinned ( ui, one, paint ) )
		paint_self ( ui, one, paint );

	if ( one.navigated && !paint_focus_skinned ( ui, one ) )
		graphics::canvas_frame ( paint, one.x - PAINT_RING, one.y - PAINT_RING, one.width + PAINT_RING * 2.0f, one.height + PAINT_RING * 2.0f, look.radius + PAINT_RING, PAINT_RING, style_color ( look, tone::ACCENT ) );

	if ( one.scrolls )
		graphics::canvas_clip_push ( paint, one.x, one.y, one.width, one.height );

	for ( int32_t child = one.first; child != NODES_NONE; child = ui.nodes [ child ].next )
		paint_node ( ui, child, paint );

	if ( one.ruled )
		paint_rules ( ui, one, paint );

	if ( !one.scrolls )
		return;

	graphics::canvas_clip_pop ( paint );

	float hidden = scroller_hidden ( one );

	if ( hidden <= 0.5f || hidden >= one.content )
		return;

	bool sideways = one.axis == node_axis::ROW;
	float whole = sideways ? one.width : one.height;
	float length = 0.0f;
	float start = paint_bar_place ( whole, one.content, hidden, one.scroll, length );

	if ( sideways )
		graphics::canvas_rounded ( paint, one.x + start, one.y + one.height - SCROLLER_BAR - 1.0f, length, SCROLLER_BAR, SCROLLER_BAR * 0.5f, style_color ( look, tone::BORDER ) );
	else
		graphics::canvas_rounded ( paint, one.x + one.width - SCROLLER_BAR - 1.0f, one.y + start, SCROLLER_BAR, length, SCROLLER_BAR * 0.5f, style_color ( look, tone::BORDER ) );

}

void gui::paint_rules ( const context& ui, const node& one, graphics::canvas& paint ) {

	const float* color = style_color ( *ui.look, tone::BORDER );

	graphics::canvas_rectangle ( paint, one.x, one.y + one.height - 1.0f, one.width, 1.0f, color );

	if ( one.gap <= 0.0f )
		return;

	for ( int32_t child = one.first; child != NODES_NONE; child = ui.nodes [ child ].next )
		if ( child != one.first && ( ui.nodes [ one.first ].next != child || ui.nodes [ one.first ].width >= ui.look->control_height ) )
			graphics::canvas_rectangle ( paint, stock::round ( ui.nodes [ child ].x - one.gap * 0.5f ), one.y, 1.0f, one.height, color );

}

float gui::paint_bar_place ( float whole, float content, float hidden, float scroll, float& length ) {

	length = stock::max ( SCROLLER_BAR * 6.0f, stock::round ( whole * ( content - hidden ) / content ) );

	return stock::round ( ( whole - length ) * ( scroll / hidden ) );

}

void gui::paint_self ( const context& ui, const node& one, graphics::canvas& paint ) {

	const theme& look = *ui.look;

	if ( one.kind == node_kind::BUTTON ) {

		paint_back ( look, one, one.flat ? tone::NONE : tone::CONTROL, paint );
		paint_words ( ui, one, one.words, one.hover_ink != tone::NONE && one.glow > 0.5f ? one.hover_ink : one.ink, paint, true );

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

		if ( one.focused )
			graphics::canvas_rounded ( paint, one.x, one.y, one.width, one.height, look.radius, style_color ( look, tone::BACKGROUND ) );
		else
			paint_back ( look, one, one.flat ? tone::NONE : tone::CONTROL, paint );

		if ( one.focused )
			graphics::canvas_frame ( paint, one.x, one.y, one.width, one.height, look.radius, 1.0f, style_color ( look, tone::ACCENT ) );

		paint_selection ( ui, one, look.space_small, style_color ( look, tone::ACCENT_SOFT ), paint );

		if ( !one.focused && one.words.empty ( ) )
			paint_words ( ui, one, one.hint, tone::TEXT_DIM, paint, false );
		else
			paint_words ( ui, one, one.words, one.ink, paint, false );

		paint_caret ( ui, one, look.space_small, 1.0f, style_color ( look, tone::TEXT ), paint );

	} else if ( one.kind == node_kind::SLIDER ) {

		float middle = one.y + stock::round ( ( one.height - SLIDER_TRACK ) * 0.5f );
		float thumb = one.x + stock::round ( one.amount * ( one.width - SLIDER_THUMB ) );
		float inset = look.space_small;

		graphics::canvas_rounded ( paint, one.x, middle, one.width, SLIDER_TRACK, SLIDER_TRACK * 0.5f, style_color ( look, tone::CONTROL ) );
		graphics::canvas_rounded ( paint, one.x, middle, thumb - one.x + SLIDER_THUMB * 0.5f, SLIDER_TRACK, SLIDER_TRACK * 0.5f, style_color ( look, tone::ACCENT_FILL ) );

		if ( one.draw )
			one.draw ( one.given, paint, one.x + SLIDER_THUMB * 0.5f, middle, one.width - SLIDER_THUMB, SLIDER_TRACK );

		graphics::canvas_rounded ( paint, thumb, one.y + inset, SLIDER_THUMB, one.height - inset * 2.0f, look.radius, style_color ( look, one.pressed ? tone::ACCENT : one.hovered ? tone::TEXT : tone::TEXT_DIM ) );

	} else if ( one.kind == node_kind::SELECTABLE ) {

		float wide = paint_across ( ui, one );
		float back [ 4 ] = { };

		if ( one.selected )
			graphics::canvas_rounded ( paint, one.x, one.y, wide, one.height, look.radius, style_color ( look, one.flat ? tone::CONTROL_PRESS : tone::ACCENT_SOFT ) );
		else if ( paint_shade ( look, one, tone::NONE, back ) )
			graphics::canvas_rounded ( paint, one.x, one.y, wide, one.height, one.square ? 0.0f : look.radius, back );

		if ( one.selected && !one.flat )
			graphics::canvas_rectangle ( paint, one.x, one.y + look.space_small, PAINT_MARK, one.height - look.space_small * 2.0f, style_color ( look, tone::ACCENT ) );

		if ( one.fold >= 0 )
			paint_icon ( ui, one.fold > 0 ? glyph::DOWN : glyph::RIGHT, one.x + one.padding + one.fold_at + stock::round ( ( ICON_SIZE - PAINT_ARROW ) * 0.5f ), one.y + stock::round ( ( one.height - PAINT_ARROW ) * 0.5f ), PAINT_ARROW, style_color ( look, tone::TEXT_DIM ), paint );

		paint_words ( ui, one, one.words, one.ink, paint, false );

	} else if ( one.kind == node_kind::TAB ) {

		float half = stock::round ( one.height * 0.5f );

		if ( one.selected ) {

			graphics::canvas_rounded ( paint, one.x, one.y, one.width, one.height, look.radius, style_color ( look, tone::PANEL ) );
			graphics::canvas_rectangle ( paint, one.x, one.y + half, one.width, one.height - half, style_color ( look, tone::PANEL ) );

		} else {

			paint_back ( look, one, tone::NONE, paint );

		}

		paint_words ( ui, one, one.words, one.ink, paint, false );

	} else if ( one.kind == node_kind::MENU_ITEM ) {

		if ( one.selected )
			paint_back ( look, one, one.fill, paint );

		paint_words ( ui, one, one.words, one.ink, paint, false );
		paint_keys ( ui, one, tone::TEXT_DIM, paint );

		if ( one.leads ) {

			const float* ink = style_color ( look, tone::TEXT_DIM );
			float right = one.x + one.width - one.padding;
			float middle = one.y + stock::round ( one.height * 0.5f );

			graphics::canvas_line ( paint, right - 4.0f, middle - 4.0f, right, middle, 1.5f, ink );
			graphics::canvas_line ( paint, right, middle, right - 4.0f, middle + 4.0f, 1.5f, ink );

		}

	} else if ( one.kind == node_kind::TILE ) {

		if ( one.selected )
			graphics::canvas_rounded ( paint, one.x, one.y, one.width, one.height, look.radius, style_color ( look, tone::ACCENT_SOFT ) );
		else
			paint_back ( look, one, tone::NONE, paint );

	} else if ( one.kind == node_kind::CHECK ) {

		float u = one.width / 18.0f;

		if ( one.selected )
			graphics::canvas_rounded ( paint, one.x, one.y, one.width, one.height, look.radius, style_color ( look, tone::ACCENT_FILL ) );
		else {

			paint_back ( look, one, tone::CONTROL, paint );
			graphics::canvas_frame ( paint, one.x, one.y, one.width, one.height, look.radius, 1.0f, style_color ( look, tone::TEXT_DIM ) );

		}

		if ( one.selected ) {

			const float* mark = style_color ( look, tone::ACCENT_TEXT );

			graphics::canvas_line ( paint, one.x + 4.0f * u, one.y + 9.5f * u, one.x + 7.5f * u, one.y + 13.0f * u, 2.0f, mark );
			graphics::canvas_line ( paint, one.x + 7.5f * u, one.y + 13.0f * u, one.x + 14.0f * u, one.y + 5.5f * u, 2.0f, mark );

		}

	} else if ( one.kind == node_kind::CHOICE ) {

		const float* ink = style_color ( look, tone::TEXT_DIM );
		float middle_x = one.x + one.width - one.padding - FLOATING_ARROW * 0.5f;
		float middle_y = one.y + stock::round ( one.height * 0.5f );

		if ( one.selected )
			graphics::canvas_rounded ( paint, one.x, one.y, one.width, one.height, look.radius, style_color ( look, tone::CONTROL_PRESS ) );
		else
			paint_back ( look, one, one.flat ? tone::NONE : tone::CONTROL, paint );

		paint_words ( ui, one, one.words, one.ink, paint, false );
		graphics::canvas_line ( paint, middle_x - 4.0f, middle_y - 2.0f, middle_x, middle_y + 2.0f, 1.5f, ink );
		graphics::canvas_line ( paint, middle_x, middle_y + 2.0f, middle_x + 4.0f, middle_y - 2.0f, 1.5f, ink );

	} else if ( one.kind == node_kind::SWATCH ) {

		float solid [ 4 ] = { one.color [ 0 ], one.color [ 1 ], one.color [ 2 ], 1.0f };

		graphics::canvas_rounded ( paint, one.x, one.y, one.width, one.height, look.radius, solid );

		if ( one.color [ 3 ] < 1.0f ) {

			float black [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
			float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
			float inset = stock::max ( look.radius, 2.0f );
			float tall = stock::max ( 3.0f, stock::round ( one.height * 0.16f ) );
			float wide = one.width - inset * 2.0f;
			float top = one.y + one.height - tall - 2.0f;

			graphics::canvas_rectangle ( paint, one.x + inset, top, wide, tall, black );
			graphics::canvas_rectangle ( paint, one.x + inset, top, wide * stock::clamp ( one.color [ 3 ], 0.0f, 1.0f ), tall, white );

		}

		graphics::canvas_frame ( paint, one.x, one.y, one.width, one.height, look.radius, 1.0f, style_color ( look, tone::BORDER ) );

	} else if ( one.kind == node_kind::ICON ) {

		paint_glyph ( ui, one, one.tinted ? one.color : style_color ( look, one.ink ), paint );

	} else if ( one.kind == node_kind::PICTURE ) {

		if ( one.rooted ? !paint_rooted ( one, paint ) : !graphics::canvas_picture ( paint, one.words, one.x, one.y, one.width, one.height ) )
			paint_glyph ( ui, one, one.tinted ? one.color : style_color ( look, one.ink ), paint );

	} else if ( one.kind == node_kind::PROGRESS ) {

		float corner = stock::min ( look.radius, stock::floor ( one.height * 0.5f ) );
		float filled = stock::round ( stock::clamp ( one.amount, 0.0f, 1.0f ) * one.width );

		graphics::canvas_rounded ( paint, one.x, one.y, one.width, one.height, corner, style_color ( look, tone::CONTROL ) );

		if ( filled > 0.0f )
			graphics::canvas_rounded ( paint, one.x, one.y, filled, one.height, stock::min ( corner, stock::floor ( filled * 0.5f ) ), style_color ( look, tone::ACCENT_FILL ) );

	} else if ( one.kind == node_kind::GRIP ) {

		if ( one.hovered || one.pressed ) {

			const float* color = style_color ( look, one.pressed ? tone::ACCENT : tone::BORDER );

			if ( one.axis == node_axis::ROW )
				graphics::canvas_rectangle ( paint, one.x + stock::round ( ( one.width - GRIP_LINE ) * 0.5f ), one.y, GRIP_LINE, one.height, color );
			else
				graphics::canvas_rectangle ( paint, one.x, one.y + stock::round ( ( one.height - GRIP_LINE ) * 0.5f ), one.width, GRIP_LINE, color );

		}

	} else {

		if ( one.fill != tone::NONE ) {

			graphics::canvas_rounded ( paint, one.x, one.y, one.width, one.height, one.radius, style_color ( look, one.fill ) );

			if ( one.top_rounded && one.radius > 0.0f )
				graphics::canvas_rectangle ( paint, one.x, one.y + one.height - one.radius, one.width, one.radius, style_color ( look, one.fill ) );

		}

		if ( one.blocks || one.outlined )
			graphics::canvas_frame ( paint, one.x, one.y, one.width, one.height, one.radius, 1.0f, style_color ( look, tone::BORDER ) );

		if ( one.kind == node_kind::TEXT && one.inked )
			paint_words_in ( ui, one, one.words, one.color, paint, false );
		else if ( one.kind == node_kind::TEXT )
			paint_words ( ui, one, one.words, one.ink, paint, false );

	}

}

void gui::paint_selection ( const context& ui, const node& one, float edge, const float* color, graphics::canvas& paint ) {

	if ( !one.focused || one.anchor < 0 || one.anchor == one.caret )
		return;

	fonts::text_layout made;
	stock::list < fonts::text_strip > strips;
	float x = one.x + field_lead ( one ) - one.slide;

	field_layout ( ui, one, one.words, made );
	fonts::layout_strips ( made, stock::min ( one.anchor, one.caret ), stock::max ( one.anchor, one.caret ), strips );
	graphics::canvas_clip_push ( paint, one.x + field_lead ( one ), one.y, one.width - field_lead ( one ) - one.padding, one.height );

	for ( const fonts::text_strip& strip : strips )
		graphics::canvas_rectangle ( paint, x + strip.from, one.y + edge, strip.to - strip.from, one.height - edge * 2.0f, color );

	graphics::canvas_clip_pop ( paint );

}

void gui::paint_caret ( const context& ui, const node& one, float edge, float thick, const float* color, graphics::canvas& paint ) {

	if ( !one.focused || one.caret < 0 || ( !ui.font && !one.font ) )
		return;

	fonts::text_layout made;

	field_layout ( ui, one, one.words, made );

	float x = one.x + field_lead ( one ) - one.slide + stock::ceil ( fonts::layout_caret ( made, stock::min ( one.caret, one.words.size ( ) ) ) );

	graphics::canvas_rectangle ( paint, x, one.y + edge, thick, one.height - edge * 2.0f, color );

}

void gui::paint_words ( const context& ui, const node& one, const stock::text& words, tone ink, graphics::canvas& paint, bool centered ) {

	paint_words_in ( ui, one, words, style_color ( *ui.look, ink ), paint, centered );

}

void gui::paint_words_in ( const context& ui, const node& one, const stock::text& words, const float* ink, graphics::canvas& paint, bool centered ) {

	const fonts::face* font = one.font ? one.font : ui.font;
	uint32_t face = one.font ? one.face : ui.face;
	bool iconic = one.iconic && ( &words == &one.words || &words == &one.hint );
	bool bare = iconic && one.icon_only;
	float icon_size = one.icon_size > 0.0f ? one.icon_size : ICON_SIZE;
	float icon_width = one.flag != FLAGS_NONE ? FLAGS_WIDTH : icon_size;
	float lead = iconic ? icon_width + ( words.empty ( ) || bare ? 0.0f : ICON_GAP ) : 0.0f;

	if ( !font || ( words.empty ( ) && !iconic ) )
		return;

	fonts::text_layout made;
	fonts::text_style style;
	float arrow = one.kind == node_kind::CHOICE ? FLOATING_ARROW + ui.look->space_small : 0.0f;
	float room = one.width - one.padding * 2.0f - one.inset * ( one.left_inset ? 1.0f : 2.0f ) - lead - arrow;
	stock::text shown = bare ? stock::text ( ) : one.focused && one.kind == node_kind::FIELD ? words : one.numeric ? paint_fit_number ( ui, words, one.text_size, room, one.font ) : paint_fit ( ui, words, one.text_size, room, one.cut_start, one.cut_middle, one.font );

	style.size = one.text_size;

	if ( !shown.empty ( ) )
		fonts::layout_text ( *font, shown.get ( ), shown.size ( ), style, made );

	float x = one.x + one.padding + one.inset;
	float y = paint_text_top ( ui, one.text_size, one.y, one.height, made, one.font );

	if ( centered )
		x = one.x + stock::round ( ( one.width - lead - stock::ceil ( made.width ) ) * 0.5f );

	if ( iconic && !paint_flag ( one, x, paint ) )
		paint_icon ( ui, one.shape, x + stock::round ( ( icon_width - icon_size ) * 0.5f ), one.y + stock::round ( ( one.height - icon_size ) * 0.5f ), icon_size, one.tinted ? one.color : one.icon_ink != tone::NONE ? style_color ( *ui.look, one.icon_ink ) : ink, paint );

	if ( shown.empty ( ) )
		return;

	float cut = one.slide > 0.0f ? field_lead ( one ) : 0.0f;

	graphics::canvas_clip_push ( paint, one.x + cut, one.y, one.width - cut, one.height );
	graphics::canvas_text ( paint, *font, face, one.text_size, made, x + lead - one.slide, y, ink );
	graphics::canvas_clip_pop ( paint );

	if ( one.underlined ) {

		float thick = stock::max ( 1.0f, stock::round ( one.text_size / 16.0f ) );
		bool leftward = one.parent != NODES_NONE && ui.nodes [ one.parent ].leftward;

		graphics::canvas_rectangle ( paint, leftward ? one.x : one.x - one.under, stock::round ( y + made.ascent + one.text_size * 0.1f ), one.width + one.under, thick, ink );

	}

}

bool gui::paint_flag ( const node& one, float x, graphics::canvas& paint ) {

	if ( one.flag <= FLAGS_NONE || one.flag > FLAGS_COUNT )
		return false;

	const flag_row& row = flags_rows [ one.flag - 1 ];

	return graphics::canvas_picture_made ( paint, stock::text ( row.key ), row.maker, x, one.y + stock::round ( ( one.height - FLAGS_WIDTH ) * 0.5f ), FLAGS_WIDTH, FLAGS_WIDTH );

}

bool gui::paint_skinned ( const context& ui, const node& one, graphics::canvas& paint ) {

	if ( one.skin < 0 || !ui.skins || one.skin >= ui.skins->count ( ) || !ui.look )
		return false;

	skin_mix mixed;

	skin_blend ( *ui.look, ( *ui.skins ) [ one.skin ], one.focused || one.navigated, one.disabled, paint_ease ( one.glow ), paint_ease ( one.press_glow ), mixed );
	mixed.line = mixed.line > 0.0f ? stock::max ( 1.0f, stock::round ( mixed.line * ui.skin_scale ) ) : 0.0f;

	const float* ink = mixed.colors [ SKINS_INK ];
	const float* accent = mixed.colors [ SKINS_ACCENT ];

	if ( one.kind == node_kind::BOX || one.kind == node_kind::TEXT || one.kind == node_kind::BUTTON ) {

		paint_box ( one, one.radius, mixed, paint );

		if ( one.kind != node_kind::BOX )
			paint_words_in ( ui, one, one.words, ink, paint, one.kind == node_kind::BUTTON );

		return true;

	}

	if ( one.kind == node_kind::CHECK ) {

		float u = one.width / 18.0f;

		if ( one.selected ) {

			for ( int32_t i = 0; i < 4; i++ )
				mixed.colors [ SKINS_FILL ] [ i ] = accent [ i ];

		}

		paint_box ( one, one.radius, mixed, paint );

		if ( one.selected ) {

			graphics::canvas_line ( paint, one.x + 4.0f * u, one.y + 9.5f * u, one.x + 7.5f * u, one.y + 13.0f * u, 2.0f * u, ink );
			graphics::canvas_line ( paint, one.x + 7.5f * u, one.y + 13.0f * u, one.x + 14.0f * u, one.y + 5.5f * u, 2.0f * u, ink );

		}

		return true;

	}

	if ( one.kind == node_kind::SLIDER ) {

		float track = stock::max ( SLIDER_TRACK, stock::round ( one.height * 0.125f ) );
		float knob = stock::max ( SLIDER_THUMB, stock::round ( one.height * 0.25f ) );
		float middle = one.y + stock::round ( ( one.height - track ) * 0.5f );
		float thumb = one.x + stock::round ( one.amount * ( one.width - knob ) );
		float inset = stock::round ( one.height * 0.15f );

		graphics::canvas_rounded ( paint, one.x, middle, one.width, track, track * 0.5f, mixed.colors [ SKINS_FILL ] );
		graphics::canvas_rounded ( paint, one.x, middle, thumb - one.x + knob * 0.5f, track, track * 0.5f, accent );
		graphics::canvas_rounded ( paint, thumb, one.y + inset, knob, one.height - inset * 2.0f, stock::min ( one.radius, knob * 0.5f ), ink );

		if ( mixed.line > 0.0f && one.focused )
			graphics::canvas_frame ( paint, one.x, one.y, one.width, one.height, one.radius, mixed.line, mixed.colors [ SKINS_OUTLINE ] );

		return true;

	}

	if ( one.kind == node_kind::PROGRESS ) {

		float filled = stock::round ( stock::clamp ( one.amount, 0.0f, 1.0f ) * one.width );

		paint_box ( one, one.radius, mixed, paint );

		if ( filled > 0.0f )
			graphics::canvas_rounded ( paint, one.x, one.y, filled, one.height, stock::min ( one.radius, stock::floor ( filled * 0.5f ) ), accent );

		return true;

	}

	if ( one.kind == node_kind::FIELD ) {

		float picked [ 4 ] = { accent [ 0 ], accent [ 1 ], accent [ 2 ], accent [ 3 ] * 0.4f };

		paint_box ( one, one.radius, mixed, paint );
		paint_selection ( ui, one, stock::round ( one.height * 0.2f ), picked, paint );

		if ( !one.focused && one.words.empty ( ) ) {

			float dim [ 4 ] = { ink [ 0 ], ink [ 1 ], ink [ 2 ], ink [ 3 ] * 0.5f };

			paint_words_in ( ui, one, one.hint, dim, paint, false );

		} else {

			paint_words_in ( ui, one, one.words, ink, paint, false );

		}

		paint_caret ( ui, one, stock::round ( one.height * 0.2f ), stock::max ( 1.0f, ui.skin_scale ), ink, paint );

		return true;

	}

	return false;

}

bool gui::paint_focus_skinned ( const context& ui, const node& one ) {

	if ( one.skin < 0 || !ui.skins || one.skin >= ui.skins->count ( ) )
		return false;

	const skin_state& focused = ( *ui.skins ) [ one.skin ].states [ SKINS_FOCUSED ];
	bool any = focused.lined;

	for ( int32_t c = 0; c < SKINS_COLORS; c++ )
		any = any || focused.colors [ c ].set;

	return any;

}

void gui::paint_box ( const node& one, float radius, const skin_mix& mixed, graphics::canvas& paint ) {

	if ( mixed.colors [ SKINS_FILL ] [ 3 ] > 0.002f )
		graphics::canvas_rounded ( paint, one.x, one.y, one.width, one.height, radius, mixed.colors [ SKINS_FILL ] );

	if ( mixed.line > 0.0f && mixed.colors [ SKINS_OUTLINE ] [ 3 ] > 0.002f )
		graphics::canvas_frame ( paint, one.x, one.y, one.width, one.height, radius, mixed.line, mixed.colors [ SKINS_OUTLINE ] );

}

bool gui::paint_rooted ( const node& one, graphics::canvas& paint ) {

	const float center [ 2 ] = { one.x + one.width * 0.5f, one.y + one.height * 0.5f };
	const float size [ 2 ] = { one.width, one.height };
	const float window [ 4 ] = { 0.0f, 0.0f, 1.0f, 1.0f };
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

	return !one.words.empty ( ) && graphics::canvas_game_picture ( paint, one.words, center, size, 0.0f, window, one.tinted ? one.color : white, false, false, true );

}

void gui::paint_glyph ( const context& ui, const node& one, const float* ink, graphics::canvas& paint ) {

	float room = stock::min ( one.width, one.height );
	float size = one.icon_size > 0.0f ? stock::min ( one.icon_size, room ) : room;

	paint_icon ( ui, one.shape, one.x + stock::round ( ( one.width - size ) * 0.5f ), one.y + stock::round ( ( one.height - size ) * 0.5f ), size, ink, paint );

}

void gui::paint_icon ( const context& ui, glyph shape, float x, float y, float size, const float* ink, graphics::canvas& paint ) {

	uint32_t code = icon_code ( shape );

	if ( shape == glyph::LOGO && ui.look ) {

		paint_logo ( *ui.look, x, y, size, paint );

		return;

	}

	if ( !ui.icons || code == 0 || fonts::face_glyph ( *ui.icons, code ) == 0 ) {

		paint_drawn ( shape, x, y, size, ink, paint );

		return;

	}

	char letters [ 8 ] = { };
	int32_t count = stock::utf8_write ( code, letters );
	fonts::text_layout made;
	fonts::text_style style;

	style.size = size;
	fonts::layout_text ( *ui.icons, letters, count, style, made );
	graphics::canvas_text ( paint, *ui.icons, ui.icon_face, size, made, x + stock::round ( ( size - made.width ) * 0.5f ), y + stock::round ( ( size - made.line_height ) * 0.5f ), ink );

}

float gui::paint_text_top ( const context& ui, float size, float top, float height, const fonts::text_layout& made, const fonts::face* given ) {

	const fonts::face* font = given ? given : ui.font;

	if ( font && font->cap_height > 0 && font->units_per_em > 0 && made.lines <= 1 && made.ascent > 0.0f ) {

		float cap = size * static_cast < float > ( font->cap_height ) / static_cast < float > ( font->units_per_em );

		return stock::round ( top + height * 0.5f + cap * 0.5f - made.ascent );

	}

	return top + stock::round ( ( height - stock::ceil ( stock::max ( made.height, made.line_height ) ) ) * 0.5f );

}

float gui::paint_ease ( float amount ) {

	float t = stock::clamp ( amount, 0.0f, 1.0f );

	return t * t * ( 3.0f - 2.0f * t );

}

bool gui::paint_shade ( const theme& look, const node& one, tone rest, float* out ) {

	const float* hover = style_color ( look, one.hover_fill != tone::NONE ? one.hover_fill : tone::CONTROL_HOVER );
	const float* press = style_color ( look, one.hover_fill != tone::NONE ? one.hover_fill : tone::CONTROL_PRESS );
	const float* base = rest == tone::NONE ? hover : style_color ( look, rest );
	float lit = paint_ease ( one.glow );
	float held = paint_ease ( one.press_glow );
	float deeper = one.hover_fill != tone::NONE ? 0.82f : 1.0f;

	for ( int32_t i = 0; i < 3; i++ ) {

		float now = base [ i ] + ( hover [ i ] - base [ i ] ) * lit;

		out [ i ] = now + ( press [ i ] * deeper - now ) * held;

	}

	float alpha = rest == tone::NONE ? hover [ 3 ] * stock::max ( lit, held ) : base [ 3 ];

	out [ 3 ] = alpha;

	return alpha > 0.002f;

}

float gui::paint_across ( const context& ui, const node& one ) {

	if ( !one.across || one.parent == NODES_NONE )
		return one.width;

	const node& over = ui.nodes [ one.parent ];

	return over.x + over.width - one.x;

}

void gui::paint_back ( const theme& look, const node& one, tone rest, graphics::canvas& paint ) {

	float color [ 4 ] = { };

	if ( paint_shade ( look, one, rest, color ) )
		graphics::canvas_rounded ( paint, one.x, one.y, one.width, one.height, one.square ? 0.0f : look.radius, color );

}

void gui::paint_logo ( const theme& look, float x, float y, float size, graphics::canvas& paint ) {

	const float* mark = style_color ( look, tone::TEXT );
	float u = size / PAINT_LOGO_UNITS;
	float cx = x + size * 0.5f;
	float cy = y + size * 0.5f;

	graphics::canvas_frame ( paint, cx - 48.5f * u, cy - 48.5f * u, 97.0f * u, 97.0f * u, 48.5f * u, 11.5f * u, mark );
	graphics::canvas_rounded ( paint, cx - 16.5f * u, cy - 22.5f * u, 15.0f * u, 45.0f * u, 1.5f * u, mark );
	graphics::canvas_rounded ( paint, cx - 16.5f * u, cy + 7.5f * u, 33.0f * u, 15.0f * u, 1.5f * u, mark );

	for ( int32_t i = 0; i < PAINT_LOGO_TEETH; i++ ) {

		float angle = static_cast < float > ( i ) * 6.2831853f / PAINT_LOGO_TEETH;
		float tooth_x = cx + stock::cos ( angle ) * 52.5f * u;
		float tooth_y = cy + stock::sin ( angle ) * 52.5f * u;
		graphics::shape made = graphics::shape_rectangle ( tooth_x - 6.0f * u, tooth_y - 8.2f * u, 12.0f * u, 16.4f * u, mark );

		made.angle = angle;
		graphics::canvas_shape ( paint, made );

	}

}

void gui::paint_hexagon ( graphics::canvas& paint, float cx, float cy, float radius, const float* ink ) {

	float half = radius * 0.5f;
	float wide = radius * 0.8660254f;

	for ( int32_t i = 0; i < 3; i++ ) {

		graphics::shape made = graphics::shape_rectangle ( cx - wide, cy - half, wide * 2.0f, radius, ink );

		made.angle = static_cast < float > ( i ) * 1.0471976f;
		graphics::canvas_shape ( paint, made );

	}

}

void gui::paint_drawn ( glyph shape, float x, float y, float size, const float* ink, graphics::canvas& paint ) {

	if ( shape == glyph::MINIMIZE ) {

		graphics::canvas_rectangle ( paint, x, y + stock::floor ( size * 0.5f ), size, 1.0f, ink );

		return;

	}

	if ( shape == glyph::MAXIMIZE ) {

		graphics::canvas_frame ( paint, x, y, size, size, 1.5f, 1.0f, ink );

		return;

	}

	if ( shape == glyph::RESTORE ) {

		float inner = size - 2.0f;

		graphics::canvas_frame ( paint, x, y + 2.0f, inner, inner, 1.5f, 1.0f, ink );
		graphics::canvas_rectangle ( paint, x + 2.0f, y, inner - 1.0f, 1.0f, ink );
		graphics::canvas_rectangle ( paint, x + size - 1.0f, y + 1.0f, 1.0f, inner - 1.0f, ink );

		return;

	}

	if ( shape == glyph::CLOSE_WINDOW ) {

		graphics::canvas_line ( paint, x, y, x + size, y + size, 1.0f, ink );
		graphics::canvas_line ( paint, x + size, y, x, y + size, 1.0f, ink );

		return;

	}

	if ( shape == glyph::SOURCE && graphics::canvas_picture_made ( paint, stock::text ( LOGOS_CPP_KEY ), logos_cpp_pixels, x, y, size, size ) )
		return;

	if ( shape == glyph::SOURCE ) {

		float u = size / STROKES_GRID;
		float bright = ink [ 0 ] * 0.299f + ink [ 1 ] * 0.587f + ink [ 2 ] * 0.114f;
		float mark = bright > 0.6f ? 0.08f : 1.0f;
		float letters [ 4 ] = { mark, mark, mark, ink [ 3 ] };
		float arm = 0.85f * u;
		float thick = stock::max ( 1.0f, 0.85f * u );

		paint_hexagon ( paint, x + 8.0f * u, y + 8.0f * u, 7.75f * u, ink );
		graphics::canvas_frame ( paint, x + 2.75f * u, y + 4.0f * u, 8.0f * u, 8.0f * u, 4.0f * u, 1.9f * u, letters );
		graphics::canvas_rectangle ( paint, x + 8.0f * u, y + 6.4f * u, 2.75f * u, 3.2f * u, ink );

		for ( int32_t i = 0; i < 2; i++ ) {

			float cx = x + ( 10.9f + 2.25f * static_cast < float > ( i ) ) * u;
			float cy = y + 8.0f * u;

			graphics::canvas_rectangle ( paint, cx - arm, cy - thick * 0.5f, arm * 2.0f, thick, letters );
			graphics::canvas_rectangle ( paint, cx - thick * 0.5f, cy - arm, thick, arm * 2.0f, letters );

		}

		return;

	}

	strokes_draw ( shape, x, y, size, ink, paint );

}

stock::text gui::paint_fit_number ( const context& ui, const stock::text& words, float size, float room, const fonts::face* font ) {

	float width = 0.0f;
	float tall = 0.0f;
	double value = 0.0;

	layout_text ( ui, words.get ( ), size, width, tall, font );

	if ( width <= room + 0.5f )
		return words;

	if ( number_read ( words, value ) ) {

		for ( int32_t decimals = PAINT_DECIMALS_MOST; decimals >= 0; decimals-- ) {

			stock::text tried = stock::writer ( ).fixed ( value, decimals ).take ( );
			double kept = 0.0;

			layout_text ( ui, tried.get ( ), size, width, tall, font );

			if ( width <= room + 0.5f && number_read ( tried, kept ) && ( kept != 0.0 || value == 0.0 ) )
				return tried;

		}

	}

	return paint_fit ( ui, words, size, room, false, false, font );

}

stock::text gui::paint_fit_middle ( const context& ui, const stock::text& words, float size, float room, const fonts::face* font ) {

	const uint8_t* letters = reinterpret_cast < const uint8_t* > ( words.get ( ) );
	float width = 0.0f;
	float tall = 0.0f;
	int32_t low = 0;
	int32_t high = words.size ( );
	stock::text best = stock::text ( PAINT_DOTS );

	while ( low <= high ) {

		int32_t kept = ( low + high ) / 2;
		int32_t head = ( kept + 1 ) / 2;
		int32_t tail = kept - head;

		while ( head > 0 && head < words.size ( ) && ( letters [ head ] & 0xC0 ) == 0x80 )
			head--;

		int32_t from = words.size ( ) - tail;

		while ( from < words.size ( ) && ( letters [ from ] & 0xC0 ) == 0x80 )
			from++;

		stock::text tried = stock::text ( stock::writer ( ).add ( words.part ( 0, head ) ).add ( PAINT_DOTS ).add ( words.part ( from, words.size ( ) - from ) ).get ( ) );

		layout_text ( ui, tried.get ( ), size, width, tall, font );

		if ( width <= room + 0.5f ) {

			best = tried;
			low = kept + 1;

		} else {

			high = kept - 1;

		}

	}

	return best;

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

stock::text gui::paint_fit ( const context& ui, const stock::text& words, float size, float room, bool from_end, bool both_ends, const fonts::face* font ) {

	float width = 0.0f;
	float tall = 0.0f;

	layout_text ( ui, words.get ( ), size, width, tall, font );

	if ( width <= room + 0.5f || words.find ( "\n" ) >= 0 )
		return words;

	if ( both_ends )
		return paint_fit_middle ( ui, words, size, room, font );

	const uint8_t* letters = reinterpret_cast < const uint8_t* > ( words.get ( ) );

	if ( from_end ) {

		int32_t first = 0;
		int32_t last = words.size ( );

		while ( first < last ) {

			int32_t middle = ( first + last ) / 2;
			stock::text tried = stock::text ( stock::writer ( ).add ( PAINT_DOTS ).add ( words.part ( middle, words.size ( ) - middle ) ).get ( ) );

			layout_text ( ui, tried.get ( ), size, width, tall, font );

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

		layout_text ( ui, tried.get ( ), size, width, tall, font );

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