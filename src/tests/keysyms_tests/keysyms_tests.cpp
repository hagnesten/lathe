#include "tests/keysyms_tests/keysyms_tests.h"
#include "os/window/keysyms/keysyms.h"
#include "os/window/keymaps/keymaps.h"
#include "stock/strings/text/text.h"

constinit const char* const tests::keysyms_sample_keymap =
	"xkb_keymap {\n"
	"xkb_keycodes \"(unnamed)\" {\n"
	"\tminimum = 8;\n"
	"\tmaximum = 255;\n"
	"\t<ESC>                = 9;\n"
	"\t<AE01>               = 10;\n"
	"\t<AE02>               = 11;\n"
	"\t<AD01>               = 24;\n"
	"\t<AD03>               = 26;\n"
	"\t<AC01>               = 38;\n"
	"\t<AC10>               = 47;\n"
	"\t<TLDE>               = 49;\n"
	"\t<LFSH>               = 50;\n"
	"\t<BKSL>               = 51;\n"
	"\t<SPCE>               = 65;\n"
	"\t<KP7>                = 79;\n"
	"\t<RALT>               = 108;\n"
	"\t<I252>               = 252;\n"
	"\talias <AC12>         = <BKSL>;\n"
	"\tindicator 1 = \"Caps Lock\";\n"
	"};\n"
	"xkb_types \"(unnamed)\" {\n"
	"\tvirtual_modifiers NumLock,Alt,LevelThree;\n"
	"\ttype \"TWO_LEVEL\" {\n"
	"\t\tmodifiers= Shift;\n"
	"\t\tmap[Shift]= 2;\n"
	"\t\tlevel_name[1]= \"Base\";\n"
	"\t\tlevel_name[2]= \"Shift\";\n"
	"\t};\n"
	"};\n"
	"xkb_compatibility \"(unnamed)\" {\n"
	"\tinterpret Shift_L+AnyOf(all) {\n"
	"\t\taction= SetMods(modifiers=Shift,clearLocks);\n"
	"\t};\n"
	"};\n"
	"xkb_symbols \"(unnamed)\" {\n"
	"\tname[Group1]=\"German\";\n"
	"\t// the number row\n"
	"\tkey <ESC>                {\t[          Escape ] };\n"
	"\tkey <AE01>               {\t[               1,          exclam,     onesuperior,      exclamdown ] };\n"
	"\tkey <AE02>               {\tsymbols[Group1]= [ 2, quotedbl, twosuperior, oneeighth ] };\n"
	"\tkey <AD01>               {\ttype= \"FOUR_LEVEL_SEMIALPHABETIC\", [ q, Q, at, Greek_OMEGA ] };\n"
	"\tkey <AD03>               {\t[ e, E, EuroSign, U20AC ], [ Cyrillic_u, Cyrillic_U ] };\n"
	"\tkey <AC01>               {\ttype[group1]= \"ALPHABETIC\", actions[Group1]= [ NoAction(), NoAction() ], symbols[Group1]= [ a, A ] };\n"
	"\t/* home row */ key <AC10> {\t[ odiaeresis, Odiaeresis, dead_doubleacute ] };\n"
	"\tkey <TLDE>               {\t[ dead_circumflex, degree ] };\n"
	"\tkey <LFSH>               {\t[ Shift_L ] };\n"
	"\tkey <AC12>               {\t[ numbersign, apostrophe ] };\n"
	"\tkey <SPCE>               {\t[ space ] };\n"
	"\tkey <KP7>                {\ttype= \"KEYPAD\", symbols[Group1]= [ KP_Home, KP_7 ] };\n"
	"\tkey <RALT>               {\ttype= \"ONE_LEVEL\", symbols[Group1]= [ ISO_Level3_Shift ] };\n"
	"\tkey <I252>               {\t[ { U1F600, U1F601 }, 0x100263A ] };\n"
	"\tkey <NONE>               {\t[ x ] };\n"
	"\tmodifier_map Shift { <LFSH> };\n"
	"\tmodifier_map Mod5 { <RALT> };\n"
	"};\n"
	"};\n";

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

