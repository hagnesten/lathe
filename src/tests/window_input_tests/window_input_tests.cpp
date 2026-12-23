#include "tests/window_input_tests/window_input_tests.h"
#include "tests/window_tests/window_tests.h"
#include "os/window/window_feed/window_feed.h"
#include "os/window/touching/touching.h"
#include "os/windows/pointers/pointers.h"
#include "os/window/keys/keys.h"
#include "os/process/machine/machine.h"
#include "os/window/clipboard/clipboard.h"

int32_t tests::window_input_collect ( const os::window* from, stock::list < os::event >& out ) {

	os::event got;

	out.clear ( );
	os::window_pump ( );

	while ( os::event_next ( got ) )
		if ( got.from == from )
			out.push ( got );

	return out.count ( );

}

int32_t tests::window_input_count ( const stock::list < os::event >& events, os::event_kind kind ) {

	int32_t found = 0;

	for ( const os::event& each : events )
		if ( each.kind == kind )
			found++;

	return found;

}

const os::event* tests::window_input_find ( const stock::list < os::event >& events, os::event_kind kind ) {

	for ( const os::event& each : events )
		if ( each.kind == kind )
			return &each;

	return nullptr;

}

void tests::keys_map_scan_codes_both_ways ( check& report ) {

	int32_t broken = 0;
	int32_t named = 0;

	for ( int32_t i = 1; i < static_cast < int32_t > ( os::key::COUNT ); i++ ) {

		os::key each = static_cast < os::key > ( i );
		uint32_t code = os::key_code ( each );

		if ( code != 0 && os::key_from_code ( code ) != each )
			broken++;

		const char* name = os::key_name ( each );

		if ( name && name [ 0 ] )
			named++;

	}

	report.same ( broken, 0, "every key's scan code reads back as the same key" );
	report.same ( named, static_cast < int32_t > ( os::key::COUNT ) - 1, "every key has a name" );
	report.expect ( os::key_from_code ( 0x1E ) == os::key::A && os::key_from_code ( 0x2C ) == os::key::Z, "letters by position" );
	report.expect ( os::key_from_code ( 0x1C ) == os::key::ENTER && os::key_from_code ( 0x1C | KEYS_EXTENDED ) == os::key::NUMPAD_ENTER, "the extended bit tells the two enter keys apart" );
	report.expect ( os::key_from_code ( 0x48 | KEYS_EXTENDED ) == os::key::UP && os::key_from_code ( 0x48 ) == os::key::NUMPAD_8, "the arrow and the keypad eight share a scan code" );
	report.expect ( os::key_from_code ( 0x1D ) == os::key::CONTROL_LEFT && os::key_from_code ( 0x1D | KEYS_EXTENDED ) == os::key::CONTROL_RIGHT, "left and right control" );
	report.expect ( os::key_from_code ( 0x1FF ) == os::key::NONE && os::key_from_code ( 0 ) == os::key::NONE, "unknown codes are no key" );
	report.expect ( os::key_label ( os::key::A ).size ( ) > 0, "keys have a label from the current layout" );

}

void tests::key_messages_become_key_events_with_repeats ( check& report ) {

	if ( !window_able ( report ) )
		return;

	os::window* opened = os::window_open ( window_quiet ( 200, 120 ) );
	stock::list < os::event > got;

	if ( !report.expect ( opened != nullptr, "a hidden window opens" ) )
		return;

	window_input_collect ( opened, got );
	os::window_feed_key ( opened, os::key::A, true );
	window_input_collect ( opened, got );
	report.same ( window_input_count ( got, os::event_kind::KEY_DOWN ), 1, "a key down is one event" );
	report.expect ( got.count ( ) > 0 && got [ 0 ].pressed == os::key::A && !got [ 0 ].repeat && got [ 0 ].code == 0x1E, "it names the key, its scan code, and is not a repeat" );
	report.expect ( os::key_down ( opened, os::key::A ), "the key is held" );
	os::window_feed_key ( opened, os::key::A, true );
	window_input_collect ( opened, got );
	report.expect ( got.count ( ) == 1 && got [ 0 ].kind == os::event_kind::KEY_DOWN && got [ 0 ].repeat, "a second down while held is a repeat" );
	os::window_feed_key ( opened, os::key::A, false );
	window_input_collect ( opened, got );
	report.expect ( got.count ( ) == 1 && got [ 0 ].kind == os::event_kind::KEY_UP && got [ 0 ].pressed == os::key::A, "a key up" );
	report.expect ( !os::key_down ( opened, os::key::A ), "the key is no longer held" );
	os::window_feed_key ( opened, os::key::A, false );
	window_input_collect ( opened, got );
	report.same ( window_input_count ( got, os::event_kind::KEY_UP ), 0, "a key up for a key not held is dropped" );
	os::window_feed_key ( opened, os::key::UP, true );
	os::window_feed_key ( opened, os::key::NUMPAD_ENTER, true );
	window_input_collect ( opened, got );
	report.expect ( got.count ( ) == 2 && got [ 0 ].pressed == os::key::UP && got [ 1 ].pressed == os::key::NUMPAD_ENTER, "extended keys arrive as themselves" );
	os::window_feed_key ( opened, os::key::UP, false );
	os::window_feed_key ( opened, os::key::NUMPAD_ENTER, false );
	window_input_collect ( opened, got );
	os::window_close ( opened );

}

