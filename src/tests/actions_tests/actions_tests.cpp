#include "tests/actions_tests/actions_tests.h"
#include "stock/math/scalar/scalar.h"

const char* tests::actions_sample_map ( ) {

	return
		"lathe actions 1\n"
		"context menu\n"
		"action move stick move\n"
		"action look stick look\n"
		"action dash button 0\n"
		"action start button 1 context menu\n"
		"action charge button 2 hold 300\n"
		"action jump button 3 tap 80\n"
		"action steer axis\n"
		"action save button 4\n"
		"action fire button 5\n"
		"bind move keys \"A\" \"D\" \"W\" \"S\"\n"
		"bind move stick left_x left_y dead 0.2 flip_y\n"
		"bind move buttons dpad_left dpad_right dpad_up dpad_down\n"
		"bind look stick right_x right_y dead 0.2 curve 2\n"
		"bind dash key \"Space\"\n"
		"bind dash pad south\n"
		"bind dash axis right_trigger threshold 0.4\n"
		"bind start key \"Enter\"\n"
		"bind charge key \"C\"\n"
		"bind jump key \"J\"\n"
		"bind steer pair \"Left\" \"Right\"\n"
		"bind steer axis left_x dead 0.1 scale -1\n"
		"bind save key \"S\" chord key \"Left Control\"\n"
		"bind fire mouse left pad_number 1\n";

}

bool tests::actions_load ( input::action_map& out ) {

	stock::text why;
	const char* letters = actions_sample_map ( );

	return input::maps_read ( letters, stock::length ( letters ), out, why );

}

void tests::actions_press ( input::device_frame& frame, const char* key, bool down ) {

	int32_t code = static_cast < int32_t > ( input::devices_key_named ( key ) );

	if ( code > 0 && code < DEVICES_KEYS )
		frame.keys [ code ] = down;

}

void tests::actions_read_and_write_back ( check& report ) {

	input::action_map map;
	stock::text why;
	const char* letters = actions_sample_map ( );

	report.expect ( input::maps_read ( letters, stock::length ( letters ), map, why ), why.empty ( ) ? "a map with every kind of action and binding reads" : why.get ( ) );
	report.expect ( map.contexts.count ( ) == 2 && map.contexts [ 0 ] == "game" && map.contexts [ 1 ] == "menu", "the game context is always there, and others are named" );
	report.same ( map.actions.count ( ), 9, "nine actions" );

	if ( map.actions.count ( ) != 9 )
		return;

	const input::action& move = map.actions [ 0 ];
	const input::action& start = map.actions [ 3 ];
	const input::action& save = map.actions [ 7 ];

	report.expect ( move.kind == input::action_kind::STICK && move.target == input::action_target::MOVE && move.bindings.count ( ) == 3 && move.bindings [ 0 ].source == input::bind_source::KEY_SQUARE && move.bindings [ 1 ].dead == 0.2f && move.bindings [ 1 ].flip_y && move.bindings [ 2 ].source == input::bind_source::PAD_SQUARE, "a stick from four keys, a flipped pad stick with its dead zone and four pad buttons" );
	report.expect ( start.target == input::action_target::BUTTON && start.bit == 1 && start.context == 1, "a button with its bit and context" );
	report.expect ( map.actions [ 4 ].hold == 300 && map.actions [ 5 ].tap == 80, "holds and taps" );
	report.expect ( save.bindings.count ( ) == 1 && save.bindings [ 0 ].chorded && save.bindings [ 0 ].chord == static_cast < int32_t > ( input::devices_key_named ( "Left Control" ) ), "a chord" );
	report.expect ( map.actions [ 8 ].bindings [ 0 ].source == input::bind_source::MOUSE && map.actions [ 8 ].bindings [ 0 ].pad == 1, "a mouse button and a pad number" );

	stock::lines_writer first;
	stock::lines_writer second;
	input::action_map again;

	input::maps_write ( map, first );
	report.expect ( input::maps_read ( first.out.get ( ), first.out.size ( ), again, why ), why.empty ( ) ? "the written map reads back" : why.get ( ) );
	input::maps_write ( again, second );
	report.expect ( first.out.size ( ) == second.out.size ( ) && stock::text ( first.out.get ( ) ) == second.out.get ( ), "and writes the same text again" );
	report.expect ( stock::text ( first.out.get ( ) ).find ( "bind save key \"S\" chord key \"Left Control\"" ) >= 0, "keys are written by their names" );

}

