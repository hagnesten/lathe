#include "tests/fingers_tests/fingers_tests.h"
#include "gui/game/touches/touches.h"
#include "input/maps/maps.h"
#include "input/moments/moments.h"
#include "play/handling/handling.h"
#include "play/interface/interface.h"

void tests::fingers_bench::land ( uint32_t id, float x, float y, int64_t at ) {

	input::finger made;

	made.now.id = id;
	made.now.x = x;
	made.now.y = y;
	made.from_x = x;
	made.from_y = y;
	input::fingers_land ( fingers, made, at * FINGERS_TESTS_MS, held );

}

void tests::fingers_bench::move ( uint32_t id, float x, float y, int64_t at ) {

	os::contact now;

	now.id = id;
	now.x = x;
	now.y = y;
	input::fingers_move ( fingers, now, at * FINGERS_TESTS_MS, held );

}

void tests::fingers_bench::lift ( uint32_t id, int64_t at ) {

	input::fingers_lift ( fingers, id, false, at * FINGERS_TESTS_MS, held );

}

int32_t tests::fingers_bench::count ( input::gesture which ) const {

	int32_t made = 0;

	for ( int32_t i = 0; i < held.changes.count; i++ )
		made += held.changes.changes [ i ].kind == input::change_kind::GESTURE && held.changes.changes [ i ].code == static_cast < int32_t > ( which ) && held.changes.changes [ i ].down ? 1 : 0;

	return made;

}

int64_t tests::fingers_bench::moment ( input::gesture which ) const {

	for ( int32_t i = 0; i < held.changes.count; i++ )
		if ( held.changes.changes [ i ].kind == input::change_kind::GESTURE && held.changes.changes [ i ].code == static_cast < int32_t > ( which ) )
			return held.changes.changes [ i ].time / FINGERS_TESTS_MS;

	return -1;

}

void tests::taps_swipes_and_holds_are_told_apart ( check& report ) {

	fingers_bench tapped;

	tapped.land ( 1, 100.0f, 100.0f, 0 );
	tapped.move ( 1, 105.0f, 98.0f, 40 );
	tapped.lift ( 1, 90 );
	report.expect ( tapped.count ( input::gesture::TAP ) == 1 && tapped.moment ( input::gesture::TAP ) == 90, "a finger lifted after 90 ms is a tap at that moment" );
	tapped.land ( 2, 120.0f, 110.0f, 200 );
	tapped.lift ( 2, 280 );
	report.expect ( tapped.count ( input::gesture::TAP ) == 2 && tapped.count ( input::gesture::DOUBLE_TAP ) == 1, "and another 190 ms later beside it makes the two a double tap" );
	tapped.land ( 3, 120.0f, 110.0f, 380 );
	tapped.lift ( 3, 440 );
	report.same ( tapped.count ( input::gesture::DOUBLE_TAP ), 1, "a third tap starts anew" );

	fingers_bench apart;

	apart.land ( 1, 100.0f, 100.0f, 0 );
	apart.lift ( 1, 50 );
	apart.land ( 1, 160.0f, 100.0f, 150 );
	apart.lift ( 1, 200 );
	apart.land ( 1, 160.0f, 100.0f, 600 );
	apart.lift ( 1, 650 );
	report.expect ( apart.count ( input::gesture::TAP ) == 3 && apart.count ( input::gesture::DOUBLE_TAP ) == 0, "taps 60 units or 450 ms apart are single ones" );

	fingers_bench swiped;

	swiped.land ( 1, 300.0f, 300.0f, 0 );
	swiped.move ( 1, 260.0f, 310.0f, 60 );
	report.same ( swiped.count ( input::gesture::SWIPE_LEFT ), 0, "40 units are no swipe yet" );
	swiped.move ( 1, 250.0f, 312.0f, 80 );
	swiped.move ( 1, 100.0f, 312.0f, 120 );
	swiped.lift ( 1, 140 );
	report.expect ( swiped.count ( input::gesture::SWIPE_LEFT ) == 1 && swiped.moment ( input::gesture::SWIPE_LEFT ) == 80 && swiped.count ( input::gesture::TAP ) == 0, "50 are one swipe to the left, however far it goes on, and no tap" );
	swiped.land ( 1, 300.0f, 300.0f, 1000 );
	swiped.move ( 1, 300.0f, 360.0f, 1400 );
	swiped.lift ( 1, 1410 );
	report.same ( swiped.count ( input::gesture::SWIPE_DOWN ), 0, "a slow drag of 60 units in 400 ms is no swipe" );
	swiped.fingers.unit = 2.0f;
	swiped.land ( 1, 300.0f, 300.0f, 2000 );
	swiped.move ( 1, 300.0f, 210.0f, 2050 );
	report.same ( swiped.count ( input::gesture::SWIPE_UP ), 0, "at two pixels a unit 90 pixels are 45 units" );
	swiped.move ( 1, 300.0f, 200.0f, 2060 );
	report.same ( swiped.count ( input::gesture::SWIPE_UP ), 1, "and 100 pixels are a swipe" );

	fingers_bench rested;

	rested.land ( 1, 50.0f, 50.0f, 0 );
	input::fingers_wait ( rested.fingers, 499 * FINGERS_TESTS_MS, rested.held );
	report.same ( rested.count ( input::gesture::LONG_PRESS ), 0, "half a second is not over at 499 ms" );
	input::fingers_wait ( rested.fingers, 516 * FINGERS_TESTS_MS, rested.held );
	report.expect ( rested.moment ( input::gesture::LONG_PRESS ) == 500 && rested.held.touch.gestures [ static_cast < int32_t > ( input::gesture::LONG_PRESS ) ], "a finger that rests presses at 500 ms, not when the next frame looks" );
	rested.lift ( 1, 900 );
	report.expect ( !rested.held.touch.gestures [ static_cast < int32_t > ( input::gesture::LONG_PRESS ) ] && rested.count ( input::gesture::TAP ) == 0, "is held until it lifts, and is no tap" );

}