void tests::held_modifiers_ride_on_later_events ( check& report ) {

	if ( !window_able ( report ) )
		return;

	os::window* opened = os::window_open ( window_quiet ( 200, 120 ) );
	stock::list < os::event > got;

	if ( !report.expect ( opened != nullptr, "a hidden window opens" ) )
		return;

	os::window_feed_key ( opened, os::key::SHIFT_LEFT, true );
	os::window_feed_key ( opened, os::key::CONTROL_RIGHT, true );
	os::window_feed_key ( opened, os::key::K, true );
	window_input_collect ( opened, got );

	uint32_t held = got.count ( ) == 3 ? got [ 2 ].modifiers : 0u;

	report.expect ( ( held & WINDOW_MODIFIER_SHIFT ) != 0 && ( held & WINDOW_MODIFIER_CONTROL ) != 0, "shift and control are on the next key" );
	report.expect ( ( held & WINDOW_MODIFIER_ALT ) == 0 && ( held & WINDOW_MODIFIER_META ) == 0, "and nothing else" );
	report.same ( os::key_modifiers ( opened ) & ( WINDOW_MODIFIER_SHIFT | WINDOW_MODIFIER_CONTROL ), WINDOW_MODIFIER_SHIFT | WINDOW_MODIFIER_CONTROL, "the window reports them too" );
	os::window_feed_key ( opened, os::key::SHIFT_LEFT, false );
	os::window_feed_key ( opened, os::key::CONTROL_RIGHT, false );
	os::window_feed_key ( opened, os::key::K, false );
	window_input_collect ( opened, got );
	report.same ( got.count ( ) == 3 ? got [ 2 ].modifiers & ( WINDOW_MODIFIER_SHIFT | WINDOW_MODIFIER_CONTROL ) : 99u, 0, "released modifiers are gone" );
	os::window_close ( opened );

}

void tests::text_messages_join_surrogates_and_drop_controls ( check& report ) {

	if ( !window_able ( report ) )
		return;

	os::window* opened = os::window_open ( window_quiet ( 200, 120 ) );
	stock::list < os::event > got;

	if ( !report.expect ( opened != nullptr, "a hidden window opens" ) )
		return;

	os::window_feed_text ( opened, 0x41 );
	os::window_feed_text ( opened, 0xE9 );
	os::window_feed_text ( opened, 0xD83D );
	os::window_feed_text ( opened, 0xDE00 );
	window_input_collect ( opened, got );
	report.same ( window_input_count ( got, os::event_kind::TEXT ), 3, "three characters" );
	report.expect ( got.count ( ) == 3 && got [ 0 ].code == 0x41 && got [ 1 ].code == 0xE9 && got [ 2 ].code == 0x1F600, "a surrogate pair becomes one code point" );
	os::window_feed_text ( opened, 0x08 );
	os::window_feed_text ( opened, 0x0D );
	os::window_feed_text ( opened, 0x7F );
	os::window_feed_text ( opened, 0x9B );
	window_input_collect ( opened, got );
	report.same ( window_input_count ( got, os::event_kind::TEXT ), 0, "control characters are not text" );
	os::window_feed_text ( opened, 0xDE00 );
	os::window_feed_text ( opened, 0xD83D );
	os::window_feed_text ( opened, 0x42 );
	window_input_collect ( opened, got );
	report.expect ( got.count ( ) == 3 && got [ 0 ].code == 0xFFFD && got [ 1 ].code == 0xFFFD && got [ 2 ].code == 0x42, "lone surrogates become replacement characters" );
	os::window_close ( opened );

}

