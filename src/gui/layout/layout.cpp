#include "gui/layout/layout.h"
#include "fonts/text/layout/layout.h"
#include "stock/math/scalar/scalar.h"
#include "gui/widgets/menu/menu.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/icon/icon.h"
#include "gui/languages/flags/flags.h"
#include "stock/containers/sorting/sorting.h"

void gui::layout_measure ( context& ui, int32_t at ) {

	node& one = ui.nodes [ at ];
	float main = 0.0f;
	float cross = 0.0f;
	int32_t children = 0;

	for ( int32_t child = one.first; child != NODES_NONE; child = ui.nodes [ child ].next ) {

		layout_measure ( ui, child );

		const node& inner = ui.nodes [ child ];

		if ( layout_apart ( inner ) )
			continue;

		float along = one.axis == node_axis::ROW ? inner.measured_width : inner.measured_height;
		float across = one.axis == node_axis::ROW ? inner.measured_height : inner.measured_width;

		main += along;
		cross = stock::max ( cross, across );
		children++;

	}

	if ( children > 1 )
		main += one.gap * static_cast < float > ( children - 1 );

	float content_width = one.axis == node_axis::ROW ? main : cross;
	float content_height = one.axis == node_axis::ROW ? cross : main;

	if ( one.flows ) {

		float known = one.want_width > 0.0f ? one.want_width : one.last_width > 0.0f ? one.last_width : ui.width;
		float wide = 0.0f;

		layout_flow ( ui, at, 0.0f, 0.0f, NODES_FAR, false, content_width, wide );
		layout_flow ( ui, at, 0.0f, 0.0f, known - ( one.padding + one.inset ) * 2.0f, false, wide, content_height );

	}

	if ( one.wraps ) {

		float known = one.last_width > 0.0f ? one.last_width : ui.width;
		int32_t columns = layout_columns ( one, known );
		int32_t rows = ( children + columns - 1 ) / columns;

		content_width = one.columns > 0 ? 0.0f : one.cell_width;
		content_height = rows > 0 ? static_cast < float > ( rows ) * layout_cell_height ( one, known ) + static_cast < float > ( rows - 1 ) * one.gap : 0.0f;

	}

	if ( one.kind == node_kind::TEXT || one.kind == node_kind::BUTTON || one.kind == node_kind::SELECTABLE || one.kind == node_kind::FIELD || one.kind == node_kind::TAB || one.kind == node_kind::CHOICE ) {

		float width = 0.0f;
		float height = 0.0f;

		layout_text ( ui, one.words.get ( ), one.text_size, width, height, one.font );
		content_width = stock::max ( content_width, width );
		content_height = stock::max ( content_height, height );

		if ( one.kind == node_kind::CHOICE )
			content_width += FLOATING_ARROW + ( ui.look ? ui.look->space_small : 4.0f );

		if ( one.kind == node_kind::FIELD && !one.hint.empty ( ) ) {

			layout_text ( ui, one.hint.get ( ), one.text_size, width, height, one.font );
			content_width = stock::max ( content_width, width );

		}

	} else if ( one.kind == node_kind::MENU_ITEM ) {

		float width = 0.0f;
		float height = 0.0f;
		float keys = 0.0f;

		layout_text ( ui, one.words.get ( ), one.text_size, width, height );
		layout_text ( ui, one.hint.get ( ), one.text_size, keys, height );
		content_width = stock::max ( content_width, width + ( keys > 0.0f || one.leads ? MENU_KEYS_GAP + keys : 0.0f ) );
		content_height = stock::max ( content_height, height );

	} else if ( one.kind == node_kind::SLIDER ) {

		content_height = stock::max ( content_height, ui.look ? ui.look->control_height : 28.0f );

	}

	if ( one.iconic ) {

		float icon_width = one.flag != FLAGS_NONE ? FLAGS_WIDTH : ICON_SIZE;

		content_width = one.icon_only ? icon_width : content_width + icon_width + ( one.words.empty ( ) && one.hint.empty ( ) ? 0.0f : ICON_GAP );
		content_height = stock::max ( content_height, ICON_SIZE );

	}

	if ( one.scrolls ) {

		bool sideways = one.axis == node_axis::ROW;

		( sideways ? content_width : content_height ) = 0.0f;

		if ( one.bar_room )
			( sideways ? content_height : content_width ) += LAYOUT_SCROLL_ROOM;

	}

	one.measured_width = one.want_width > 0.0f ? one.want_width : layout_snap ( content_width + ( one.padding + one.inset ) * 2.0f );
	one.measured_height = one.want_height > 0.0f ? one.want_height : layout_snap ( content_height + one.padding * 2.0f );

}

