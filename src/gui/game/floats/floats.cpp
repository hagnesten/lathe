#include "gui/game/floats/floats.h"
#include "gui/widgets/boxes/boxes.h"
#include "stock/math/scalar/scalar.h"

int32_t gui::floats_open ( stage& on, const char* key, int32_t index, bool under ) {

	context& ui = on.ui;

	nodes_push ( ui, on.safe_at );

	int32_t at = column ( ui, key, on.scaled.space_small, 0.0f, index );
	stage_float made;

	made.node = at;
	made.under = under;
	ui.nodes [ at ].placed = true;
	on.floats.push ( made );

	return at;

}

bool gui::floats_close ( stage& on, int32_t at ) {

	for ( const stage_float& one : on.floats ) {

		if ( one.node != at )
			continue;

		nodes_pop ( on.ui );

		return true;

	}

	return false;

}

void gui::floats_place ( stage& on, int32_t at, float x, float y, float width, float height ) {

	const float* room = on.safe_box;
	node& one = on.ui.nodes [ at ];

	one.place_x = stock::round ( stock::clamp ( x, room [ 0 ], stock::max ( room [ 0 ], room [ 0 ] + room [ 2 ] - width ) ) );
	one.place_y = stock::round ( stock::clamp ( y, room [ 1 ], stock::max ( room [ 1 ], room [ 1 ] + room [ 3 ] - height ) ) );

}

const gui::node* gui::floats_last ( const stage& on ) {

	return on.last >= 0 && on.last < on.ui.nodes.count ( ) ? nodes_before ( on.ui, on.ui.nodes [ on.last ].id ) : nullptr;

}

int32_t gui::floats_tip ( stage& on, const char* key ) {

	const node* of = floats_last ( on );

	if ( !of || on.tip_seen || on.held.moving || !stage_live ( on ) || on.ui.focus == of->id )
		return NODES_NONE;

	bool over = on.steering ? on.steered == of->id : on.ui.pointer.inside && !on.ui.pointer.down && nodes_hit ( on.ui.pointer, *of );

	if ( !over )
		return NODES_NONE;

	on.tip_seen = true;

	if ( on.tip_id != of->id ) {

		on.tip_id = of->id;
		on.tip_since = on.ui.pointer.time;

	}

	if ( on.ui.pointer.time - on.tip_since < FLOATS_TIP_DELAY )
		return NODES_NONE;

	const node anchor = *of;
	int32_t at = floats_open ( on, key [ 0 ] ? key : "tip", static_cast < int32_t > ( anchor.id ^ ( anchor.id >> 32 ) ), false );
	node& one = on.ui.nodes [ at ];
	const node* before = nodes_before ( on.ui, one.id );
	float gap = stage_length ( on, FLOATS_GAP );

	one.fill = tone::RAISED;
	one.outlined = true;
	one.radius = on.scaled.radius;
	one.padding = on.scaled.space;
	one.inset = on.scaled.space;

	if ( !before ) {

		one.place_x = on.ui.width * 2.0f;

		return at;

	}

	float y = anchor.y + anchor.height + gap;

	if ( y + before->height > on.safe_box [ 1 ] + on.safe_box [ 3 ] )
		y = anchor.y - gap - before->height;

	floats_place ( on, at, on.steering ? anchor.x : on.ui.pointer.x, y, before->width, before->height );

	return at;

}

int32_t gui::floats_marker ( stage& on, const lathe::ui_item& item, const char* key, lathe::ui_result& out ) {

	const float* room = on.safe_box;

	if ( !stock::is_finite ( item.width ) || !stock::is_finite ( item.height ) )
		return NODES_NONE;

	int32_t at = floats_open ( on, key, item.index, true );
	node& one = on.ui.nodes [ at ];
	const node* before = nodes_before ( on.ui, one.id );
	float width = before ? before->width : 0.0f;
	float height = before ? before->height : 0.0f;
	float x = item.width * on.ui.width;
	float y = item.height * on.ui.height;

	one.align = node_align::CENTER;

	if ( !before )
		one.place_x = on.ui.width * 2.0f;
	else if ( item.value == 0.0f )
		one.place_x = stock::round ( x - width * 0.5f );

	one.place_y = stock::round ( y - height );

	if ( item.value == 0.0f || !before )
		return at;

	float middle [ 2 ] = { room [ 0 ] + room [ 2 ] * 0.5f, room [ 1 ] + room [ 3 ] * 0.5f };
	float half [ 2 ] = { stock::max ( ( room [ 2 ] - width ) * 0.5f, 1.0f ), stock::max ( ( room [ 3 ] - height ) * 0.5f, 1.0f ) };
	float away [ 2 ] = { x - middle [ 0 ], y - height * 0.5f - middle [ 1 ] };
	float over = stock::max ( stock::abs ( away [ 0 ] ) / half [ 0 ], stock::abs ( away [ 1 ] ) / half [ 1 ] );
	float share = over > 1.0f ? 1.0f / over : 1.0f;

	out.value = over > 1.0f ? 1.0f : 0.0f;
	one.place_x = stock::round ( middle [ 0 ] + away [ 0 ] * share - width * 0.5f );
	one.place_y = stock::round ( middle [ 1 ] + away [ 1 ] * share - height * 0.5f );

	return at;

}

void gui::floats_end ( stage& on ) {

	stock::list < node >& nodes = on.ui.nodes;
	node& safe = nodes [ on.safe_at ];

	if ( !on.tip_seen )
		on.tip_id = 0;

	on.tip_seen = false;

	for ( int32_t i = 0; i < on.floats.count ( ); i++ ) {

		int32_t at = on.floats [ i ].node;
		bool under = on.floats [ i ].under;
		int32_t before = NODES_NONE;

		for ( int32_t child = safe.first; child != NODES_NONE && child != at; child = nodes [ child ].next )
			before = child;

		if ( before == NODES_NONE )
			safe.first = nodes [ at ].next;
		else
			nodes [ before ].next = nodes [ at ].next;

		if ( safe.last == at )
			safe.last = before;

		nodes [ at ].next = NODES_NONE;

		if ( under ) {

			nodes [ at ].next = safe.first;
			safe.last = safe.first == NODES_NONE ? at : safe.last;
			safe.first = at;

		} else if ( safe.last == NODES_NONE ) {

			safe.first = at;
			safe.last = at;

		} else {

			nodes [ safe.last ].next = at;
			safe.last = at;

		}

	}

	on.floats.clear ( );

}