void tests::typed_characters_carry_their_letters ( check& report ) {

	if ( !window_able ( report ) )
		return;

	os::window* opened = os::window_open ( window_quiet ( 200, 120 ) );
	stock::list < os::event > got;

	if ( !report.expect ( opened != nullptr, "a hidden window opens" ) )
		return;

	window_input_collect ( opened, got );
	os::window_feed_text ( opened, 0x4E );
	os::window_feed_text ( opened, 0xE9 );
	os::window_feed_text ( opened, 0x20AC );
	os::window_feed_text ( opened, 0xD83D );
	os::window_feed_text ( opened, 0xDE00 );
	window_input_collect ( opened, got );

	if ( report.same ( window_input_count ( got, os::event_kind::TEXT ), 4, "four characters" ) ) {

		report.expect ( stock::text ( os::event_text ( got [ 0 ] ) ) == "N", "a letter's event carries the letter as text, which is what the editor types into a field" );
		report.expect ( stock::text ( os::event_text ( got [ 1 ] ) ) == "\xC3\xA9" && stock::text ( os::event_text ( got [ 2 ] ) ) == "\xE2\x82\xAC", "two and three byte characters come as UTF-8" );
		report.expect ( stock::text ( os::event_text ( got [ 3 ] ) ) == "\xF0\x9F\x98\x80", "a surrogate pair comes as one four byte character" );

	}

	os::window_close ( opened );

}

void tests::clipboard_text_turns_line_ends_both_ways ( check& report ) {

	stock::list < wchar_t > wide;
	const wchar_t windows [ ] = { L'a', L'\r', L'\n', L'b', L'\r', L'c', 0xE9, L'\n' };

	os::clipboard_to_wide ( stock::text ( "a\nb\r\nc" ), wide );
	report.expect ( wide.count ( ) == 8 && wide [ 1 ] == L'\r' && wide [ 2 ] == L'\n' && wide [ 4 ] == L'\r' && wide [ 5 ] == L'\n' && wide [ 6 ] == L'c' && wide [ 7 ] == 0,"text goes to the clipboard with Windows line ends, each once, and an end mark" );
	report.expect ( os::clipboard_from_wide ( windows, 8 ) == "a\nb\nc\xC3\xA9\n", "and comes back with plain ones, a lone carriage return too, as UTF-8" );
	report.expect ( os::clipboard_from_wide ( nullptr, 0 ).empty ( ), "an empty clipboard reads as no text" );

}

