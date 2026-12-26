#include "input/remapping/remapping.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void input::remapping_start ( remap_desk& desk, action_map& map ) {

	desk = remap_desk ( );
	desk.map = &map;
	desk.shipped = map;

}

void input::remapping_wait ( remap_desk& desk, const remap_slot& slot ) {

	desk.waiting = slot;
	desk.taken = remap_slot ( );

}

void input::remapping_cancel ( remap_desk& desk ) {

	desk.waiting = remap_slot ( );
	desk.taken = remap_slot ( );

}

bool input::remapping_waits ( const remap_desk& desk ) {

	return desk.waiting.action != ACTIONS_NONE && desk.taken.action == ACTIONS_NONE;

}

bool input::remapping_asks ( const remap_desk& desk ) {

	return desk.taken.action != ACTIONS_NONE;

}

bool input::remapping_busy ( const remap_desk& desk ) {

	return remapping_waits ( desk ) || desk.heard || desk.holding;

}

bool input::remapping_keeps ( const remap_desk& desk, const device_frame& now ) {

	int64_t oldest = now.changes.count > 0 ? stock::min ( now.changes.window_start, now.changes.changes [ 0 ].time ) : now.changes.window_start;

	return remapping_busy ( desk ) || oldest <= desk.kept;

}

void input::remapping_used ( remap_desk& desk, const device_change& one, const device_frame& now ) {

	binding pressed;

	if ( one.kind == change_kind::GESTURE || one.kind == change_kind::GESTURE_AXIS || one.kind == change_kind::SCREEN_PRESS || one.kind == change_kind::SCREEN_AXIS || one.kind == change_kind::DRAG )
		desk.used = remap_device::TOUCH;

	if ( one.kind == change_kind::MOTION && desk.used == remap_device::PAD && stock::abs ( one.dx ) + stock::abs ( one.dy ) >= REMAPPING_MOVED )
		desk.used = remap_device::KEYS;

	if ( !remapping_pressed ( one, pressed ) )
		return;

	desk.used = remapping_on_pad ( pressed ) ? remap_device::PAD : remap_device::KEYS;

	if ( remapping_on_pad ( pressed ) )
		desk.family = now.families [ one.pad ];

}

void input::remapping_listen ( remap_desk& desk, const device_frame& now ) {

	int64_t newest = desk.since;

	desk.heard = remapping_waits ( desk );

	bool keeps = desk.heard || desk.holding;

	if ( desk.holding && !actions_down ( desk.caught, now ) )
		desk.holding = false;

	for ( int32_t i = 0; i < now.changes.count; i++ ) {

		const device_change& one = now.changes.changes [ i ];
		binding pressed;

		if ( one.time <= desk.since )
			continue;

		newest = stock::max ( newest, one.time );
		remapping_used ( desk, one, now );

		if ( !remapping_waits ( desk ) || !remapping_pressed ( one, pressed ) )
			continue;

		if ( remapping_on_pad ( pressed ) )
			desk.family = now.families [ one.pad ];

		remapping_offer ( desk, pressed );
		desk.holding = desk.holding || ( !remapping_waits ( desk ) && actions_down ( desk.caught, now ) );

	}

	if ( keeps && newest > desk.since )
		desk.kept = newest;

	desk.since = newest;

}

void input::remapping_offer ( remap_desk& desk, const binding& pressed ) {

	desk.caught = pressed;

	bool other = pressed.source != bind_source::PAD_AXIS && remapping_on_pad ( pressed ) != desk.waiting.pad;

	if ( other || ( pressed.source == bind_source::KEY && pressed.codes [ 0 ] == static_cast < int32_t > ( os::key::ESCAPE ) ) ) {

		remapping_cancel ( desk );

		return;

	}

	if ( !remapping_fits ( *desk.map, desk.waiting, pressed ) ) {

		if ( pressed.source == bind_source::MOUSE )
			remapping_cancel ( desk );

		return;

	}

	desk.taken = remapping_holder ( *desk.map, desk.waiting, pressed );

	if ( remapping_asks ( desk ) )
		return;

	remapping_put ( *desk.map, desk.waiting, pressed );
	desk.waiting = remap_slot ( );
	desk.changed = true;

}

void input::remapping_swap ( remap_desk& desk ) {

	binding before;

	if ( !remapping_asks ( desk ) )
		return;

	if ( remapping_at ( *desk.map, desk.waiting, before ) && remapping_fits ( *desk.map, desk.taken, before ) )
		remapping_put ( *desk.map, desk.taken, before );
	else
		remapping_clear ( desk, desk.taken );

	remapping_put ( *desk.map, desk.waiting, desk.caught );
	remapping_cancel ( desk );
	desk.changed = true;

}

