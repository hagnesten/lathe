#include "gui/game/touches/touches.h"
#include "gui/widgets/label/label.h"
#include "stock/math/scalar/scalar.h"

int32_t gui::touches_make ( stage& on, const lathe::ui_item& item, const char* key, lathe::ui_result& out ) {

	context& ui = on.ui;
	bool stick = item.kind == lathe::ui_kind::THUMB_STICK;
	float side = stage_length ( on, item.width > 0.0f ? item.width : stick ? TOUCHES_STICK : TOUCHES_PRESS );
	int32_t at = nodes_add ( ui, node_kind::BOX, key, item.index );
	int32_t action = on.desk ? input::actions_find ( *on.desk->map, key ) : ACTIONS_NONE;
	const stage_grip* held = touches_grip ( on, ui.nodes [ at ].id );

	ui.nodes [ at ].want_width = side;
	ui.nodes [ at ].want_height = side;
	ui.nodes [ at ].radius = side * 0.5f;
	ui.nodes [ at ].pressed = held != nullptr;
	ui.nodes [ at ].fill = stick ? tone::PANEL : held ? tone::CONTROL_PRESS : tone::CONTROL;
	ui.nodes [ at ].outlined = true;
	out.value = held ? 1.0f : 0.0f;

	if ( action != ACTIONS_NONE && action < DEVICES_SCREEN && stage_live ( on ) && !on.disabled )
		on.touchables.push ( { at, item.kind, action } );

	nodes_push ( ui, at );

	int32_t inner = stick ? nodes_add ( ui, node_kind::BOX, "knob", 0 ) : label ( ui, "words", tone::TEXT, 0 );
	node& one = ui.nodes [ inner ];

	one.anchored = true;
	one.anchor_x = 0.5f;
	one.anchor_y = 0.5f;

	if ( stick ) {

		one.want_width = stock::round ( side * TOUCHES_KNOB );
		one.want_height = one.want_width;
		one.radius = one.want_width * 0.5f;
		one.fill = held ? tone::CONTROL_PRESS : tone::CONTROL;
		one.outlined = true;
		one.pressed = held != nullptr;
		one.anchor_dx = held ? held->x * side * TOUCHES_WAY : 0.0f;
		one.anchor_dy = held ? held->y * side * TOUCHES_WAY : 0.0f;
		stage_dress ( on, inner, skin_find ( on.styled.skins, "knob" ) );

	} else {

		one.words = stock::text ( item.words ? item.words : "" );

	}

	nodes_pop ( ui );

	return at;

}

const gui::stage_grip* gui::touches_grip ( const stage& on, uint64_t widget ) {

	for ( const stage_grip& one : on.grips )
		if ( one.widget == widget )
			return &one;

	return nullptr;

}

const gui::stage_touchable* gui::touches_at ( const stage& on, float x, float y ) {

	for ( int32_t i = on.touchables.count ( ) - 1; i >= 0; i-- ) {

		const node& one = on.ui.nodes [ on.touchables [ i ].node ];
		float dx = x - one.x - one.width * 0.5f;
		float dy = y - one.y - one.height * 0.5f;
		float reach = one.width * 0.5f;

		if ( dx * dx + dy * dy <= reach * reach )
			return &on.touchables [ i ];

	}

	return nullptr;

}

bool gui::touches_covered ( const stage& on, float x, float y ) {

	for ( const node& one : on.ui.nodes )
		if ( ( one.steerable || one.scrolls ) && x >= one.x && y >= one.y && x < one.x + one.width && y < one.y + one.height )
			return true;

	return false;

}

bool gui::touches_live ( const stage& on, uint64_t widget ) {

	for ( const stage_touchable& one : on.touchables )
		if ( on.ui.nodes [ one.node ].id == widget )
			return true;

	return false;

}