void tests::mouse_messages_become_mouse_events ( check& report ) {

	if ( !window_able ( report ) )
		return;

	os::window* opened = os::window_open ( window_quiet ( 200, 120 ) );
	stock::list < os::event > got;

	if ( !report.expect ( opened != nullptr, "a hidden window opens" ) )
		return;

	window_input_collect ( opened, got );
	os::window_feed_mouse_move ( opened, 10, 20 );
	window_input_collect ( opened, got );

	const os::event* moved = window_input_find ( got, os::event_kind::MOUSE_MOVED );

	report.expect ( window_input_count ( got, os::event_kind::MOUSE_ENTERED ) >= 1, "the first move enters" );
	report.same ( window_input_count ( got, os::event_kind::MOUSE_MOVED ), 1, "and moves" );
	report.expect ( moved && moved->x == 10 && moved->y == 20, "at the given point" );
	os::window_feed_mouse_move ( opened, 10, 20 );
	window_input_collect ( opened, got );
	report.same ( window_input_count ( got, os::event_kind::MOUSE_MOVED ), 0, "a move to the same point is no move" );
	os::window_feed_mouse_move ( opened, -5, 300 );
	window_input_collect ( opened, got );
	moved = window_input_find ( got, os::event_kind::MOUSE_MOVED );
	report.expect ( moved && moved->x == -5 && moved->y == 300, "points outside the window keep their sign" );
	os::window_feed_button ( opened, os::mouse_button::LEFT, true, 30, 40 );
	window_input_collect ( opened, got );

	const os::event* pressed = window_input_find ( got, os::event_kind::MOUSE_DOWN );

	report.expect ( pressed && pressed->button == os::mouse_button::LEFT && pressed->x == 30 && pressed->y == 40, "a left press" );
	report.expect ( os::mouse_down ( opened, os::mouse_button::LEFT ), "the button is held" );
	os::window_feed_button ( opened, os::mouse_button::LEFT, false, 31, 41 );
	os::window_feed_button ( opened, os::mouse_button::RIGHT, false, 31, 41 );
	window_input_collect ( opened, got );
	report.same ( window_input_count ( got, os::event_kind::MOUSE_UP ), 1, "a release of a held button only" );
	report.expect ( !os::mouse_down ( opened, os::mouse_button::LEFT ), "the button is no longer held" );
	os::window_feed_button ( opened, os::mouse_button::FORWARD, true, 1, 1 );
	os::window_feed_button ( opened, os::mouse_button::BACK, true, 1, 1 );
	window_input_collect ( opened, got );

	int32_t sides = 0;

	for ( const os::event& each : got )
		if ( each.kind == os::event_kind::MOUSE_DOWN )
			sides = sides * 10 + ( each.button == os::mouse_button::FORWARD ? 1 : each.button == os::mouse_button::BACK ? 2 : 9 );

	report.same ( sides, 12, "the side buttons are told apart" );
	os::window_feed_button ( opened, os::mouse_button::FORWARD, false, 1, 1 );
	os::window_feed_button ( opened, os::mouse_button::BACK, false, 1, 1 );
	os::window_feed_wheel ( opened, -1.0f, 50, 60 );
	window_input_collect ( opened, got );

	int32_t wheels = 0;

	for ( const os::event& each : got ) {

		if ( each.kind != os::event_kind::MOUSE_WHEEL )
			continue;

		wheels++;
		report.close ( each.delta_y, -1.0, 0.0, "one step toward the user" );
		report.expect ( each.x == 50 && each.y == 60, "at the window point under the mouse" );

	}

	report.same ( wheels, 1, "one wheel event" );
	os::window_close ( opened );

}

void tests::a_finger_and_a_pen_touch_and_lead_the_mouse ( check& report ) {

	if ( !window_able ( report ) )
		return;

	os::window* opened = os::window_open ( window_quiet ( 200, 120 ) );
	stock::list < os::event > got;

	if ( !report.expect ( opened != nullptr, "a hidden window opens" ) )
		return;

	os::contact first;
	os::contact second;

	first.id = 7;
	first.x = 10.5f;
	first.y = 20.0f;
	second.id = 9;
	second.x = 90.0f;
	window_input_collect ( opened, got );
	os::window_note_contact ( opened, os::event_kind::CONTACT_MOVED, first );
	window_input_collect ( opened, got );
	report.same ( got.count ( ), 0, "a finger that never came down does nothing" );
	os::window_note_contact ( opened, os::event_kind::CONTACT_DOWN, first );
	os::window_note_contact ( opened, os::event_kind::CONTACT_DOWN, first );
	os::window_note_contact ( opened, os::event_kind::CONTACT_DOWN, second );
	window_input_collect ( opened, got );

	const os::event* down = window_input_find ( got, os::event_kind::CONTACT_DOWN );
	const os::event* press = window_input_find ( got, os::event_kind::MOUSE_DOWN );

	report.same ( window_input_count ( got, os::event_kind::CONTACT_DOWN ), 2, "two fingers are told apart, and a second down of the same one is dropped" );
	report.expect ( down && down->touch.id == 7 && down->touch.down && down->touch.x == 10.5f, "with the place to a part of a pixel" );
	report.expect ( window_input_count ( got, os::event_kind::MOUSE_DOWN ) == 1 && press && press->touched && press->x == 10 && press->y == 20, "only the first presses as a mouse would, and says it is a touch" );
	report.expect ( !os::mouse_down ( opened, os::mouse_button::LEFT ), "the mouse button itself is not held" );
	first.x = 15.0f;
	os::window_note_contact ( opened, os::event_kind::CONTACT_MOVED, second );
	os::window_note_contact ( opened, os::event_kind::CONTACT_MOVED, first );
	os::window_note_contact ( opened, os::event_kind::CONTACT_UP, first );
	os::window_note_contact ( opened, os::event_kind::CONTACT_MOVED, second );
	window_input_collect ( opened, got );
	report.same ( window_input_count ( got, os::event_kind::MOUSE_MOVED ), 2, "the mouse follows the first finger and not the one that stays" );
	report.expect ( window_input_count ( got, os::event_kind::MOUSE_UP ) == 1 && window_input_count ( got, os::event_kind::MOUSE_LEFT ) == 1, "and leaves when it lifts" );
	os::window_release_input ( opened );
	window_input_collect ( opened, got );
	report.expect ( window_input_count ( got, os::event_kind::CONTACT_CANCELED ) == 1 && got [ 0 ].touch.id == 9, "losing the window cancels the finger still down" );

	os::contact pen;

	pen.id = 40;
	pen.tool = os::contact_tool::PEN;
	pen.x = 60.0f;
	pen.y = 30.0f;
	os::window_note_contact ( opened, os::event_kind::CONTACT_MOVED, pen );
	window_input_collect ( opened, got );
	down = window_input_find ( got, os::event_kind::CONTACT_MOVED );
	report.expect ( down && !down->touch.down && window_input_count ( got, os::event_kind::MOUSE_MOVED ) == 1, "a pen above the screen moves the mouse without touching" );
	pen.barrel = true;
	pen.pressure = 0.25f;
	os::window_note_contact ( opened, os::event_kind::CONTACT_DOWN, pen );
	pen.barrel = false;
	os::window_note_contact ( opened, os::event_kind::CONTACT_UP, pen );
	window_input_collect ( opened, got );
	press = window_input_find ( got, os::event_kind::MOUSE_DOWN );

	const os::event* release = window_input_find ( got, os::event_kind::MOUSE_UP );

	report.expect ( press && press->button == os::mouse_button::RIGHT && release && release->button == os::mouse_button::RIGHT, "with its button held it presses the right one, and lets go of the one it pressed" );
	report.same ( window_input_count ( got, os::event_kind::MOUSE_LEFT ), 0, "a pen that lifts is still over the window" );
	os::window_close ( opened );

}