void tests::keysym_names_cover_latin_one_unicode_and_numbers ( check& report ) {

	auto named = [ ] ( const char* name ) -> uint32_t {

		return os::keysym_named ( name, stock::length ( name ) );

	};

	report.expect ( named ( "a" ) == 'a' && named ( "Z" ) == 'Z' && named ( "7" ) == '7' && named ( "space" ) == ' ' && named ( "exclam" ) == '!' && named ( "asciitilde" ) == '~', "plain letters and ASCII signs by name" );
	report.expect ( named ( "adiaeresis" ) == 0xE4u && named ( "Adiaeresis" ) == 0xC4u && named ( "ssharp" ) == 0xDFu && named ( "ydiaeresis" ) == 0xFFu && named ( "THORN" ) == 0xDEu && named ( "thorn" ) == 0xFEu, "Latin-1 letters by name, small and capital" );
	report.expect ( named ( "guillemotleft" ) == 0xABu && named ( "guillemetleft" ) == 0xABu && named ( "EuroSign" ) == 0x20ACu, "both spellings of the quotes, and the euro sign" );
	report.expect ( named ( "U20AC" ) == 0x010020ACu && named ( "U00E9" ) == 0xE9u && named ( "U1F600" ) == 0x0101F600u && named ( "U110000" ) == 0, "Unicode names, folding Latin-1 into its own symbols" );
	report.expect ( named ( "0x41" ) == 0x41u && named ( "0x100263a" ) == 0x0100263Au, "hexadecimal symbols" );
	report.expect ( named ( "KP_7" ) == 0xFFB7u && named ( "BackSpace" ) == 0xFF08u && named ( "F1" ) == 0xFFBEu && named ( "F35" ) == 0xFFE0u && named ( "F36" ) == 0, "keys that type nothing have their symbols too" );
	report.expect ( named ( "nonsense" ) == 0 && named ( "Uxyz1" ) == 0 && os::keysym_named ( nullptr, 3 ) == 0 && os::keysym_named ( "a", 0 ) == 0 && named ( "ADIAERESIS" ) == 0, "unknown names, and names in the wrong case, are no symbol" );

}

void tests::keymap_text_gives_each_key_its_symbols ( check& report ) {

	os::keymap map;

	if ( !report.expect ( os::keymap_read ( keysyms_sample_keymap, stock::length ( keysyms_sample_keymap ), map ), "a keymap in XKB text is read" ) )
		return;

	report.expect ( map.least == 9 && map.most == 252, "it spans the codes that have symbols" );
	report.expect ( os::keymap_typed ( map, 24, 0 ) == 'q' && os::keymap_typed ( map, 24, KEYSYMS_SHIFT ) == 'Q' && os::keymap_typed ( map, 24, KEYSYMS_LOCK ) == 'Q', "a letter key types small and capital" );
	report.expect ( os::keymap_typed ( map, 24, KEYSYMS_LEVEL_THREE ) == '@' && os::keymap_typed ( map, 26, KEYSYMS_LEVEL_THREE ) == 0x20ACu && os::keymap_typed ( map, 26, KEYSYMS_LEVEL_THREE | KEYSYMS_SHIFT ) == 0x20ACu, "AltGr reaches the third and fourth symbols, by name or by code point" );
	report.expect ( os::keymap_typed ( map, 26, 0 ) == 'e' && os::keymap_typed ( map, 26, KEYSYMS_CONTROL ) == 0, "only the first group counts, and Ctrl types nothing" );
	report.expect ( os::keymap_typed ( map, 10, 0 ) == '1' && os::keymap_typed ( map, 10, KEYSYMS_SHIFT ) == '!' && os::keymap_typed ( map, 10, KEYSYMS_LEVEL_THREE ) == 0xB9u && os::keymap_typed ( map, 10, KEYSYMS_LEVEL_THREE | KEYSYMS_SHIFT ) == 0xA1u, "a digit key with four levels" );
	report.expect ( os::keymap_typed ( map, 11, KEYSYMS_SHIFT ) == '"' && os::keymap_typed ( map, 38, 0 ) == 'a' && os::keymap_typed ( map, 38, KEYSYMS_SHIFT ) == 'A', "symbols given for a group by name, after actions that are skipped" );
	report.expect ( os::keymap_typed ( map, 47, 0 ) == 0xF6u && os::keymap_typed ( map, 47, KEYSYMS_SHIFT ) == 0xD6u, "a key after a comment" );
	report.expect ( os::keymap_typed ( map, 49, 0 ) == 0 && os::keymap_typed ( map, 49, KEYSYMS_SHIFT ) == 0xB0u, "a dead key types nothing by itself" );
	report.expect ( os::keymap_typed ( map, 51, 0 ) == '#' && os::keymap_typed ( map, 51, KEYSYMS_SHIFT ) == '\'', "a key named by its alias" );
	report.expect ( os::keymap_typed ( map, 79, 0 ) == 0 && os::keymap_typed ( map, 79, KEYSYMS_NUM_LOCK ) == '7', "the number pad follows number lock" );
	report.expect ( os::keymap_typed ( map, 65, 0 ) == ' ' && os::keymap_typed ( map, 252, 0 ) == 0x1F600u, "space, and the first of several symbols on one level" );
	report.expect ( os::keymap_typed ( map, 9, 0 ) == 0 && os::keymap_typed ( map, 50, 0 ) == 0 && os::keymap_typed ( map, 108, 0 ) == 0, "Escape, Shift and AltGr type nothing" );
	report.expect ( os::keymap_typed ( map, 8, 0 ) == 0 && os::keymap_typed ( map, 253, 0 ) == 0 && os::keymap_typed ( map, 100, 0 ) == 0 && os::keymap_row ( map, 100 ) != nullptr, "codes outside the map, or with no symbols, type nothing" );

}