void tests::two_fingers_spread_and_turn ( check& report ) {

	fingers_bench bench;
	const float* spans = bench.held.touch.spans;

	bench.land ( 1, 200.0f, 200.0f, 0 );
	bench.land ( 2, 300.0f, 200.0f, 10 );
	report.close ( static_cast < double > ( spans [ 0 ] ), 0.0, 1.0e-6, "two fingers begin at 0" );
	bench.move ( 2, 400.0f, 200.0f, 20 );
	report.close ( static_cast < double > ( spans [ 0 ] ), 1.0, 1.0e-6, "twice as far apart is 1" );
	bench.move ( 2, 250.0f, 200.0f, 30 );
	report.close ( static_cast < double > ( spans [ 0 ] ), -1.0, 1.0e-6, "half as far is -1" );
	bench.move ( 2, 300.0f, 300.0f, 40 );
	report.close ( static_cast < double > ( spans [ 0 ] ), 0.5, 1.0e-5, "100 to the side and 100 down is half a doubling" );
	report.close ( static_cast < double > ( spans [ 1 ] ), 0.5, 1.0e-5, "and an eighth of a turn, half of the quarter that is 1" );
	bench.move ( 2, 200.0f, 300.0f, 50 );
	report.close ( static_cast < double > ( spans [ 1 ] ), 1.0, 1.0e-5, "a quarter turn is 1" );
	bench.lift ( 2, 60 );
	report.expect ( spans [ 0 ] == 0.0f && spans [ 1 ] == 0.0f, "both go back to 0 when a finger lifts" );
	bench.lift ( 1, 70 );
	report.same ( bench.count ( input::gesture::TAP ), 0, "and neither finger was a tap" );

	int32_t drags = 0;

	for ( int32_t i = 0; i < bench.held.changes.count; i++ )
		drags += bench.held.changes.changes [ i ].kind == input::change_kind::DRAG ? 1 : 0;

	report.same ( drags, 0, "two fingers drag nothing" );

}