#if defined ( _WIN32 )

void tests::windows_pointers_are_read_as_fingers_and_pens ( check& report ) {

	os::win32_pointer_touch finger = { };
	os::win32_pointer_pen pen = { };

	report.expect ( os::win32_pointer_finger ( finger ).pressure == 1.0f, "a screen that measures no pressure reads as fully pressed" );
	finger.mask = WIN32_TOUCH_HAS_PRESSURE;
	finger.pressure = 512;
	report.expect ( os::win32_pointer_finger ( finger ).pressure == 0.5f, "512 of 1024 is half" );
	pen.mask = WIN32_PEN_HAS_PRESSURE;
	pen.pressure = 256;
	pen.tilt_x = -30;
	pen.tilt_y = 45;
	pen.rotation = 90;
	pen.flags = WIN32_PEN_BARREL;

	os::contact read = os::win32_pointer_stylus ( pen );

	report.expect ( read.tool == os::contact_tool::PEN && read.barrel && read.pressure == 0.25f, "a pen's button and pressure" );
	report.expect ( read.tilt_x == -30.0f && read.tilt_y == 45.0f && read.twist == 90.0f, "and how it leans and turns, in degrees" );
	pen.flags = WIN32_PEN_INVERTED;
	report.expect ( os::win32_pointer_stylus ( pen ).tool == os::contact_tool::ERASER, "turned around it erases" );

}

#endif

void tests::losing_focus_releases_held_keys ( check& report ) {

	if ( !window_able ( report ) )
		return;

	os::window* opened = os::window_open ( window_quiet ( 200, 120 ) );
	stock::list < os::event > got;

	if ( !report.expect ( opened != nullptr, "a hidden window opens" ) )
		return;

	os::window_feed_key ( opened, os::key::W, true );
	os::window_feed_key ( opened, os::key::D, true );
	window_input_collect ( opened, got );
	os::window_feed_focus ( opened, true );
	os::window_feed_focus ( opened, false );
	window_input_collect ( opened, got );
	report.same ( window_input_count ( got, os::event_kind::KEY_UP ), 2, "both held keys are released" );
	report.same ( window_input_count ( got, os::event_kind::FOCUS_LOST ), 1, "and the focus loss is reported" );
	report.expect ( !os::key_down ( opened, os::key::W ) && !os::key_down ( opened, os::key::D ), "nothing is left held" );
	os::window_close ( opened );

}