float gui::layout_space ( const context& ui, const node& one ) {

	const fonts::face* font = one.font ? one.font : ui.font;

	if ( !font || font->units_per_em <= 0 )
		return one.text_size * 0.25f;

	return static_cast < float > ( fonts::face_glyph_metrics ( *font, fonts::face_glyph ( *font, ' ' ) ).advance ) * one.text_size / static_cast < float > ( font->units_per_em );

}

float gui::layout_base ( const context& ui, const node& one, const node& holder ) {

	const node& from = one.kind == node_kind::TEXT ? one : holder;
	const fonts::face* font = from.font ? from.font : ui.font;
	float cap = font && font->cap_height > 0 && font->units_per_em > 0 ? static_cast < float > ( font->cap_height ) / static_cast < float > ( font->units_per_em ) : LAYOUT_CAP;

	return stock::round ( ( one.measured_height + from.text_size * cap ) * 0.5f );

}

void gui::layout_flow ( context& ui, int32_t at, float x, float y, float room, bool place, float& wide, float& tall ) {

	stock::list < int32_t > line;
	stock::list < float > lefts;
	float pen = 0.0f;
	float top = 0.0f;
	int32_t lines = 0;
	int32_t before = NODES_NONE;
	const node& holder = ui.nodes [ at ];
	float blank = holder.text_size * 1.25f;

	wide = 0.0f;

	auto finish = [ & ] ( ) {

		float above = 0.0f;
		float below = 0.0f;

		for ( int32_t child : line ) {

			const node& inner = ui.nodes [ child ];
			float base = holder.worded ? layout_base ( ui, inner, holder ) : inner.measured_height;

			above = stock::max ( above, base );
			below = stock::max ( below, inner.measured_height - base );

		}

		float high = line.empty ( ) ? blank : above + below;
		float shift = 0.0f;

		if ( holder.worded && holder.align == node_align::CENTER )
			shift = stock::max ( 0.0f, ( room - pen ) * 0.5f );
		else if ( holder.worded && holder.align == node_align::END )
			shift = stock::max ( 0.0f, room - pen );

		top += lines > 0 ? holder.gap : 0.0f;

		for ( int32_t i = 0; place && i < line.count ( ); i++ ) {

			const node& inner = ui.nodes [ line [ i ] ];
			float left = holder.leftward ? room - shift - lefts [ i ] - inner.measured_width : shift + lefts [ i ];
			float down = high - inner.measured_height;
			float height = inner.measured_height;

			if ( holder.worded )
				down = above - layout_base ( ui, inner, holder );
			else if ( holder.align == node_align::START )
				down = 0.0f;
			else if ( holder.align == node_align::CENTER )
				down *= 0.5f;

			if ( !holder.worded && holder.align == node_align::STRETCH && inner.want_height <= 0.0f ) {

				down = 0.0f;
				height = high;

			}

			layout_arrange ( ui, line [ i ], x + left, y + top + down, inner.measured_width, height );

		}

		wide = stock::max ( wide, pen );
		top += high;
		lines++;
		pen = 0.0f;
		line.clear ( );
		lefts.clear ( );

	};

	auto lead = [ & ] ( const node& one ) {

		return holder.worded ? static_cast < float > ( one.spaces ) * layout_space ( ui, one ) : holder.gap;

	};

	for ( int32_t child = holder.first; child != NODES_NONE; child = ui.nodes [ child ].next ) {

		node& inner = ui.nodes [ child ];

		if ( layout_apart ( inner ) )
			continue;

		for ( int32_t i = 0; i < inner.breaks; i++ )
			finish ( );

		bool first = line.empty ( );
		float ahead = first && ( inner.breaks == 0 || !holder.worded ) ? 0.0f : lead ( inner );

		if ( !first && !inner.glued ) {

			float whole = pen + ahead + inner.measured_width;

			for ( int32_t next = inner.next; next != NODES_NONE && ui.nodes [ next ].glued; next = ui.nodes [ next ].next )
				whole += lead ( ui.nodes [ next ] ) + ui.nodes [ next ].measured_width;

			if ( whole > room + 0.5f ) {

				finish ( );
				first = true;
				ahead = 0.0f;

			}

		}

		if ( place && inner.underlined )
			inner.under = !first && before != NODES_NONE && ui.nodes [ before ].link == inner.link ? ahead : 0.0f;

		line.push ( child );
		lefts.push ( pen + ahead );
		pen += ahead + inner.measured_width;
		before = child;

	}

	if ( !line.empty ( ) )
		finish ( );

	tall = top;

}