void tests::a_dragging_finger_turns_the_aim_at_its_moment ( check& report ) {

	fingers_bench bench;
	input::action_map map;
	input::action_player player;
	input::moment_rules rules;
	lathe::input out;
	stock::text why;
	stock::lines_writer first;
	stock::lines_writer second;
	input::action_map again;

	if ( !report.expect ( input::maps_read ( FINGERS_TESTS_ACTIONS, stock::length ( FINGERS_TESTS_ACTIONS ), map, why ), why.get ( ) ) )
		return;

	input::maps_write ( map, first );
	report.expect ( input::maps_read ( first.out.get ( ), first.out.size ( ), again, why ), why.get ( ) );
	input::maps_write ( again, second );
	report.same ( second.out.take ( ), first.out.get ( ), "drags, gestures and two fingers are written and read back" );

	const char* refused [ 4 ] = { "bind fire gesture wave", "bind zoom fingers pinch", "bind fire drag", "bind move gesture tap" };

	for ( const char* one : refused ) {

		stock::text letters ( stock::writer ( ).add ( FINGERS_TESTS_ACTIONS ).add ( one ).letter ( '\n' ).get ( ) );

		report.expect ( !input::maps_read ( letters.get ( ), letters.size ( ), again, why ), one );

	}

	input::actions_start ( map, player );
	input::stamps_window ( bench.held.changes, 0, 10 * FINGERS_TESTS_MS );
	bench.land ( 1, 100.0f, 100.0f, 1 );
	bench.move ( 1, 120.0f, 100.0f, 4 );
	bench.move ( 1, 140.0f, 90.0f, 8 );
	input::actions_sample ( map, player, bench.held, 10 * FINGERS_TESTS_MS );
	input::actions_fill ( map, player, out );
	input::moments_fill ( map, player, bench.held, rules, 0.01, out );
	report.close ( static_cast < double > ( out.aim.x ), 0.4, 1.0e-5, "40 units at 0.01 turn the aim 0.4 radians" );
	report.expect ( out.event_count == 3 && stock::abs ( out.events [ 1 ].fraction - 0.4f ) < 0.0001f && stock::abs ( out.events [ 1 ].aim.x - 0.2f ) < 0.0001f, "and 4 of the 10 ms into the tick it has turned half of that" );

}

tests::handling_bench::~handling_bench ( ) {

	stock::destroy ( play );

}

bool tests::handling_bench::open ( check& report ) {

	stock::text why;

	if ( !report.expect ( input::maps_read ( FINGERS_TESTS_ACTIONS, stock::length ( FINGERS_TESTS_ACTIONS ), map, why ), why.get ( ) ) || !report.expect ( interface_bench_start ( shown ), "the pixel font opens" ) )
		return false;

	play = stock::create < play::play_state > ( stock::memory_tag::WORLD );
	input::remapping_start ( desk, map );
	play->stage.desk = &desk;
	shown.at.self = &play->stage;
	show ( true );

	return report.same ( play->stage.touchables.count ( ), 2, "a stick and a button are on the screen" );

}

void tests::handling_bench::show ( bool controls ) {

	gui::stage_begin ( play->stage, &shown.font, 1u, 1280.0f, 720.0f );

	if ( controls ) {

		shown.screen.thumb_stick ( "move", 160.0f );
		shown.screen.anchor_at ( 0.0f, 1.0f, 40.0f, -40.0f );
		shown.screen.thumb_button ( "fire", "Fire", 80.0f );
		shown.screen.anchor_at ( 1.0f, 1.0f, -40.0f, -40.0f );

	}

	shown.clicks += shown.screen.button ( "Menu" ) ? 1 : 0;
	gui::stage_end ( play->stage );
	play::interface_settle ( play->stage );

}

bool tests::handling_bench::contact ( os::event_kind kind, uint32_t id, float x, float y, int64_t at ) {

	os::event made;

	made.kind = kind;
	made.time = at * FINGERS_TESTS_MS;
	made.touch.id = id;
	made.touch.x = x;
	made.touch.y = y;
	made.touch.pressure = 0.5f;
	made.touch.down = kind == os::event_kind::CONTACT_DOWN || kind == os::event_kind::CONTACT_MOVED;
	made.x = static_cast < int32_t > ( x );
	made.y = static_cast < int32_t > ( y );

	return play::handling_event ( *play, made, true, held );

}