void tests::cursors_are_made_from_pixels_and_chosen_per_window ( check& report ) {

	if ( !window_able ( report ) )
		return;

	stock::list < uint32_t > pixels;

	pixels.resize ( 32 * 24 );

	for ( int32_t i = 0; i < pixels.count ( ); i++ )
		pixels [ i ] = ( i % 32 ) < 16 ? 0xFF2060E0u : 0x80FFFFFFu;

	os::cursor* made = os::cursor_make ( pixels.data ( ), 32, 24, 5, 7 );
	int32_t width = 0;
	int32_t height = 0;
	int32_t hot_x = 0;
	int32_t hot_y = 0;

	if ( !report.expect ( made != nullptr, "a cursor is made from pixels" ) )
		return;

	report.expect ( os::cursor_read ( made, width, height, hot_x, hot_y ), "it can be read back" );
	report.expect ( width == 32 && height == 24, "with its size" );
	report.expect ( hot_x == 5 && hot_y == 7, "and its hot spot" );
	report.expect ( os::cursor_make ( pixels.data ( ), 0, 24, 0, 0 ) == nullptr && os::cursor_make ( nullptr, 8, 8, 0, 0 ) == nullptr && os::cursor_make ( pixels.data ( ), 300, 2, 0, 0 ) == nullptr, "bad sizes and missing pixels are refused" );

	int32_t missing = 0;

	for ( int32_t i = 0; i < static_cast < int32_t > ( os::cursor_shape::COUNT ); i++ )
		if ( static_cast < os::cursor_shape > ( i ) != os::cursor_shape::HIDDEN && static_cast < os::cursor_shape > ( i ) != os::cursor_shape::CUSTOM && !os::cursor_system ( static_cast < os::cursor_shape > ( i ) ) )
			missing++;

	report.same ( missing, 0, "every system shape exists" );

	os::window* opened = os::window_open ( window_quiet ( 200, 120 ) );

	if ( report.expect ( opened != nullptr, "a hidden window opens" ) ) {

		os::window_set_custom_cursor ( opened, made );
		report.expect ( opened->input.shape == os::cursor_shape::CUSTOM && opened->input.custom == made, "the window takes the custom cursor" );
		os::cursor_free ( made );
		made = nullptr;
		report.expect ( opened->input.shape == os::cursor_shape::ARROW && opened->input.custom == nullptr, "freeing it puts the arrow back" );
		os::window_set_cursor ( opened, os::cursor_shape::CUSTOM );
		report.expect ( opened->input.shape == os::cursor_shape::ARROW, "asking for a custom cursor without one gives the arrow" );
		os::window_set_cursor ( opened, os::cursor_shape::TEXT );
		report.expect ( opened->input.shape == os::cursor_shape::TEXT, "shapes are kept per window" );
		os::window_close ( opened );

	}

	os::cursor_free ( made );

}

tests::typing_seen tests::window_input_typing ( const os::window* on ) {

	typing_seen seen;
	os::event got;

	os::window_pump ( );

	while ( os::event_next ( got ) )
		if ( got.from == on )
			typing_take ( got, seen );

	return seen;

}