void gui::layout_arrange ( context& ui, int32_t at, float x, float y, float width, float height ) {

	node& one = ui.nodes [ at ];

	one.x = layout_snap ( x );
	one.y = layout_snap ( y );
	one.width = layout_snap ( width );
	one.height = layout_snap ( height );

	if ( one.numeric && one.width < LAYOUT_NARROW )
		one.inset = 0.0f;

	bool row = one.axis == node_axis::ROW;
	float inner_x = one.x + one.padding + one.inset;
	float inner_y = one.y + one.padding;
	float inner_width = stock::max ( 0.0f, one.width - ( one.padding + one.inset ) * 2.0f );
	float inner_height = stock::max ( 0.0f, one.height - one.padding * 2.0f );
	float used = 0.0f;
	float weights = 0.0f;
	float shrinks = 0.0f;
	int32_t children = 0;

	for ( int32_t child = one.first; child != NODES_NONE; child = ui.nodes [ child ].next ) {

		const node& inner = ui.nodes [ child ];

		if ( layout_apart ( inner ) )
			continue;

		used += row ? inner.measured_width : inner.measured_height;
		weights += inner.grow;
		shrinks += ( row ? inner.measured_width : inner.measured_height ) * inner.shrink;
		children++;

	}

	if ( children > 1 )
		used += one.gap * static_cast < float > ( children - 1 );

	float free = stock::max ( 0.0f, ( row ? inner_width : inner_height ) - used );
	float over = stock::max ( 0.0f, used - ( row ? inner_width : inner_height ) );
	float cap = over > 0.0f && weights <= 0.0f && shrinks > 0.0f ? layout_cap ( ui, at, row, over ) : NODES_FAR;
	float place = row ? inner_x : inner_y;
	float given = 0.0f;
	float clip_x = one.clip_x;
	float clip_y = one.clip_y;
	float clip_right = one.clip_right;
	float clip_bottom = one.clip_bottom;

	if ( one.scrolls ) {

		float& beside = row ? inner_height : inner_width;

		one.content = used;
		one.scroll = layout_snap ( stock::clamp ( one.scroll, 0.0f, over ) );

		if ( over > 0.0f )
			beside = stock::max ( 0.0f, beside - LAYOUT_SCROLL_ROOM );

		place -= one.scroll;
		over = 0.0f;
		clip_x = stock::max ( clip_x, one.x );
		clip_y = stock::max ( clip_y, one.y );
		clip_right = stock::min ( clip_right, one.x + one.width );
		clip_bottom = stock::min ( clip_bottom, one.y + one.height );

	}

	if ( one.flows ) {

		float wide = 0.0f;
		float tall = 0.0f;

		for ( int32_t child = one.first; child != NODES_NONE; child = ui.nodes [ child ].next ) {

			node& inner = ui.nodes [ child ];

			inner.clip_x = clip_x;
			inner.clip_y = clip_y;
			inner.clip_right = clip_right;
			inner.clip_bottom = clip_bottom;

			if ( inner.anchored )
				layout_anchor ( ui, child, inner_x, inner_y, inner_width, inner_height );
			else if ( inner.placed )
				layout_arrange ( ui, child, inner.place_x, inner.place_y, inner.measured_width, inner.measured_height );

		}

		layout_flow ( ui, at, inner_x, inner_y, inner_width, true, wide, tall );

		return;

	}

	if ( one.wraps ) {

		int32_t columns = layout_columns ( one, one.width );
		float cell_width = layout_cell_width ( one, one.width );
		float cell_height = layout_cell_height ( one, one.width );
		int32_t index = 0;

		for ( int32_t child = one.first; child != NODES_NONE; child = ui.nodes [ child ].next ) {

			node& inner = ui.nodes [ child ];

			inner.clip_x = clip_x;
			inner.clip_y = clip_y;
			inner.clip_right = clip_right;
			inner.clip_bottom = clip_bottom;

			if ( inner.anchored ) {

				layout_anchor ( ui, child, inner_x, inner_y, inner_width, inner_height );

				continue;

			}

			if ( inner.placed ) {

				layout_arrange ( ui, child, inner.place_x, inner.place_y, inner.measured_width, inner.measured_height );

				continue;

			}

			float cell_x = inner_x + static_cast < float > ( index % columns ) * ( cell_width + one.gap );
			float cell_y = place + static_cast < float > ( index / columns ) * ( cell_height + one.gap );

			layout_arrange ( ui, child, cell_x, cell_y, cell_width, cell_height );
			index++;

		}

		return;

	}

	for ( int32_t child = one.first; child != NODES_NONE; child = ui.nodes [ child ].next ) {

		node& inner = ui.nodes [ child ];

		inner.clip_x = clip_x;
		inner.clip_y = clip_y;
		inner.clip_right = clip_right;
		inner.clip_bottom = clip_bottom;

		if ( inner.anchored ) {

			layout_anchor ( ui, child, inner_x, inner_y, inner_width, inner_height );

			continue;

		}

		if ( inner.placed ) {

			layout_arrange ( ui, child, inner.place_x, inner.place_y, inner.measured_width, inner.measured_height );

			continue;

		}

		float along = row ? inner.measured_width : inner.measured_height;
		float across = row ? inner.measured_height : inner.measured_width;
		float room = row ? inner_height : inner_width;

		if ( weights > 0.0f && inner.grow > 0.0f ) {

			float share = layout_snap ( free * inner.grow / weights );

			if ( inner.next == NODES_NONE || given + share > free )
				share = free - given;

			along += share;
			given += share;

		}

		if ( over > 0.0f && weights > 0.0f && inner.grow > 0.0f )
			along = stock::max ( 0.0f, along - layout_snap ( over * inner.grow / weights ) );
		else if ( inner.shrink > 0.0f )
			along = stock::min ( along, cap );

		float offset = 0.0f;

		if ( one.align != node_align::STRETCH && across > room )
			across = room;

		if ( one.align == node_align::STRETCH && ( row ? inner.want_height : inner.want_width ) <= 0.0f )
			across = room;
		else if ( one.align == node_align::CENTER )
			offset = layout_snap ( ( room - across ) * 0.5f );
		else if ( one.align == node_align::END )
			offset = room - across;

		if ( row )
			layout_arrange ( ui, child, place, inner_y + offset, along, across );
		else
			layout_arrange ( ui, child, inner_x + offset, place, across, along );

		place += along + one.gap;

	}

}

