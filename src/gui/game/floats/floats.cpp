#include "gui/game/floats/floats.h"
#include "gui/game/lugging/lugging.h"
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

bool gui::floats_menu_wanted ( stage& on, const node& of ) {

	stage_menu& menu = on.menu;
	const pointer_state& pointer = on.ui.pointer;

	if ( on.steering )
		return on.steer.menu && on.steered == of.id;

	if ( !pointer.inside || !nodes_hit ( pointer, of ) ) {

		if ( menu.pressed == of.id )
			menu.pressed = 0;

		return false;

	}

	if ( pointer.right && !on.right_was )
		return true;

	if ( pointer.down && !on.ui.was_down && menu.pressed == 0 ) {

		menu.pressed = of.id;
		menu.pressed_at = pointer.time;
		menu.pressed_x = pointer.x;
		menu.pressed_y = pointer.y;

	}

	if ( menu.pressed != of.id )
		return false;

	float slip = stage_length ( on, FLOATS_SLIP );

	if ( !pointer.down || stock::abs ( pointer.x - menu.pressed_x ) > slip || stock::abs ( pointer.y - menu.pressed_y ) > slip ) {

		menu.pressed = 0;

		return false;

	}

	return on.desk && on.desk->used == input::remap_device::TOUCH && pointer.time - menu.pressed_at >= FLOATS_HOLD;

}

int32_t gui::floats_menu ( stage& on, const lathe::ui_item& item, const char* key ) {

	stage_menu& menu = on.menu;

	if ( on.last < 0 || on.last >= on.ui.nodes.count ( ) || on.disabled || on.held.moving || !stage_live ( on ) )
		return NODES_NONE;

	const node* of = floats_last ( on );
	uint64_t id = on.ui.nodes [ on.last ].id;
	bool within = floats_menu_inside ( on );

	if ( !within && item.value == 0.0f )
		lugging_steers ( on, on.last );

	if ( of && !within && !menu.taken && ( item.value != 0.0f || ( menu.id == 0 && floats_menu_wanted ( on, *of ) ) ) ) {

		bool below = on.steering || item.value != 0.0f;

		menu.before = on.steered;
		menu.id = id;
		menu.key = stock::text ( key );
		menu.x = below ? of->x : on.ui.pointer.x;
		menu.y = below ? of->y + of->height + stage_length ( on, FLOATS_BELOW ) : on.ui.pointer.y;
		menu.width = below && item.value != 0.0f ? of->width : 0.0f;
		menu.taken = true;
		menu.closing = false;
		menu.pressed = 0;
		on.steered = 0;
		on.ui.active = 0;
		on.held = stage_held ( );

	}

	if ( menu.id != id || !( menu.key == key ) || menu.seen )
		return NODES_NONE;

	menu.seen = true;

	int32_t at = floats_open ( on, key, static_cast < int32_t > ( id ^ ( id >> 32 ) ), false );
	node& one = on.ui.nodes [ at ];
	const node* before = nodes_before ( on.ui, one.id );

	one.fill = tone::RAISED;
	one.outlined = true;
	one.blocks = true;
	one.radius = on.scaled.radius;
	one.padding = on.scaled.space_small;
	one.gap = 0.0f;
	on.menu_at = at;

	int32_t room = nodes_add ( on.ui, node_kind::BOX, "menu width", 0 );

	on.ui.nodes [ room ].want_width = stock::max ( stage_length ( on, FLOATS_MENU ), menu.width - on.scaled.space_small * 2.0f );

	if ( !before ) {

		on.ui.nodes [ at ].place_x = on.ui.width * 2.0f;

		return at;

	}

	float y = menu.y;

	if ( y + before->height > on.safe_box [ 1 ] + on.safe_box [ 3 ] )
		y = menu.width > 0.0f && of ? of->y - stage_length ( on, FLOATS_BELOW ) - before->height : menu.y - before->height;

	floats_place ( on, at, menu.x, y, before->width, before->height );

	return at;

}

void gui::floats_menu_close ( stage& on ) {

	if ( on.menu.id == 0 )
		return;

	on.steered = on.menu.before;
	on.menu = stage_menu ( );
	on.menu_at = NODES_NONE;

}

bool gui::floats_menu_begin ( stage& on ) {

	bool pressed = ( on.pointer.down && !on.down_was ) || ( on.pointer.right && !on.right_was );
	bool swallow = false;

	if ( on.menu.id != 0 && pressed && on.menu_at >= 0 && on.menu_at < on.ui.nodes.count ( ) && !( on.pointer.inside && nodes_hit ( on.pointer, on.ui.nodes [ on.menu_at ] ) ) ) {

		swallow = on.pointer.down && !on.down_was;
		floats_menu_close ( on );

	}

	if ( on.steer.back && on.menu.id != 0 ) {

		on.steer.back = false;
		floats_menu_close ( on );

	}

	return swallow;

}

bool gui::floats_menu_inside ( const stage& on ) {

	for ( int32_t open : on.ui.open )
		if ( open != NODES_NONE && open == on.menu_at && on.menu.seen )
			return true;

	return false;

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

	if ( !on.menu.seen || on.menu.closing )
		floats_menu_close ( on );

	on.menu.seen = false;
	on.menu.taken = false;
	on.right_was = on.ui.pointer.right;

	if ( !on.ui.pointer.down )
		on.menu.pressed = 0;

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