void tests::keymap_text_cut_or_broken_never_misreads ( check& report ) {

	int32_t size = stock::length ( keysyms_sample_keymap );
	int32_t wrong = 0;
	uint32_t seed = 4242;

	for ( int32_t cut = 0; cut <= size; cut++ ) {

		os::keymap map;

		os::keymap_read ( keysyms_sample_keymap, cut, map );

		uint32_t typed = os::keymap_typed ( map, 24, 0 );

		wrong += typed != 0 && typed != 'q' ? 1 : 0;

	}

	report.same ( wrong, 0, "a keymap cut anywhere reads without a fault and never gives a key another's symbol" );

	stock::list < char > broken;

	for ( int32_t round = 0; round < 400; round++ ) {

		os::keymap map;

		broken.clear ( );
		broken.add ( keysyms_sample_keymap, size );

		for ( int32_t i = 0; i < 1 + round % 6; i++ ) {

			seed = seed * 1103515245u + 12345u;
			broken [ static_cast < int32_t > ( ( seed >> 8 ) % static_cast < uint32_t > ( size ) ) ] = static_cast < char > ( "{}[]<>\";,=/*x\n" [ ( seed >> 20 ) % 15u ] );

		}

		os::keymap_read ( broken.data ( ), broken.count ( ), map );
		os::keymap_typed ( map, 24, KEYSYMS_SHIFT );

	}

	os::keymap empty;

	report.expect ( !os::keymap_read ( nullptr, 10, empty ) && !os::keymap_read ( "", 0, empty ) && !os::keymap_read ( "xkb_keymap { };", 15, empty ), "nothing to read gives no keymap" );
	report.expect ( os::keymap_typed ( empty, 24, 0 ) == 0 && os::keymap_row ( empty, 24 ) == nullptr, "and an empty keymap types nothing" );

}

void tests::keysyms_tests ( suite& into ) {

	into.add ( "keysyms_pick_by_shift_lock_and_number_lock", keysyms_pick_by_shift_lock_and_number_lock );
	into.add ( "keysyms_turn_into_text", keysyms_turn_into_text );
	into.add ( "keysym_names_cover_latin_one_unicode_and_numbers", keysym_names_cover_latin_one_unicode_and_numbers );
	into.add ( "keymap_text_gives_each_key_its_symbols", keymap_text_gives_each_key_its_symbols );
	into.add ( "keymap_text_cut_or_broken_never_misreads", keymap_text_cut_or_broken_never_misreads );

}