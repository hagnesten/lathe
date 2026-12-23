#include "play/handling/handling.h"
#include "play/interface/interface.h"
#include "play/session/session.h"
#include "gui/game/touches/touches.h"

bool play::handling_event ( play_state& state, const os::event& got, bool leads, input::device_frame& held ) {

	handling_state& of = state.handling;
	bool contact = got.kind >= os::event_kind::CONTACT_DOWN && got.kind <= os::event_kind::CONTACT_CANCELED;

	if ( got.touched )
		return leads;

	if ( !contact )
		return handling_mouse ( state, got, held );

	of.touched = true;

	if ( got.touch.tool != os::contact_tool::FINGER ) {

		of.pen = got.touch;
		of.pen_here = got.kind != os::event_kind::CONTACT_CANCELED;

	}

	if ( leads )
		handling_lead ( state, got );

	if ( got.kind == os::event_kind::CONTACT_DOWN )
		handling_land ( state, got.touch, got.time, held );
	else if ( got.kind == os::event_kind::CONTACT_MOVED )
		input::fingers_move ( of.fingers, got.touch, got.time, held );
	else
		input::fingers_lift ( of.fingers, got.touch.id, got.kind == os::event_kind::CONTACT_CANCELED, got.time, held );

	handling_show ( state );

	return true;

}

bool play::handling_mouse ( play_state& state, const os::event& got, input::device_frame& held ) {

	handling_state& of = state.handling;
	bool pressed = got.kind == os::event_kind::MOUSE_DOWN && got.button == os::mouse_button::LEFT;
	bool released = got.kind == os::event_kind::MOUSE_UP && got.button == os::mouse_button::LEFT;
	bool holds = input::fingers_find ( of.fingers, HANDLING_MOUSE ) != FINGERS_NONE;
	os::contact as;

	of.touched = of.touched && got.kind != os::event_kind::KEY_DOWN && got.kind != os::event_kind::MOUSE_DOWN && got.kind != os::event_kind::MOUSE_MOTION;
	as.id = HANDLING_MOUSE;
	as.pressure = 1.0f;
	as.x = static_cast < float > ( got.x );
	as.y = static_cast < float > ( got.y );

	if ( pressed && gui::touches_at ( state.stage, as.x, as.y ) )
		handling_land ( state, as, got.time, held );
	else if ( holds && got.kind == os::event_kind::MOUSE_MOVED )
		input::fingers_move ( of.fingers, as, got.time, held );
	else if ( holds && released )
		input::fingers_lift ( of.fingers, HANDLING_MOUSE, false, got.time, held );
	else
		return false;

	handling_show ( state );

	return true;

}

void play::handling_land ( play_state& state, const os::contact& what, int64_t at, input::device_frame& held ) {

	const gui::stage_touchable* on = gui::touches_at ( state.stage, what.x, what.y );
	input::finger made;

	made.now = what;
	made.from_x = what.x;
	made.from_y = what.y;

	if ( on ) {

		const gui::node& widget = state.stage.ui.nodes [ on->node ];

		made.use = on->kind == lathe::ui_kind::THUMB_STICK ? input::finger_use::STICK : input::finger_use::PRESS;
		made.action = on->action;
		made.widget = widget.id;
		made.reach = widget.width * TOUCHES_WAY;

		if ( made.use == input::finger_use::STICK ) {

			made.from_x = widget.x + widget.width * 0.5f;
			made.from_y = widget.y + widget.height * 0.5f;

		}

	} else if ( gui::touches_covered ( state.stage, what.x, what.y ) ) {

		made.use = input::finger_use::WIDGET;

	}

	input::fingers_land ( state.handling.fingers, made, at, held );

}

void play::handling_lead ( play_state& state, const os::event& got ) {

	handling_state& of = state.handling;
	bool starts = got.kind == os::event_kind::CONTACT_DOWN && !of.leads && !gui::touches_at ( state.stage, got.touch.x, got.touch.y );
	bool hovers = !of.leads && got.kind == os::event_kind::CONTACT_MOVED && got.touch.tool != os::contact_tool::FINGER;
	os::event as = got;

	if ( !starts && !hovers && ( !of.leads || got.touch.id != of.leader ) )
		return;

	as.button = os::mouse_button::LEFT;
	as.kind = starts ? os::event_kind::MOUSE_DOWN : got.kind == os::event_kind::CONTACT_MOVED ? os::event_kind::MOUSE_MOVED : os::event_kind::MOUSE_UP;

	if ( got.kind == os::event_kind::CONTACT_CANCELED ) {

		as.x = -1;
		as.y = -1;

	}

	interface_event ( state.stage, as );
	of.leader = got.touch.id;
	of.leads = starts || ( of.leads && got.kind == os::event_kind::CONTACT_MOVED );
	of.leaving = as.kind == os::event_kind::MOUSE_UP && got.touch.tool == os::contact_tool::FINGER ? HANDLING_LEAVES : 0;

}

void play::handling_settle ( play_state& state, int64_t now, input::device_frame& held ) {

	handling_state& of = state.handling;

	if ( input::fingers_find ( of.fingers, HANDLING_MOUSE ) != FINGERS_NONE )
		held.mouse [ static_cast < int32_t > ( os::mouse_button::LEFT ) ] = false;

	for ( int32_t i = of.fingers.down.count ( ) - 1; i >= 0; i-- ) {

		const input::finger& one = of.fingers.down [ i ];

		if ( one.widget != 0 && !gui::touches_live ( state.stage, one.widget ) )
			input::fingers_lift ( of.fingers, one.now.id, true, now, held );

	}

	input::fingers_wait ( of.fingers, now, held );
	handling_show ( state );

	if ( of.leaving > 0 && --of.leaving == 0 )
		state.stage.pointer.inside = false;

}

void play::handling_drop ( play_state& state, int64_t now, input::device_frame& held ) {

	while ( !state.handling.fingers.down.empty ( ) )
		input::fingers_lift ( state.handling.fingers, state.handling.fingers.down.back ( ).now.id, true, now, held );

	handling_show ( state );

}

void play::handling_show ( play_state& state ) {

	const input::finger_state& of = state.handling.fingers;

	state.stage.grips.clear ( );

	for ( const input::finger& one : of.down ) {

		if ( one.widget == 0 )
			continue;

		gui::stage_grip made { one.widget, 0.0f, 0.0f };

		if ( one.use == input::finger_use::STICK )
			input::fingers_reach ( one, made.x, made.y );

		state.stage.grips.push ( made );

	}

}

void play::handling_screen ( void* given, lathe::screen_look& out ) {

	const play_state& state = *static_cast < play_state* > ( given );
	const handling_state& of = state.handling;

	out.touched = of.touched;

	for ( const input::finger& one : of.fingers.down ) {

		if ( one.now.id == HANDLING_MOUSE || one.now.tool != os::contact_tool::FINGER || out.count >= LATHE_FINGERS )
			continue;

		out.fingers [ out.count++ ] = { one.now.id, one.now.pressure, { one.now.x, one.now.y }, { one.from_x, one.from_y } };

	}

	if ( !of.pen_here )
		return;

	out.pen.present = true;
	out.pen.down = of.pen.down;
	out.pen.button = of.pen.barrel;
	out.pen.eraser = of.pen.tool == os::contact_tool::ERASER;
	out.pen.pressure = of.pen.pressure;
	out.pen.twist = of.pen.twist;
	out.pen.at = { of.pen.x, of.pen.y };
	out.pen.lean = { of.pen.tilt_x, of.pen.tilt_y };

}