void input::remapping_clear ( remap_desk& desk, const remap_slot& slot ) {

	binding held;

	if ( !remapping_at ( *desk.map, slot, held ) )
		return;

	action& one = desk.map->actions [ slot.action ];

	if ( one.kind == action_kind::BUTTON )
		one.bindings.remove ( slot.bound );
	else if ( remapping_parts ( one.bindings [ slot.bound ] ) > 1 )
		one.bindings [ slot.bound ].codes [ slot.part ] = slot.pad ? static_cast < int32_t > ( os::pad_button::NONE ) : static_cast < int32_t > ( os::key::NONE );

	desk.changed = true;

}

void input::remapping_reset ( remap_desk& desk, int32_t action ) {

	remapping_cancel ( desk );

	for ( int32_t a = 0; a < desk.map->actions.count ( ); a++ ) {

		if ( action != ACTIONS_NONE && action != a )
			continue;

		desk.changed = desk.changed || !remapping_alike ( desk.map->actions [ a ], desk.shipped.actions [ a ] );
		desk.map->actions [ a ].bindings = desk.shipped.actions [ a ].bindings;
		desk.map->actions [ a ].way = desk.shipped.actions [ a ].way;

	}

}

void input::remapping_way ( remap_desk& desk, int32_t action ) {

	if ( action < 0 || action >= desk.map->actions.count ( ) || desk.map->actions [ action ].way == action_way::FIXED )
		return;

	action_way& way = desk.map->actions [ action ].way;

	way = way == action_way::HOLD ? action_way::PRESS : action_way::HOLD;
	desk.changed = true;

}

bool input::remapping_pressed ( const device_change& one, binding& out ) {

	out = binding ( );
	out.codes [ 0 ] = one.code;

	if ( one.kind == change_kind::KEY )
		out.source = bind_source::KEY;
	else if ( one.kind == change_kind::MOUSE )
		out.source = bind_source::MOUSE;
	else if ( one.kind == change_kind::PAD_BUTTON )
		out.source = bind_source::PAD_BUTTON;
	else if ( one.kind == change_kind::PAD_AXIS )
		out.source = bind_source::PAD_AXIS;
	else
		return false;

	if ( one.kind != change_kind::PAD_AXIS )
		return one.down;

	out.scale = one.after < 0.0f ? -1.0f : 1.0f;

	return stock::abs ( one.before ) < REMAPPING_PUSHED && stock::abs ( one.after ) >= REMAPPING_PUSHED;

}

bool input::remapping_fits ( const action_map& map, const remap_slot& slot, const binding& pressed ) {

	if ( remapping_on_pad ( pressed ) != slot.pad )
		return false;

	const action& one = map.actions [ slot.action ];

	if ( one.kind == action_kind::BUTTON )
		return true;

	bind_source held = one.bindings [ slot.bound ].source;

	if ( held == bind_source::PAD_STICK )
		return pressed.source == bind_source::PAD_STICK || ( pressed.source == bind_source::PAD_AXIS && pressed.codes [ 0 ] <= static_cast < int32_t > ( os::pad_axis::RIGHT_Y ) );

	return pressed.source == ( held == bind_source::PAD_AXIS ? bind_source::PAD_AXIS : slot.pad ? bind_source::PAD_BUTTON : bind_source::KEY );

}

void input::remapping_put ( action_map& map, const remap_slot& slot, const binding& pressed ) {

	action& one = map.actions [ slot.action ];

	if ( slot.bound == ACTIONS_NONE ) {

		one.bindings.push ( pressed );

		return;

	}

	binding& held = one.bindings [ slot.bound ];

	if ( one.kind == action_kind::BUTTON ) {

		held = pressed;

	} else if ( held.source == bind_source::PAD_STICK ) {

		held.codes [ 0 ] = pressed.codes [ 0 ] / 2 * 2;
		held.codes [ 1 ] = held.codes [ 0 ] + 1;

	} else {

		held.codes [ slot.part ] = pressed.codes [ 0 ];

	}

}