void tests::actions_refuse_broken_lines ( check& report ) {

	input::action_map map;
	stock::text why;

	auto refuses = [ & ] ( const char* letters, const char* says ) {

		why = stock::text ( );

		return !input::maps_read ( letters, stock::length ( letters ), map, why ) && why.find ( says ) >= 0;

	};

	report.expect ( refuses ( "lathe scene 1\n", "not a Lathe action map" ), "another kind of file" );
	report.expect ( refuses ( "lathe actions 9\n", "another version" ), "another version" );
	report.expect ( refuses ( "lathe actions 1\naction dash button 40\n", "line 2: a button's bit" ), "a bit out of range, with its line" );
	report.expect ( refuses ( "lathe actions 1\nbind dash key \"Space\"\n", "not named before" ), "a binding before its action" );
	report.expect ( refuses ( "lathe actions 1\naction dash button 0\nbind dash key \"Spacebar\"\n", "no key named \"Spacebar\"" ), "an unknown key" );
	report.expect ( refuses ( "lathe actions 1\naction dash button 0\nbind dash pad triangle\n", "no pad button named triangle" ), "an unknown pad button" );
	report.expect ( refuses ( "lathe actions 1\naction move stick move\nbind move stick left_x up\n", "no pad axis named up" ), "an unknown axis" );
	report.expect ( refuses ( "lathe actions 1\naction move stick move\nbind move stick left_x left_y dead 1.5\n", "dead zone" ), "a dead zone out of range" );
	report.expect ( refuses ( "lathe actions 1\naction dash button 0\naction dash button 1\n", "already in the map" ), "an action twice" );
	report.expect ( refuses ( "lathe actions 1\naction dash button 0 context menu\n", "context is not named" ), "an unknown context" );
	report.expect ( refuses ( "lathe actions 1\naction dash wheel\n", "a button, an axis or a stick" ), "an unknown kind" );

}