bool tests::handling_bench::mouse ( os::event_kind kind, int32_t x, int32_t y, int64_t at ) {

	os::event made;

	made.kind = kind;
	made.time = at * FINGERS_TESTS_MS;
	made.x = x;
	made.y = y;

	return play::handling_event ( *play, made, true, held );

}

void tests::controls_on_the_screen_work_actions ( check& report ) {

	handling_bench bench;

	if ( !bench.open ( report ) )
		return;

	input::action_player player;
	const input::action_value* move = nullptr;
	const input::action_value* fire = nullptr;

	input::actions_start ( bench.map, player );
	bench.contact ( os::event_kind::CONTACT_DOWN, 1, 120.0f, 600.0f, 5 );
	bench.contact ( os::event_kind::CONTACT_MOVED, 1, 160.0f, 600.0f, 10 );
	bench.contact ( os::event_kind::CONTACT_DOWN, 2, 1200.0f, 640.0f, 12 );
	input::actions_sample ( bench.map, player, bench.held, 16 * FINGERS_TESTS_MS );
	move = input::actions_value ( bench.map, player, "move" );
	fire = input::actions_value ( bench.map, player, "fire" );
	report.close ( static_cast < double > ( move->x ), 0.5, 1.0e-6, "40 pixels right of the middle of a stick 160 wide push it half way" );
	report.expect ( fire->held && fire->pressed, "while the other thumb presses the button" );

	bench.show ( true );

	const gui::stage_grip* grip = gui::touches_grip ( bench.play->stage, bench.play->stage.ui.nodes [ bench.play->stage.touchables [ 0 ].node ].id );

	report.expect ( grip && grip->x == 0.5f, "and the knob is drawn there" );
	bench.contact ( os::event_kind::CONTACT_MOVED, 1, 120.0f, 300.0f, 20 );
	bench.contact ( os::event_kind::CONTACT_UP, 2, 1200.0f, 640.0f, 24 );
	input::actions_sample ( bench.map, player, bench.held, 32 * FINGERS_TESTS_MS );
	report.expect ( move->x == 0.0f && move->y == -1.0f && !fire->held, "a thumb that leaves the stick upward still pushes it all the way up" );
	bench.show ( false );
	play::handling_settle ( *bench.play, 40 * FINGERS_TESTS_MS, bench.held );
	input::actions_sample ( bench.map, player, bench.held, 48 * FINGERS_TESTS_MS );
	report.expect ( move->y == 0.0f && bench.play->handling.fingers.down.empty ( ), "a stick that is taken off the screen lets go" );

}

void tests::a_finger_works_the_interface_and_the_mouse_an_on_screen_control ( check& report ) {

	handling_bench bench;

	if ( !bench.open ( report ) )
		return;

	const gui::node* menu = interface_find ( bench.play->stage, gui::node_kind::BUTTON, "Menu" );

	if ( !report.expect ( menu != nullptr, "the menu button is there" ) )
		return;

	float x = menu->x + menu->width * 0.5f;
	float y = menu->y + menu->height * 0.5f;

	bench.contact ( os::event_kind::CONTACT_DOWN, 7, x, y, 0 );
	bench.show ( true );
	bench.contact ( os::event_kind::CONTACT_UP, 7, x, y, 60 );

	for ( int32_t i = 0; i < HANDLING_LEAVES + 1; i++ ) {

		play::handling_settle ( *bench.play, ( 70 + i ) * FINGERS_TESTS_MS, bench.held );
		bench.show ( true );

	}

	report.same ( bench.shown.clicks, 1, "a finger clicks a button of the interface once" );
	report.expect ( !bench.play->stage.pointer.inside, "and leaves no pointer resting there" );

	int32_t gestures = 0;

	for ( int32_t i = 0; i < bench.held.changes.count; i++ )
		gestures += bench.held.changes.changes [ i ].kind == input::change_kind::GESTURE ? 1 : 0;

	report.same ( gestures, 0, "a tap on a button is not a tap for the game" );
	bench.held.mouse [ 0 ] = true;
	report.expect ( bench.mouse ( os::event_kind::MOUSE_DOWN, 1200, 640, 100 ) && bench.held.touch.presses [ 2 ], "the mouse presses an on-screen button too" );
	play::handling_settle ( *bench.play, 101 * FINGERS_TESTS_MS, bench.held );
	report.expect ( !bench.held.mouse [ 0 ], "which is then no mouse button for the game" );
	bench.mouse ( os::event_kind::MOUSE_UP, 1200, 640, 110 );
	report.expect ( !bench.held.touch.presses [ 2 ] && !bench.mouse ( os::event_kind::MOUSE_DOWN, 640, 300, 120 ), "lets go of it, and anywhere else is the mouse" );

}