bool input::remapping_at ( const action_map& map, const remap_slot& slot, binding& out ) {

	if ( slot.action < 0 || slot.action >= map.actions.count ( ) || slot.bound < 0 || slot.bound >= map.actions [ slot.action ].bindings.count ( ) )
		return false;

	const binding& held = map.actions [ slot.action ].bindings [ slot.bound ];

	out = held;

	if ( remapping_parts ( held ) == 1 )
		return true;

	out = binding ( );
	out.source = slot.pad ? bind_source::PAD_BUTTON : bind_source::KEY;
	out.codes [ 0 ] = held.codes [ slot.part ];

	return out.codes [ 0 ] != ( slot.pad ? static_cast < int32_t > ( os::pad_button::NONE ) : static_cast < int32_t > ( os::key::NONE ) );

}

bool input::remapping_same ( const binding& a, const binding& b ) {

	if ( a.source != b.source || a.chorded != b.chorded || ( a.chorded && ( a.chord_source != b.chord_source || a.chord != b.chord ) ) )
		return false;

	if ( a.source == bind_source::PAD_AXIS && ( a.scale < 0.0f ) != ( b.scale < 0.0f ) )
		return false;

	return a.codes [ 0 ] == b.codes [ 0 ];

}

input::remap_slot input::remapping_holder ( const action_map& map, const remap_slot& wanted, const binding& pressed ) {

	const action& own = map.actions [ wanted.action ];
	binding sought = pressed;

	if ( own.kind != action_kind::BUTTON && own.bindings [ wanted.bound ].source == bind_source::PAD_STICK ) {

		sought.source = bind_source::PAD_STICK;
		sought.codes [ 0 ] = pressed.codes [ 0 ] / 2 * 2;

	}

	for ( int32_t a = 0; a < map.actions.count ( ); a++ ) {

		const action& one = map.actions [ a ];
		stock::list < remap_slot > slots;

		if ( one.context != own.context || ( sought.source == bind_source::PAD_AXIS && one.kind != own.kind ) )
			continue;

		remapping_slots ( one, a, wanted.pad, slots );

		for ( const remap_slot& slot : slots ) {

			binding held;

			if ( a == wanted.action && slot.bound == wanted.bound && slot.part == wanted.part )
				continue;

			if ( remapping_at ( map, slot, held ) && remapping_same ( held, sought ) )
				return slot;

		}

	}

	return remap_slot ( );

}

void input::remapping_rows ( const action_map& map, int32_t action, stock::list < remap_row >& out ) {

	const char* sides [ 3 ] [ 4 ] = { { "" }, { "less", "more" }, { "left", "right", "up", "down" } };
	const input::action& one = map.actions [ action ];
	stock::list < remap_slot > keys;
	stock::list < remap_slot > pads;
	int32_t k = 0;
	int32_t p = 0;

	remapping_slots ( one, action, false, keys );
	remapping_slots ( one, action, true, pads );

	while ( k < keys.count ( ) || p < pads.count ( ) ) {

		int32_t key_parts = k < keys.count ( ) && keys [ k ].bound != ACTIONS_NONE ? remapping_parts ( one.bindings [ keys [ k ].bound ] ) : 1;
		int32_t pad_parts = p < pads.count ( ) && pads [ p ].bound != ACTIONS_NONE ? remapping_parts ( one.bindings [ pads [ p ].bound ] ) : 1;
		bool keyed = k < keys.count ( );
		bool padded = p < pads.count ( ) && ( !keyed || pad_parts == key_parts );
		int32_t parts = keyed ? key_parts : pad_parts;

		for ( int32_t i = 0; i < parts; i++ ) {

			remap_row row;

			row.action = action;
			row.side = sides [ parts / 2 ] [ i ];

			if ( keyed )
				row.keys = keys [ k++ ];

			if ( padded )
				row.pads = pads [ p++ ];

			out.push ( row );

		}

	}

}

void input::remapping_slots ( const action& one, int32_t action, bool pad, stock::list < remap_slot >& out ) {

	remap_slot made;

	made.action = action;
	made.pad = pad;

	for ( made.bound = 0; made.bound < one.bindings.count ( ); made.bound++ ) {

		const binding& held = one.bindings [ made.bound ];

		if ( held.source >= bind_source::MOTION || remapping_on_pad ( held ) != pad )
			continue;

		for ( made.part = 0; made.part < remapping_parts ( held ); made.part++ )
			out.push ( made );

	}

	if ( !out.empty ( ) || one.kind != action_kind::BUTTON )
		return;

	made.bound = ACTIONS_NONE;
	made.part = 0;
	out.push ( made );

}

int32_t input::remapping_parts ( const binding& bound ) {

	return bound.source == bind_source::KEY_SQUARE || bound.source == bind_source::PAD_SQUARE ? 4 : bound.source == bind_source::KEY_PAIR ? 2 : 1;

}