void tests::actions_sample_sticks_axes_and_buttons ( check& report ) {

	input::action_map map;
	input::action_player player;
	input::device_frame frame;

	if ( !report.expect ( actions_load ( map ), "the sample map reads" ) )
		return;

	input::actions_start ( map, player );
	actions_press ( frame, "D", true );
	actions_press ( frame, "W", true );
	input::actions_sample ( map, player, frame, 0 );

	const input::action_value* move = input::actions_value ( map, player, "move" );
	float diagonal = 1.0f / stock::sqrt ( 2.0f );

	report.expect ( move && stock::abs ( move->x - diagonal ) < 1e-6f && stock::abs ( move->y + diagonal ) < 1e-6f, "two keys give a diagonal of length one" );

	frame = input::device_frame ( );
	frame.connected [ 2 ] = true;
	frame.pads [ 2 ].axes [ static_cast < int32_t > ( os::pad_axis::LEFT_X ) ] = 0.1f;
	input::actions_sample ( map, player, frame, 0 );
	report.expect ( move->x == 0.0f && move->y == 0.0f, "a stick inside its dead zone reads nothing" );

	frame.pads [ 2 ].axes [ static_cast < int32_t > ( os::pad_axis::LEFT_X ) ] = 0.6f;
	frame.pads [ 2 ].axes [ static_cast < int32_t > ( os::pad_axis::RIGHT_X ) ] = 0.6f;
	input::actions_sample ( map, player, frame, 0 );

	const input::action_value* look = input::actions_value ( map, player, "look" );

	report.expect ( stock::abs ( move->x - 0.5f ) < 1e-6f && stock::abs ( look->x - 0.25f ) < 1e-6f, "past the dead zone the stick is scaled to full range, then curved" );

	frame.keys [ static_cast < int32_t > ( input::devices_key_named ( "A" ) ) ] = true;
	input::actions_sample ( map, player, frame, 0 );
	report.expect ( move->x == -1.0f, "of keys and pad, the larger push wins" );

	frame = input::device_frame ( );
	frame.connected [ 0 ] = true;
	frame.pads [ 0 ].axes [ static_cast < int32_t > ( os::pad_axis::LEFT_Y ) ] = 1.0f;
	input::actions_sample ( map, player, frame, 0 );
	report.expect ( move->y == -1.0f, "flip_y turns the pad's up into the screen's up" );

	frame.pads [ 0 ].axes [ static_cast < int32_t > ( os::pad_axis::LEFT_Y ) ] = 0.0f;
	os::pad_press ( frame.pads [ 0 ], os::pad_button::DPAD_DOWN, true );
	input::actions_sample ( map, player, frame, 0 );
	report.expect ( move->y == 1.0f && move->x == 0.0f, "four pad buttons make a stick" );

	frame = input::device_frame ( );
	frame.connected [ 0 ] = true;
	frame.pads [ 0 ].axes [ static_cast < int32_t > ( os::pad_axis::LEFT_X ) ] = -1.0f;
	actions_press ( frame, "Right", true );
	input::actions_sample ( map, player, frame, 0 );

	const input::action_value* steer = input::actions_value ( map, player, "steer" );

	report.expect ( steer && steer->x == 1.0f, "an axis adds its bindings, a scale of -1 flips one, and the sum is clamped" );

	frame = input::device_frame ( );
	frame.connected [ 0 ] = true;
	frame.pads [ 0 ].axes [ static_cast < int32_t > ( os::pad_axis::RIGHT_TRIGGER ) ] = 0.5f;
	input::actions_sample ( map, player, frame, 0 );
	report.expect ( input::actions_value ( map, player, "dash" )->held, "an axis past its threshold holds a button" );

}

void tests::actions_press_hold_and_tap ( check& report ) {

	input::action_map map;
	input::action_player player;
	input::device_frame frame;

	if ( !report.expect ( actions_load ( map ), "the sample map reads" ) )
		return;

	input::actions_start ( map, player );

	const input::action_value* dash = nullptr;
	int32_t pressed = 0;
	int32_t held = 0;
	int32_t released = 0;

	for ( int32_t t = 0; t < 6; t++ ) {

		actions_press ( frame, "Space", t < 3 );
		input::actions_sample ( map, player, frame, t * 10000000ll );
		dash = input::actions_value ( map, player, "dash" );
		pressed += dash->pressed ? 1 : 0;
		held += dash->held ? 1 : 0;
		released += dash->released ? 1 : 0;

	}

	report.expect ( pressed == 1 && held == 3 && released == 1, "a button held three ticks is pressed once, held three ticks and released once" );

	int32_t charged_at = -1;

	for ( int32_t t = 1; t <= 40; t++ ) {

		actions_press ( frame, "C", true );
		input::actions_sample ( map, player, frame, t * 10000000ll );

		if ( input::actions_value ( map, player, "charge" )->pressed )
			charged_at = t;

	}

	report.same ( charged_at, 31, "a hold of 300 ms presses 300 ms after the key went down" );
	actions_press ( frame, "C", false );

	int32_t taps = 0;

	for ( int32_t t = 0; t < 12; t++ ) {

		actions_press ( frame, "J", t < 5 );
		input::actions_sample ( map, player, frame, t * 10000000ll );
		taps += input::actions_value ( map, player, "jump" )->pressed ? 1 : 0;

	}

	report.same ( taps, 1, "a short tap presses once, on release" );
	taps = 0;

	for ( int32_t t = 0; t < 30; t++ ) {

		actions_press ( frame, "J", t < 20 );
		input::actions_sample ( map, player, frame, t * 10000000ll );
		taps += input::actions_value ( map, player, "jump" )->pressed ? 1 : 0;

	}

	report.same ( taps, 0, "held too long, it is not a tap" );

}