void tests::windows_input_method_composes_and_commits_through_imm ( check& report ) {

#if defined ( _WIN32 )

	if ( !window_able ( report ) )
		return;

	os::window* opened = os::window_open ( window_quiet ( 200, 120 ) );

	if ( !report.expect ( opened != nullptr, "a hidden window opens" ) )
		return;

	os::window_ime_place place;
	typing_seen seen;

	window_input_typing ( opened );
	os::window_text_area ( opened, 40, 50, 2, 18 );
	report.expect ( os::window_ime_place_read ( opened, place ) && place.x == 40 && place.y == 50 && place.style == WINDOW_INPUT_TESTS_FORCE_POSITION, "window_text_area puts the input method's composition at the caret" );
	report.expect ( place.candidate_style == WINDOW_INPUT_TESTS_EXCLUDE && place.area [ 0 ] == 40 && place.area [ 1 ] == 50 && place.area [ 2 ] == 42 && place.area [ 3 ] == 68 && place.below_x == 40 && place.below_y == 68, "and keeps its candidate list below the caret, off the line being typed" );
	report.expect ( os::window_feed_composition_start ( opened ), "an input method starts a composition" );
	seen = window_input_typing ( opened );
	report.expect ( seen.started == 1 && seen.updated == 0 && seen.typed.empty ( ), "which is one composition started event and no text" );
	report.expect ( os::window_feed_composition ( opened, "\xE3\x81\x8B", 1, nullptr ), "an input method sends WM_IME_COMPOSITION for text it is building" );
	seen = window_input_typing ( opened );
	report.expect ( seen.updated == 1 && seen.preedit == "\xE3\x81\x8B" && seen.caret == 1 && seen.typed.empty ( ), "the window reads the UTF-16 composition string and caret, as ImmGetCompositionStringW gives them, into a composition with the caret after it, and types nothing" );
	os::window_feed_composition ( opened, "\xE3\x81\x8B\xE3\x82\x93", 2, nullptr );
	seen = window_input_typing ( opened );
	report.expect ( seen.updated == 1 && seen.preedit == "\xE3\x81\x8B\xE3\x82\x93" && seen.caret == 2, "the composition grows" );
	os::window_feed_composition ( opened, "\xE6\xBC\xA2\xF0\x9F\x98\x80\xE5\xAD\x97", 2, nullptr );
	seen = window_input_typing ( opened );
	report.expect ( seen.updated == 1 && seen.preedit == "\xE6\xBC\xA2\xF0\x9F\x98\x80\xE5\xAD\x97" && seen.caret == 2, "a caret after an emoji counts it as one character, not two UTF-16 units" );
	os::window_feed_composition ( opened, nullptr, 0, "\xE6\xBC\xA2\xE5\xAD\x97\xF0\x9F\x98\x80" );
	seen = window_input_typing ( opened );
	report.expect ( seen.committed == 1 && seen.commit == "\xE6\xBC\xA2\xE5\xAD\x97\xF0\x9F\x98\x80" && seen.typed == seen.commit && seen.updated == 0, "the chosen text is committed and typed once, the emoji whole" );
	os::window_feed_composition ( opened, "\xE3\x81\xAB", 1, "\xE6\x97\xA5\xE6\x9C\xAC" );
	seen = window_input_typing ( opened );
	report.expect ( seen.committed == 1 && seen.commit == "\xE6\x97\xA5\xE6\x9C\xAC" && seen.typed == seen.commit && seen.updated == 1 && seen.preedit == "\xE3\x81\xAB", "a commit and the next text being built can come in one message" );
	report.expect ( os::window_feed_composition_end ( opened ), "the input method ends the composition" );
	seen = window_input_typing ( opened );
	report.expect ( seen.ended == 1 && seen.typed.empty ( ), "which is one composition ended event" );
	os::window_text_input ( opened, false );
	report.expect ( !os::window_feed_composition ( opened, "x", 1, nullptr ) && window_input_typing ( opened ).updated == 0, "with text input off the window has no input context, so nothing composes" );
	os::window_text_input ( opened, true );
	report.expect ( os::window_feed_composition ( opened, "y", 1, nullptr ) && window_input_typing ( opened ).preedit == "y", "turned on again it composes" );
	os::window_close ( opened );

#else

	report.skip ( "IMM input contexts are Windows'; Linux input methods are proven through zwp_text_input_v3 and XIM" );

#endif

}