void tests::the_screen_tells_its_fingers_and_pen ( check& report ) {

	handling_bench bench;

	if ( !bench.open ( report ) )
		return;

	lathe::screen_look seen;
	os::event pen;

	play::handling_screen ( bench.play, seen );
	report.expect ( !seen.touched && seen.count == 0 && !seen.pen.present, "nothing at first" );
	bench.contact ( os::event_kind::CONTACT_DOWN, 4, 600.0f, 300.0f, 0 );
	bench.contact ( os::event_kind::CONTACT_MOVED, 4, 610.0f, 320.0f, 5 );
	pen.kind = os::event_kind::CONTACT_MOVED;
	pen.touch.id = 9;
	pen.touch.tool = os::contact_tool::PEN;
	pen.touch.x = 200.0f;
	pen.touch.y = 100.0f;
	pen.touch.tilt_x = 30.0f;
	play::handling_event ( *bench.play, pen, true, bench.held );
	play::handling_screen ( bench.play, seen );
	report.expect ( seen.touched && seen.count == 1 && seen.fingers [ 0 ].number == 4 && seen.fingers [ 0 ].from.x == 600.0f && seen.fingers [ 0 ].at.y == 320.0f && seen.fingers [ 0 ].pressure == 0.5f, "a finger, where it landed and where it is" );
	report.expect ( seen.pen.present && !seen.pen.down && seen.pen.at.x == 200.0f && seen.pen.lean.x == 30.0f, "and a pen that hovers and leans" );

	for ( uint32_t i = 0; i < 40; i++ )
		bench.contact ( os::event_kind::CONTACT_DOWN, 100 + i, 640.0f, 200.0f, 10 );

	seen = lathe::screen_look ( );
	play::handling_screen ( bench.play, seen );
	report.expect ( seen.count == LATHE_FINGERS && bench.play->handling.fingers.down.count ( ) == FINGERS_MOST, "a screen that claims forty fingers is held to its limits" );
	play::handling_drop ( *bench.play, 20 * FINGERS_TESTS_MS, bench.held );
	report.same ( bench.play->handling.fingers.down.count ( ), 0, "and all of them can be let go" );
	bench.mouse ( os::event_kind::MOUSE_DOWN, 640, 300, 30 );
	seen = lathe::screen_look ( );
	play::handling_screen ( bench.play, seen );
	report.expect ( !seen.touched, "the mouse was used last" );

}

void tests::fingers_tests ( suite& into ) {

	into.add ( "taps_swipes_and_holds_are_told_apart", taps_swipes_and_holds_are_told_apart );
	into.add ( "two_fingers_spread_and_turn", two_fingers_spread_and_turn );
	into.add ( "a_dragging_finger_turns_the_aim_at_its_moment", a_dragging_finger_turns_the_aim_at_its_moment );
	into.add ( "controls_on_the_screen_work_actions", controls_on_the_screen_work_actions );
	into.add ( "a_finger_works_the_interface_and_the_mouse_an_on_screen_control", a_finger_works_the_interface_and_the_mouse_an_on_screen_control );
	into.add ( "the_screen_tells_its_fingers_and_pen", the_screen_tells_its_fingers_and_pen );

}