void tests::actions_follow_chords_and_contexts ( check& report ) {

	input::action_map map;
	input::action_player player;
	input::device_frame frame;

	if ( !report.expect ( actions_load ( map ), "the sample map reads" ) )
		return;

	input::actions_start ( map, player );
	actions_press ( frame, "S", true );
	input::actions_sample ( map, player, frame, 0 );
	report.expect ( !input::actions_value ( map, player, "save" )->held, "a chorded key alone does nothing" );

	actions_press ( frame, "Left Control", true );
	input::actions_sample ( map, player, frame, 0 );
	report.expect ( input::actions_value ( map, player, "save" )->pressed, "with its chord it presses" );

	frame = input::device_frame ( );
	actions_press ( frame, "Enter", true );
	input::actions_context ( map, player, "menu", false );
	input::actions_sample ( map, player, frame, 0 );
	report.expect ( !input::actions_value ( map, player, "start" )->held, "an action in a context that is off reads nothing" );

	report.expect ( input::actions_context ( map, player, "menu", true ) && !input::actions_context ( map, player, "nowhere", true ), "contexts are switched by name" );
	input::actions_sample ( map, player, frame, 0 );
	report.expect ( input::actions_value ( map, player, "start" )->pressed, "and back on, it presses" );

	frame = input::device_frame ( );
	frame.mouse [ static_cast < int32_t > ( os::mouse_button::LEFT ) ] = true;
	input::actions_sample ( map, player, frame, 0 );
	report.expect ( input::actions_value ( map, player, "fire" )->held, "mouse buttons hold" );

}

void tests::actions_fill_the_input_resource ( check& report ) {

	input::action_map map;
	input::action_player player;
	input::device_frame frame;
	lathe::input filled;

	if ( !report.expect ( actions_load ( map ), "the sample map reads" ) )
		return;

	input::actions_start ( map, player );
	actions_press ( frame, "D", true );
	actions_press ( frame, "Space", true );
	frame.connected [ 0 ] = true;
	frame.pads [ 0 ].axes [ static_cast < int32_t > ( os::pad_axis::RIGHT_Y ) ] = 1.0f;
	input::actions_sample ( map, player, frame, 0 );
	input::actions_fill ( map, player, filled );
	report.expect ( filled.move.x == 1.0f && filled.move.y == 0.0f && filled.look.y == 1.0f, "sticks fill move and look" );
	report.expect ( filled.buttons == 1u && filled.pressed == 1u, "a button's bit is held and pressed" );

	input::actions_sample ( map, player, frame, 0 );
	input::actions_fill ( map, player, filled );
	report.expect ( filled.buttons == 1u && filled.pressed == 0u, "held on the next tick, but not pressed again" );

}

void tests::actions_give_axes_by_number ( check& report ) {

	const char* letters = "lathe actions 1\naction gas axis 0\naction turn axis 3\naction zoom axis\nbind gas axis right_trigger\nbind turn pair \"A\" \"D\"\nbind turn axis steer scale 4.0\nbind zoom key \"Z\"\n";
	input::action_map map;
	input::action_player player;
	input::device_frame frame;
	lathe::input filled;
	stock::text why;
	stock::lines_writer written;

	if ( !report.expect ( input::maps_read ( letters, stock::length ( letters ), map, why ), why.get ( ) ) )
		return;

	input::maps_write ( map, written );
	report.expect ( stock::equal ( written.out.get ( ), letters ), written.out.get ( ) );
	actions_press ( frame, "Z", true );
	frame.connected [ 0 ] = true;
	frame.pads [ 0 ].axes [ static_cast < int32_t > ( os::pad_axis::RIGHT_TRIGGER ) ] = 0.75f;
	frame.pads [ 0 ].axes [ static_cast < int32_t > ( os::pad_axis::STEER ) ] = -0.5f;
	input::actions_sample ( map, player, frame, 0 );
	input::actions_fill ( map, player, filled );
	report.expect ( filled.axes [ 0 ] == 0.75f && filled.axes [ 1 ] == 0.0f && filled.axes [ 3 ] == -1.0f, "a trigger and a wheel fill the axes they are numbered for, held to 1 either way" );
	report.expect ( !input::maps_read ( "lathe actions 1\naction gas axis 4\n", 34, map, why ) && why == "line 2: an axis is number 0 to 3", why.get ( ) );

}