void tests::presses_keep_the_moment_they_were_heard ( check& report ) {

	os::listener heard;
	const int64_t ms = 1000000ll;
	const os::heard keys [ 4 ] = { { 100 * ms, os::heard_kind::KEY, 17, true }, { 104 * ms, os::heard_kind::KEY, 17, false }, { 105 * ms, os::heard_kind::BUTTON, 17, true }, { 120 * ms, os::heard_kind::KEY, 17, true } };

	for ( const os::heard& one : keys )
		os::listening_add ( heard, one );

	report.expect ( os::listening_time ( heard, os::heard_kind::KEY, 17, true, 130 * ms ) == 100 * ms && os::listening_time ( heard, os::heard_kind::KEY, 17, false, 130 * ms ) == 104 * ms && os::listening_time ( heard, os::heard_kind::KEY, 17, true, 130 * ms ) == 120 * ms, "three changes of a key read at 130 ms are given the times they were heard at: 100, 104 and 120 ms" );
	report.expect ( os::listening_time ( heard, os::heard_kind::KEY, 17, true, 140 * ms ) == 140 * ms, "a press the window reads before it is heard counts as now" );
	os::listening_add ( heard, { 141 * ms, os::heard_kind::KEY, 17, true } );
	os::listening_add ( heard, { 180 * ms, os::heard_kind::KEY, 17, true } );
	report.expect ( os::listening_time ( heard, os::heard_kind::KEY, 17, true, 190 * ms ) == 180 * ms, "and hearing it a moment later is not mistaken for the next press" );
	os::listening_add ( heard, { 200 * ms, os::heard_kind::KEY, 18, true } );
	os::listening_forget ( heard, 201 * ms );
	report.expect ( heard.waiting.empty ( ) && os::listening_time ( heard, os::heard_kind::KEY, 18, true, 300 * ms ) == 300 * ms, "what no window read is forgotten" );

	for ( int32_t i = 0; i < LISTENING_MOST + 10; i++ )
		os::listening_add ( heard, { 300 * ms + i, os::heard_kind::MOTION, 0, false, 1, -2 } );

	stock::list < os::heard > travel;
	int32_t x = 0;
	int32_t y = 0;

	os::listening_take_motion ( heard, travel );

	for ( const os::heard& one : travel ) {

		x += one.x;
		y += one.y;

	}

	report.expect ( travel.count ( ) == LISTENING_MOST && x == LISTENING_MOST + 10 && y == -2 * x && heard.waiting.empty ( ), "a mouse that moves more often than there is room for loses no distance" );

	if ( os::system_now ( ) != os::system_kind::WINDOWS )
		return;

	for ( int32_t i = 0; i < 2; i++ ) {

		bool started = os::listening_start ( heard );

		os::listening_stop ( heard );
		report.expect ( started && !heard.window && !heard.runner.started ( ), "the listening thread starts and ends, and starts again" );

	}

}

void tests::system_times_become_clock_times ( check& report ) {

	os::event_clock clock;
	const int64_t ms = 1000000ll;

	report.expect ( os::event_time ( clock, 1000, 5000 * ms ) == 5000 * ms, "the first event read is taken to have just happened" );
	report.expect ( os::event_time ( clock, 1010, 5030 * ms ) == 5010 * ms, "one stamped 10 ms later but read 30 ms later happened 10 ms later" );
	report.expect ( os::event_time ( clock, 1050, 5045 * ms ) == 5045 * ms && os::event_time ( clock, 1060, 5080 * ms ) == 5055 * ms, "one read sooner than any before sets the two clocks closer" );
	report.expect ( os::event_time ( clock, 7, 9000 * ms ) == 9000 * ms, "and a system clock that starts over is followed" );

}

void tests::window_input_tests ( suite& into ) {

	into.add ( "presses_keep_the_moment_they_were_heard", presses_keep_the_moment_they_were_heard );
	into.add ( "system_times_become_clock_times", system_times_become_clock_times );
	into.add ( "windows_input_method_composes_and_commits_through_imm", windows_input_method_composes_and_commits_through_imm );

	into.add ( "keys_map_scan_codes_both_ways", keys_map_scan_codes_both_ways );
	into.add ( "key_messages_become_key_events_with_repeats", key_messages_become_key_events_with_repeats );
	into.add ( "held_modifiers_ride_on_later_events", held_modifiers_ride_on_later_events );
	into.add ( "text_messages_join_surrogates_and_drop_controls", text_messages_join_surrogates_and_drop_controls );
	into.add ( "typed_characters_carry_their_letters", typed_characters_carry_their_letters );
	into.add ( "clipboard_text_turns_line_ends_both_ways", clipboard_text_turns_line_ends_both_ways );
	into.add ( "mouse_messages_become_mouse_events", mouse_messages_become_mouse_events );
	into.add ( "a_finger_and_a_pen_touch_and_lead_the_mouse", a_finger_and_a_pen_touch_and_lead_the_mouse );
	into.add ( "losing_focus_releases_held_keys", losing_focus_releases_held_keys );
	into.add ( "cursors_are_made_from_pixels_and_chosen_per_window", cursors_are_made_from_pixels_and_chosen_per_window );

#if defined ( _WIN32 )

	into.add ( "windows_pointers_are_read_as_fingers_and_pens", windows_pointers_are_read_as_fingers_and_pens );

#endif

}