bool input::remapping_on_pad ( const binding& bound ) {

	return bound.source == bind_source::PAD_BUTTON || bound.source == bind_source::PAD_AXIS || bound.source == bind_source::PAD_STICK || bound.source == bind_source::PAD_SQUARE;

}

stock::text input::remapping_words ( const binding& bound, os::pad_family family ) {

	stock::writer said;

	if ( bound.chorded ) {

		binding chord;

		chord.source = bound.chord_source;
		chord.codes [ 0 ] = bound.chord;
		said.add ( remapping_words ( chord, family ) ).add ( " + " );

	}

	if ( bound.source == bind_source::KEY )
		said.add ( os::key_label ( static_cast < os::key > ( bound.codes [ 0 ] ) ) );
	else if ( bound.source == bind_source::MOUSE )
		said.add ( remapping_plain ( devices_mouse_name ( static_cast < os::mouse_button > ( bound.codes [ 0 ] ) ) ) ).add ( " mouse button" );
	else if ( bound.source == bind_source::PAD_BUTTON )
		said.add ( remapping_button_words ( static_cast < os::pad_button > ( bound.codes [ 0 ] ), family ) );
	else if ( bound.source == bind_source::PAD_STICK )
		said.add ( bound.codes [ 0 ] == static_cast < int32_t > ( os::pad_axis::LEFT_X ) ? "Left stick" : "Right stick" );
	else if ( bound.source == bind_source::PAD_AXIS )
		said.add ( remapping_plain ( os::pad_axis_name ( static_cast < os::pad_axis > ( bound.codes [ 0 ] ) ) ) ).add ( bound.scale < 0.0f ? " -" : " +" );

	return said.take ( );

}

stock::text input::remapping_button_words ( os::pad_button which, os::pad_family family ) {

	const char* xbox [ 6 ] = { "A", "B", "X", "Y", "LB", "RB" };
	const char* playstation [ 6 ] = { "Cross", "Circle", "Square", "Triangle", "L1", "R1" };
	const char* nintendo [ 6 ] = { "B", "A", "Y", "X", "L", "R" };
	int32_t at = static_cast < int32_t > ( which );

	if ( at < 0 || at >= 6 || family == os::pad_family::GENERIC )
		return remapping_plain ( os::pad_button_name ( which ) );

	if ( family == os::pad_family::XINPUT )
		return stock::text ( xbox [ at ] );

	return stock::text ( family == os::pad_family::DUALSHOCK || family == os::pad_family::DUALSENSE ? playstation [ at ] : nintendo [ at ] );

}

stock::text input::remapping_plain ( const char* name ) {

	stock::writer said;

	for ( int32_t i = 0; name [ i ] != 0; i++ )
		said.letter ( name [ i ] == '_' ? ' ' : i == 0 && name [ i ] >= 'a' && name [ i ] <= 'z' ? static_cast < char > ( name [ i ] - 32 ) : name [ i ] );

	return said.take ( );

}

void input::remapping_changes ( const remap_desk& desk, stock::lines_writer& out ) {

	action_map changed;

	changed.contexts = desk.map->contexts;
	changed.above = desk.map->above;

	for ( int32_t a = 0; a < desk.map->actions.count ( ); a++ )
		if ( !remapping_alike ( desk.map->actions [ a ], desk.shipped.actions [ a ] ) )
			changed.actions.push ( desk.map->actions [ a ] );

	maps_write ( changed, out );

}

bool input::remapping_read ( remap_desk& desk, const char* letters, int32_t size, stock::text& why ) {

	action_map changed;

	if ( !maps_read ( letters, size, changed, why ) )
		return false;

	for ( const action& one : changed.actions ) {

		int32_t found = actions_find ( *desk.map, one.name.get ( ) );

		if ( found == ACTIONS_NONE || desk.map->actions [ found ].kind != one.kind )
			continue;

		desk.map->actions [ found ].bindings = one.bindings;

		if ( one.way != action_way::FIXED && desk.map->actions [ found ].way != action_way::FIXED )
			desk.map->actions [ found ].way = one.way;

	}

	return true;

}

bool input::remapping_alike ( const action& a, const action& b ) {

	stock::lines_writer first;
	stock::lines_writer second;

	for ( const binding& one : a.bindings )
		maps_write_binding ( a, one, first );

	for ( const binding& one : b.bindings )
		maps_write_binding ( b, one, second );

	return a.way == b.way && stock::equal ( first.out.get ( ), second.out.get ( ) );

}