void tests::a_context_above_takes_its_controls_away ( check& report ) {

	const char* letters = "lathe actions 1\ncontext car above\ncontext chat\naction jump button 0\naction walk stick move\naction reload button 1\naction brake button 2 context car\naction steer axis context car\naction save button 3 context car\naction talk button 4 context chat\nbind jump key \"Space\"\nbind jump pad south\nbind walk keys \"A\" \"D\" \"W\" \"S\"\nbind reload key \"R\"\nbind brake key \"Space\"\nbind steer pair \"A\" \"D\"\nbind save key \"R\" chord key \"Left Control\"\nbind talk key \"R\"\n";
	input::action_map map;
	input::action_player player;
	input::device_frame frame;
	stock::text why;
	stock::lines_writer written;

	if ( !report.expect ( input::maps_read ( letters, stock::length ( letters ), map, why ), why.get ( ) ) )
		return;

	input::maps_write ( map, written );
	report.expect ( stock::equal ( written.out.get ( ), letters ), "a map with a context above the others writes back as it was" );

	auto held = [ & ] ( const char* name ) {

		return input::actions_value ( map, player, name )->held;

	};

	input::actions_start ( map, player );
	input::actions_context ( map, player, "car", false );
	actions_press ( frame, "Space", true );
	actions_press ( frame, "W", true );
	actions_press ( frame, "R", true );
	input::actions_sample ( map, player, frame, 0 );
	report.expect ( held ( "jump" ) && held ( "walk" ) && held ( "reload" ) && held ( "talk" ) && !held ( "brake" ), "with the car's context off everything on foot reads its keys, and contexts side by side share a key" );

	input::actions_context ( map, player, "car", true );
	input::actions_sample ( map, player, frame, 0 );
	report.expect ( held ( "brake" ) && !held ( "jump" ) && !held ( "walk" ), "in the car the space bar brakes and does not jump, and the keys it steers with do not walk" );
	report.expect ( held ( "reload" ) && held ( "talk" ), "a key the car uses only together with Control still reloads, and a context named later is not touched" );

	frame.connected [ 0 ] = true;
	os::pad_press ( frame.pads [ 0 ], os::pad_button::SOUTH, true );
	input::actions_sample ( map, player, frame, 0 );
	report.expect ( held ( "jump" ), "a control the car does not use keeps its action" );

}

void tests::actions_tests ( suite& into ) {

	into.add ( "actions_read_and_write_back", actions_read_and_write_back );
	into.add ( "actions_refuse_broken_lines", actions_refuse_broken_lines );
	into.add ( "actions_sample_sticks_axes_and_buttons", actions_sample_sticks_axes_and_buttons );
	into.add ( "actions_press_hold_and_tap", actions_press_hold_and_tap );
	into.add ( "actions_follow_chords_and_contexts", actions_follow_chords_and_contexts );
	into.add ( "actions_fill_the_input_resource", actions_fill_the_input_resource );
	into.add ( "actions_give_axes_by_number", actions_give_axes_by_number );
	into.add ( "a_context_above_takes_its_controls_away", a_context_above_takes_its_controls_away );

}