float gui::layout_cell_width ( const node& one, float width ) {

	if ( one.columns <= 0 )
		return one.cell_width;

	float room = width - ( one.padding + one.inset ) * 2.0f - one.gap * static_cast < float > ( one.columns - 1 );

	return stock::max ( 0.0f, stock::floor ( room / static_cast < float > ( one.columns ) ) );

}

float gui::layout_cell_height ( const node& one, float width ) {

	return one.cell_height > 0.0f ? one.cell_height : layout_cell_width ( one, width );

}

bool gui::layout_apart ( const node& one ) {

	return one.placed || one.anchored;

}

void gui::layout_anchor ( context& ui, int32_t at, float x, float y, float width, float height ) {

	const node& one = ui.nodes [ at ];

	if ( one.bleed && !ui.nodes.empty ( ) ) {

		x = ui.nodes [ 0 ].x;
		y = ui.nodes [ 0 ].y;
		width = ui.nodes [ 0 ].width;
		height = ui.nodes [ 0 ].height;

	}

	float wide = one.stretch_x ? stock::max ( 0.0f, width - one.anchor_dx * 2.0f ) : one.measured_width;
	float tall = one.stretch_y ? stock::max ( 0.0f, height - one.anchor_dy * 2.0f ) : one.measured_height;
	float left = one.stretch_x ? x + one.anchor_dx : x + ( width - wide ) * one.anchor_x + one.anchor_dx;
	float top = one.stretch_y ? y + one.anchor_dy : y + ( height - tall ) * one.anchor_y + one.anchor_dy;

	layout_arrange ( ui, at, left, top, wide, tall );

}

int32_t gui::layout_columns ( const node& one, float width ) {

	if ( one.columns > 0 )
		return one.columns;

	float inner = width - ( one.padding + one.inset ) * 2.0f;
	float step = one.cell_width + one.gap;

	if ( step <= 0.0f )
		return 1;

	return stock::max ( 1, static_cast < int32_t > ( ( inner + one.gap ) / step ) );

}

float gui::layout_cap ( const context& ui, int32_t at, bool row, float over ) {

	stock::list < float > sizes;

	for ( int32_t child = ui.nodes [ at ].first; child != NODES_NONE; child = ui.nodes [ child ].next ) {

		const node& inner = ui.nodes [ child ];

		if ( !layout_apart ( inner ) && inner.shrink > 0.0f )
			sizes.push ( row ? inner.measured_width : inner.measured_height );

	}

	stock::sort_stable ( sizes, [ ] ( float a, float b ) {

		return a > b;

	} );

	for ( int32_t k = 1; k <= sizes.count ( ); k++ ) {

		float level = k < sizes.count ( ) ? sizes [ k ] : 0.0f;
		float cut = 0.0f;

		for ( int32_t i = 0; i < k; i++ )
			cut += sizes [ i ] - level;

		if ( cut >= over )
			return stock::floor ( level + ( cut - over ) / static_cast < float > ( k ) );

	}

	return 0.0f;

}

void gui::layout_text ( const context& ui, const char* words, float size, float& width, float& height, const fonts::face* font ) {

	const fonts::face* used = font ? font : ui.font;

	width = 0.0f;
	height = 0.0f;

	if ( !used || !words || !words [ 0 ] )
		return;

	fonts::text_layout made;
	fonts::text_style style;

	style.size = size;
	fonts::layout_text ( *used, words, stock::length ( words ), style, made );
	width = stock::ceil ( made.width );
	height = stock::ceil ( stock::max ( made.height, made.line_height ) );

}

float gui::layout_snap ( float value ) {

	return stock::round ( value );

}