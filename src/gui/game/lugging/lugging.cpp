#include "gui/game/lugging/lugging.h"
#include "gui/game/floats/floats.h"
#include "stock/math/scalar/scalar.h"

void gui::lugging_begin ( stage& on ) {

	stage_held& held = on.held;
	const pointer_state& pointer = on.ui.pointer;

	if ( held.id == 0 )
		return;

	if ( held.steered ) {

		if ( !on.steering )
			held = stage_held ( );

		return;

	}

	held.dropping = !pointer.down;

	float x = pointer.x - held.x;
	float y = pointer.y - held.y;
	float far = stage_length ( on, LUGGING_FAR );

	held.moving = held.moving || ( pointer.down && x * x + y * y > far * far );

}

void gui::lugging_end ( stage& on ) {

	if ( on.held.dropping )
		on.held = stage_held ( );

}

bool gui::lugging_back ( stage& on ) {

	if ( !on.held.moving )
		return false;

	on.held = stage_held ( );

	return true;

}

void gui::lugging_steers ( stage& on, int32_t at ) {

	stock::list < node >& nodes = on.ui.nodes;

	if ( on.disabled || nodes [ at ].steerable || !stage_live ( on ) )
		return;

	for ( int32_t i = at + 1; i < nodes.count ( ); i++ ) {

		if ( !nodes [ i ].steerable )
			continue;

		for ( int32_t above = nodes [ i ].parent; above != NODES_NONE; above = nodes [ above ].parent )
			if ( above == at )
				return;

	}

	nodes [ at ].steerable = true;
	nodes [ at ].navigated = on.steering && nodes [ at ].id == on.steered;

}

bool gui::lugging_steered ( const stage& on, uint64_t id ) {

	return on.steering && on.steer.confirm && on.steered == id;

}

bool gui::lugging_inside ( const stage& on, int32_t at ) {

	const node* before = nodes_before ( on.ui, on.ui.nodes [ at ].id );

	return before && on.ui.pointer.inside && nodes_hit ( on.ui.pointer, *before );

}

bool gui::lugging_source ( stage& on, const lathe::ui_item& item, const char* key, lathe::ui_result& out ) {

	stage_held& held = on.held;

	if ( on.last < 0 || on.last >= on.ui.nodes.count ( ) || on.disabled || !stage_live ( on ) )
		return false;

	lugging_steers ( on, on.last );

	uint64_t id = on.ui.nodes [ on.last ].id;
	bool grabs = held.id == 0 && lugging_steered ( on, id );
	bool starts = held.id == 0 && on.ui.pointer.down && !on.ui.was_down && lugging_inside ( on, on.last );

	if ( grabs || starts ) {

		held.id = id;
		held.group = stock::text ( key );
		held.value = item.index;
		held.x = on.ui.pointer.x;
		held.y = on.ui.pointer.y;
		held.steered = grabs;
		held.moving = grabs;
		held.frame = on.ui.frame;

	}

	out.pressed = held.moving && held.id == id;

	return out.pressed;

}

bool gui::lugging_target ( stage& on, const char* key, lathe::ui_result& out ) {

	stage_held& held = on.held;

	if ( on.last < 0 || on.last >= on.ui.nodes.count ( ) || on.disabled || !stage_live ( on ) )
		return false;

	lugging_steers ( on, on.last );

	if ( !held.moving || held.taken || !( held.group == key ) )
		return false;

	node& one = on.ui.nodes [ on.last ];
	bool over = held.steered ? on.steering && on.steered == one.id : lugging_inside ( on, on.last );

	one.navigated = one.navigated || over;
	out.hovered = over;
	out.first = held.value;

	if ( !over || ( held.steered ? !lugging_steered ( on, one.id ) || held.frame == on.ui.frame : !held.dropping ) )
		return false;

	held.taken = true;
	held.dropping = true;

	return true;

}

int32_t gui::lugging_shown ( stage& on, const lathe::ui_item& item, const char* key, lathe::ui_result& out ) {

	if ( !on.held.moving || !( on.held.group == key ) )
		return NODES_NONE;

	float x = on.ui.pointer.x;
	float y = on.ui.pointer.y;
	float aside = stage_length ( on, LUGGING_ASIDE );

	if ( on.held.steered ) {

		const node* under = nodes_find ( on.ui, on.steered );

		under = under ? under : nodes_before ( on.ui, on.steered );
		x = under ? under->x + under->width * 0.5f : x;
		y = under ? under->y + under->height * 0.5f : y;

	}

	int32_t at = floats_open ( on, key, item.index, false );
	const node* before = nodes_before ( on.ui, on.ui.nodes [ at ].id );

	out.first = on.held.value;
	floats_place ( on, at, x + aside, y + aside, before ? before->width : 0.0f, before ? before->height : 0.0f );

	return at;

}