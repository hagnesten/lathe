#include "tests/keysyms_tests/keysyms_tests.h"
#include "os/window/keysyms/keysyms.h"

void tests::keysyms_pick_by_shift_lock_and_number_lock ( check& report ) {

	const uint32_t letter [ 7 ] = { 'a', 'A', 'a', 'A', 0, 0, 0 };
	const uint32_t digit [ 7 ] = { '1', '!', '1', '!', 0xB9u, 0xA1u, 0 };
	const uint32_t german_q [ 7 ] = { 'q', 'Q', 'q', 'Q', '@', 0, 0 };
	const uint32_t keypad_one [ 7 ] = { 0xFF9Cu, 0xFFB1u, 0xFF9Cu, 0xFFB1u, 0, 0, 0 };
	const uint32_t lone [ 1 ] = { 0xE9u };

	report.expect ( os::keysym_pick ( letter, 7, 0 ) == 'a' && os::keysym_pick ( letter, 7, KEYSYMS_SHIFT ) == 'A', "a letter is small, and capital with shift" );
	report.expect ( os::keysym_pick ( letter, 7, KEYSYMS_LOCK ) == 'A' && os::keysym_pick ( letter, 7, KEYSYMS_LOCK | KEYSYMS_SHIFT ) == 'A', "caps lock makes it capital, with or without shift" );
	report.expect ( os::keysym_pick ( digit, 7, KEYSYMS_LOCK ) == '1' && os::keysym_pick ( digit, 7, KEYSYMS_SHIFT ) == '!' && os::keysym_pick ( digit, 7, KEYSYMS_SHIFT | KEYSYMS_LOCK ) == '!', "caps lock leaves digits alone and shift gives the symbol" );
	report.expect ( os::keysym_pick ( keypad_one, 7, 0 ) == 0xFF9Cu && os::keysym_pick ( keypad_one, 7, KEYSYMS_NUM_LOCK ) == 0xFFB1u, "the number pad moves without number lock and types digits with it" );
	report.expect ( os::keysym_pick ( keypad_one, 7, KEYSYMS_NUM_LOCK | KEYSYMS_SHIFT ) == 0xFF9Cu, "and shift turns number lock around" );
	report.expect ( os::keysym_pick ( german_q, 7, KEYSYMS_LEVEL_THREE ) == '@' && os::keysym_pick ( digit, 7, KEYSYMS_LEVEL_THREE ) == 0xB9u && os::keysym_pick ( digit, 7, KEYSYMS_LEVEL_THREE | KEYSYMS_SHIFT ) == 0xA1u, "AltGr reaches the third and fourth symbols" );
	report.expect ( os::keysym_pick ( letter, 7, KEYSYMS_LEVEL_THREE ) == 'a', "and a key with nothing there types its usual symbol" );
	report.expect ( os::keysym_pick ( lone, 1, 0 ) == 0xE9u && os::keysym_pick ( lone, 1, KEYSYMS_SHIFT ) == 0xC9u && os::keysym_pick ( lone, 1, KEYSYMS_LOCK ) == 0xC9u, "a key with one small letter gets its capital from the letter" );
	report.expect ( os::keysym_pick ( nullptr, 7, 0 ) == 0 && os::keysym_pick ( letter, 0, 0 ) == 0, "no row picks nothing" );
	report.expect ( os::keysym_case ( 0xF7u, true ) == 0xF7u && os::keysym_case ( 0xD7u, false ) == 0xD7u && os::keysym_case ( 0xDFu, true ) == 0xDFu, "division, multiplication and sharp s have no other case" );

}

void tests::keysyms_turn_into_text ( check& report ) {

	const uint32_t letter [ 2 ] = { 'a', 'A' };
	const uint32_t keypad_one [ 2 ] = { 0xFF9Cu, 0xFFB1u };

	report.expect ( os::keysym_letter ( 'a' ) == 'a' && os::keysym_letter ( 0xE9u ) == 0xE9u && os::keysym_letter ( 0x20ACu ) == 0x20ACu, "Latin-1 symbols and the euro sign are their own code points" );
	report.expect ( os::keysym_letter ( 0x010003B1u ) == 0x3B1u && os::keysym_letter ( 0x0101F600u ) == 0x1F600u, "Unicode symbols carry their code point" );
	report.expect ( os::keysym_letter ( 0x0100D800u ) == 0 && os::keysym_letter ( 0x01110000u ) == 0, "but not halves of surrogate pairs or numbers past Unicode" );
	report.expect ( os::keysym_letter ( 0xFFABu ) == '+' && os::keysym_letter ( 0xFFB7u ) == '7' && os::keysym_letter ( 0xFF80u ) == ' ' && os::keysym_letter ( 0xFFBDu ) == '=' && os::keysym_letter ( 0xFFAEu ) == '.', "the number pad types its digits and signs" );
	report.expect ( os::keysym_letter ( 0xFF0Du ) == 0 && os::keysym_letter ( 0xFF1Bu ) == 0 && os::keysym_letter ( 0xFF8Du ) == 0 && os::keysym_letter ( 0xFFBEu ) == 0, "Enter, Escape and the function keys type nothing" );
	report.expect ( os::keysym_typed ( letter, 2, KEYSYMS_SHIFT ) == 'A' && os::keysym_typed ( keypad_one, 2, KEYSYMS_NUM_LOCK ) == '1', "a key types what it shows" );
	report.expect ( os::keysym_typed ( letter, 2, KEYSYMS_CONTROL ) == 0 && os::keysym_typed ( letter, 2, KEYSYMS_ALT | KEYSYMS_SHIFT ) == 0, "except while Ctrl or Alt is held, when it is a shortcut" );
	report.expect ( os::keysym_keypad ( 0xFF80u ) && os::keysym_keypad ( 0xFFBDu ) && !os::keysym_keypad ( 0xFFBEu ) && !os::keysym_keypad ( 0xFF7Fu ), "the number pad's range ends where the function keys begin" );

}

void tests::keysyms_tests ( suite& into ) {

	into.add ( "keysyms_pick_by_shift_lock_and_number_lock", keysyms_pick_by_shift_lock_and_number_lock );
	into.add ( "keysyms_turn_into_text", keysyms_turn_into_text );

}