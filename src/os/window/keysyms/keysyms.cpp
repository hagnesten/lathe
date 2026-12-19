#include "os/window/keysyms/keysyms.h"
#include "stock/strings/text/text.h"

constinit const os::keysym_name os::keysym_names [ KEYSYMS_NAMES ] = {
	{ "space", 0x20u }, { "exclam", 0x21u }, { "quotedbl", 0x22u }, { "numbersign", 0x23u }, { "dollar", 0x24u }, { "percent", 0x25u }, { "ampersand", 0x26u },
	{ "apostrophe", 0x27u }, { "quoteright", 0x27u }, { "parenleft", 0x28u }, { "parenright", 0x29u }, { "asterisk", 0x2Au }, { "plus", 0x2Bu }, { "comma", 0x2Cu },
	{ "minus", 0x2Du }, { "period", 0x2Eu }, { "slash", 0x2Fu }, { "colon", 0x3Au }, { "semicolon", 0x3Bu }, { "less", 0x3Cu }, { "equal", 0x3Du },
	{ "greater", 0x3Eu }, { "question", 0x3Fu }, { "at", 0x40u }, { "bracketleft", 0x5Bu }, { "backslash", 0x5Cu }, { "bracketright", 0x5Du }, { "asciicircum", 0x5Eu },
	{ "underscore", 0x5Fu }, { "grave", 0x60u }, { "quoteleft", 0x60u }, { "braceleft", 0x7Bu }, { "bar", 0x7Cu }, { "braceright", 0x7Du }, { "asciitilde", 0x7Eu },
	{ "nobreakspace", 0xA0u }, { "exclamdown", 0xA1u }, { "cent", 0xA2u }, { "sterling", 0xA3u }, { "currency", 0xA4u }, { "yen", 0xA5u }, { "brokenbar", 0xA6u },
	{ "section", 0xA7u }, { "diaeresis", 0xA8u }, { "copyright", 0xA9u }, { "ordfeminine", 0xAAu }, { "guillemotleft", 0xABu }, { "guillemetleft", 0xABu }, { "notsign", 0xACu },
	{ "hyphen", 0xADu }, { "registered", 0xAEu }, { "macron", 0xAFu }, { "degree", 0xB0u }, { "plusminus", 0xB1u }, { "twosuperior", 0xB2u }, { "threesuperior", 0xB3u },
	{ "acute", 0xB4u }, { "mu", 0xB5u }, { "paragraph", 0xB6u }, { "periodcentered", 0xB7u }, { "cedilla", 0xB8u }, { "onesuperior", 0xB9u }, { "masculine", 0xBAu },
	{ "ordmasculine", 0xBAu }, { "guillemotright", 0xBBu }, { "guillemetright", 0xBBu }, { "onequarter", 0xBCu }, { "onehalf", 0xBDu }, { "threequarters", 0xBEu }, { "questiondown", 0xBFu },
	{ "Agrave", 0xC0u }, { "Aacute", 0xC1u }, { "Acircumflex", 0xC2u }, { "Atilde", 0xC3u }, { "Adiaeresis", 0xC4u }, { "Aring", 0xC5u }, { "AE", 0xC6u },
	{ "Ccedilla", 0xC7u }, { "Egrave", 0xC8u }, { "Eacute", 0xC9u }, { "Ecircumflex", 0xCAu }, { "Ediaeresis", 0xCBu }, { "Igrave", 0xCCu }, { "Iacute", 0xCDu },
	{ "Icircumflex", 0xCEu }, { "Idiaeresis", 0xCFu }, { "ETH", 0xD0u }, { "Eth", 0xD0u }, { "Ntilde", 0xD1u }, { "Ograve", 0xD2u }, { "Oacute", 0xD3u },
	{ "Ocircumflex", 0xD4u }, { "Otilde", 0xD5u }, { "Odiaeresis", 0xD6u }, { "multiply", 0xD7u }, { "Oslash", 0xD8u }, { "Ooblique", 0xD8u }, { "Ugrave", 0xD9u },
	{ "Uacute", 0xDAu }, { "Ucircumflex", 0xDBu }, { "Udiaeresis", 0xDCu }, { "Yacute", 0xDDu }, { "THORN", 0xDEu }, { "Thorn", 0xDEu }, { "ssharp", 0xDFu },
	{ "agrave", 0xE0u }, { "aacute", 0xE1u }, { "acircumflex", 0xE2u }, { "atilde", 0xE3u }, { "adiaeresis", 0xE4u }, { "aring", 0xE5u }, { "ae", 0xE6u },
	{ "ccedilla", 0xE7u }, { "egrave", 0xE8u }, { "eacute", 0xE9u }, { "ecircumflex", 0xEAu }, { "ediaeresis", 0xEBu }, { "igrave", 0xECu }, { "iacute", 0xEDu },
	{ "icircumflex", 0xEEu }, { "idiaeresis", 0xEFu }, { "eth", 0xF0u }, { "ntilde", 0xF1u }, { "ograve", 0xF2u }, { "oacute", 0xF3u }, { "ocircumflex", 0xF4u },
	{ "otilde", 0xF5u }, { "odiaeresis", 0xF6u }, { "division", 0xF7u }, { "oslash", 0xF8u }, { "ooblique", 0xF8u }, { "ugrave", 0xF9u }, { "uacute", 0xFAu },
	{ "ucircumflex", 0xFBu }, { "udiaeresis", 0xFCu }, { "yacute", 0xFDu }, { "thorn", 0xFEu }, { "ydiaeresis", 0xFFu }, { "EuroSign", 0x20ACu },
	{ "KP_Space", 0xFF80u }, { "KP_Tab", 0xFF89u }, { "KP_Enter", 0xFF8Du }, { "KP_F1", 0xFF91u }, { "KP_F2", 0xFF92u }, { "KP_F3", 0xFF93u }, { "KP_F4", 0xFF94u },
	{ "KP_Home", 0xFF95u }, { "KP_Left", 0xFF96u }, { "KP_Up", 0xFF97u }, { "KP_Right", 0xFF98u }, { "KP_Down", 0xFF99u }, { "KP_Prior", 0xFF9Au }, { "KP_Page_Up", 0xFF9Au },
	{ "KP_Next", 0xFF9Bu }, { "KP_Page_Down", 0xFF9Bu }, { "KP_End", 0xFF9Cu }, { "KP_Begin", 0xFF9Du }, { "KP_Insert", 0xFF9Eu }, { "KP_Delete", 0xFF9Fu }, { "KP_Multiply", 0xFFAAu },
	{ "KP_Add", 0xFFABu }, { "KP_Separator", 0xFFACu }, { "KP_Subtract", 0xFFADu }, { "KP_Decimal", 0xFFAEu }, { "KP_Divide", 0xFFAFu }, { "KP_0", 0xFFB0u }, { "KP_1", 0xFFB1u },
	{ "KP_2", 0xFFB2u }, { "KP_3", 0xFFB3u }, { "KP_4", 0xFFB4u }, { "KP_5", 0xFFB5u }, { "KP_6", 0xFFB6u }, { "KP_7", 0xFFB7u }, { "KP_8", 0xFFB8u },
	{ "KP_9", 0xFFB9u }, { "KP_Equal", 0xFFBDu }, { "BackSpace", 0xFF08u }, { "Tab", 0xFF09u }, { "Linefeed", 0xFF0Au }, { "Clear", 0xFF0Bu }, { "Return", 0xFF0Du },
	{ "Pause", 0xFF13u }, { "Scroll_Lock", 0xFF14u }, { "Sys_Req", 0xFF15u }, { "Escape", 0xFF1Bu }, { "Multi_key", 0xFF20u }, { "Home", 0xFF50u }, { "Left", 0xFF51u },
	{ "Up", 0xFF52u }, { "Right", 0xFF53u }, { "Down", 0xFF54u }, { "Prior", 0xFF55u }, { "Page_Up", 0xFF55u }, { "Next", 0xFF56u }, { "Page_Down", 0xFF56u },
	{ "End", 0xFF57u }, { "Begin", 0xFF58u }, { "Select", 0xFF60u }, { "Print", 0xFF61u }, { "Execute", 0xFF62u }, { "Insert", 0xFF63u }, { "Undo", 0xFF65u },
	{ "Redo", 0xFF66u }, { "Menu", 0xFF67u }, { "Find", 0xFF68u }, { "Cancel", 0xFF69u }, { "Help", 0xFF6Au }, { "Break", 0xFF6Bu }, { "Mode_switch", 0xFF7Eu },
	{ "Num_Lock", 0xFF7Fu }, { "Shift_L", 0xFFE1u }, { "Shift_R", 0xFFE2u }, { "Control_L", 0xFFE3u }, { "Control_R", 0xFFE4u }, { "Caps_Lock", 0xFFE5u }, { "Shift_Lock", 0xFFE6u },
	{ "Meta_L", 0xFFE7u }, { "Meta_R", 0xFFE8u }, { "Alt_L", 0xFFE9u }, { "Alt_R", 0xFFEAu }, { "Super_L", 0xFFEBu }, { "Super_R", 0xFFECu }, { "Hyper_L", 0xFFEDu },
	{ "Hyper_R", 0xFFEEu }, { "Delete", 0xFFFFu }, { "ISO_Level3_Shift", 0xFE03u }, { "ISO_Level5_Shift", 0xFE11u }, { "ISO_Left_Tab", 0xFE20u }, { "ISO_Next_Group", 0xFE08u },
	{ "dead_grave", 0xFE50u }, { "dead_acute", 0xFE51u }, { "dead_circumflex", 0xFE52u }, { "dead_tilde", 0xFE53u }, { "dead_macron", 0xFE54u }, { "dead_breve", 0xFE55u },
	{ "dead_abovedot", 0xFE56u }, { "dead_diaeresis", 0xFE57u }, { "dead_abovering", 0xFE58u }, { "dead_doubleacute", 0xFE59u }, { "dead_caron", 0xFE5Au }, { "dead_cedilla", 0xFE5Bu },
	{ "dead_ogonek", 0xFE5Cu }, { "dead_perispomeni", 0xFE53u }, { "dead_iota", 0xFE5Du }, { "dead_voiced_sound", 0xFE5Eu }, { "dead_semivoiced_sound", 0xFE5Fu },
	{ "dead_belowdot", 0xFE60u }, { "dead_hook", 0xFE61u }, { "dead_horn", 0xFE62u }, { "dead_stroke", 0xFE63u }, { "dead_abovecomma", 0xFE64u }, { "dead_psili", 0xFE64u },
	{ "dead_abovereversedcomma", 0xFE65u }, { "dead_dasia", 0xFE65u }, { "dead_doublegrave", 0xFE66u }, { "dead_belowring", 0xFE67u }, { "dead_belowmacron", 0xFE68u },
	{ "dead_belowcircumflex", 0xFE69u }, { "dead_belowtilde", 0xFE6Au }, { "dead_belowbreve", 0xFE6Bu }, { "dead_belowdiaeresis", 0xFE6Cu }, { "dead_invertedbreve", 0xFE6Du },
	{ "dead_belowcomma", 0xFE6Eu }, { "dead_currency", 0xFE6Fu }, { "dead_a", 0xFE80u }, { "dead_A", 0xFE81u }, { "dead_e", 0xFE82u }, { "dead_E", 0xFE83u }, { "dead_i", 0xFE84u },
	{ "dead_I", 0xFE85u }, { "dead_o", 0xFE86u }, { "dead_O", 0xFE87u }, { "dead_u", 0xFE88u }, { "dead_U", 0xFE89u }, { "dead_small_schwa", 0xFE8Au }, { "dead_capital_schwa", 0xFE8Bu },
	{ "dead_greek", 0xFE8Cu }, { "dead_lowline", 0xFE90u }, { "dead_aboveverticalline", 0xFE91u }, { "dead_belowverticalline", 0xFE92u }, { "dead_longsolidusoverlay", 0xFE93u },
	{ "NoSymbol", 0u }, { "VoidSymbol", KEYSYMS_NONE_LEFT }
};

uint32_t os::keysym_named ( const char* name, int32_t size ) {

	uint32_t found = 0;

	if ( !name || size <= 0 )
		return 0;

	if ( size == 1 && static_cast < uint8_t > ( name [ 0 ] ) > 0x20u && static_cast < uint8_t > ( name [ 0 ] ) < 0x7Fu )
		return static_cast < uint8_t > ( name [ 0 ] );

	if ( size >= 5 && size <= 7 && name [ 0 ] == 'U' && keysym_hex ( name + 1, size - 1, found ) ) {

		if ( ( found >= 0x20u && found < 0x7Fu ) || ( found >= 0xA0u && found <= 0xFFu ) )
			return found;

		return found <= 0x10FFFFu ? KEYSYMS_UNICODE | found : 0;

	}

	if ( size > 2 && name [ 0 ] == '0' && ( name [ 1 ] == 'x' || name [ 1 ] == 'X' ) && keysym_hex ( name + 2, size - 2, found ) )
		return found;

	if ( size >= 2 && size <= 3 && name [ 0 ] == 'F' ) {

		uint32_t number = 0;

		for ( int32_t i = 1; i < size; i++ )
			number = name [ i ] >= '0' && name [ i ] <= '9' ? number * 10 + static_cast < uint32_t > ( name [ i ] - '0' ) : 100;

		if ( number >= 1 && number <= 35 )
			return 0xFFBDu + number;

	}

	for ( const keysym_name& one : keysym_names ) {

		if ( !one.name )
			continue;

		int32_t length = stock::length ( one.name );
		bool same = length == size;

		for ( int32_t i = 0; same && i < size; i++ )
			same = one.name [ i ] == name [ i ];

		if ( same )
			return one.value;

	}

	return 0;

}

bool os::keysym_hex ( const char* letters, int32_t size, uint32_t& out ) {

	out = 0;

	if ( size <= 0 || size > 8 )
		return false;

	for ( int32_t i = 0; i < size; i++ ) {

		char letter = letters [ i ];
		uint32_t digit = 0;

		if ( letter >= '0' && letter <= '9' )
			digit = static_cast < uint32_t > ( letter - '0' );
		else if ( letter >= 'a' && letter <= 'f' )
			digit = static_cast < uint32_t > ( letter - 'a' + 10 );
		else if ( letter >= 'A' && letter <= 'F' )
			digit = static_cast < uint32_t > ( letter - 'A' + 10 );
		else
			return false;

		out = ( out << 4 ) | digit;

	}

	return true;

}

bool os::keysym_keypad ( uint32_t keysym ) {

	return keysym >= KEYSYMS_KEYPAD_FIRST && keysym <= KEYSYMS_KEYPAD_LAST;

}

bool os::keysym_lower ( uint32_t keysym ) {

	return ( keysym >= 'a' && keysym <= 'z' ) || ( keysym >= 0xE0u && keysym <= 0xFEu && keysym != 0xF7u );

}

bool os::keysym_upper ( uint32_t keysym ) {

	return ( keysym >= 'A' && keysym <= 'Z' ) || ( keysym >= 0xC0u && keysym <= 0xDEu && keysym != 0xD7u );

}

uint32_t os::keysym_case ( uint32_t keysym, bool upper ) {

	if ( upper && keysym_lower ( keysym ) )
		return keysym - 0x20u;

	if ( !upper && keysym_upper ( keysym ) )
		return keysym + 0x20u;

	return keysym;

}

uint32_t os::keysym_pick ( const uint32_t* row, int32_t per, uint32_t state ) {

	if ( !row || per <= 0 )
		return 0;

	uint32_t first = row [ 0 ];
	uint32_t second = per > 1 ? row [ 1 ] : 0;

	if ( ( state & KEYSYMS_LEVEL_THREE ) != 0 && per > 4 && row [ 4 ] != 0 ) {

		first = row [ 4 ];
		second = per > 5 ? row [ 5 ] : 0;

	}

	if ( second == 0 ) {

		second = keysym_case ( first, true );
		first = keysym_case ( first, false );

	}

	bool shift = ( state & KEYSYMS_SHIFT ) != 0;
	bool lock = ( state & KEYSYMS_LOCK ) != 0;

	if ( ( state & KEYSYMS_NUM_LOCK ) != 0 && keysym_keypad ( second ) )
		return shift ? first : second;

	if ( !shift )
		return lock ? keysym_case ( first, true ) : first;

	return lock ? keysym_case ( second, true ) : second;

}

uint32_t os::keysym_letter ( uint32_t keysym ) {

	const char keypad [ 6 ] = { '*', '+', ',', '-', '.', '/' };

	if ( ( keysym >= 0x20u && keysym <= 0x7Eu ) || ( keysym >= 0xA0u && keysym <= 0xFFu ) || ( keysym >= 0x20A0u && keysym <= 0x20ACu ) )
		return keysym;

	if ( ( keysym & 0xFF000000u ) == KEYSYMS_UNICODE ) {

		uint32_t code = keysym & 0x00FFFFFFu;

		return code >= 0xA0u && code <= 0x10FFFFu && ( code < 0xD800u || code > 0xDFFFu ) ? code : 0;

	}

	if ( keysym == 0xFF80u )
		return ' ';

	if ( keysym >= 0xFFAAu && keysym <= 0xFFAFu )
		return static_cast < uint32_t > ( keypad [ keysym - 0xFFAAu ] );

	if ( keysym >= 0xFFB0u && keysym <= 0xFFB9u )
		return '0' + ( keysym - 0xFFB0u );

	if ( keysym == 0xFFBDu )
		return '=';

	return 0;

}

uint32_t os::keysym_typed ( const uint32_t* row, int32_t per, uint32_t state ) {

	if ( ( state & ( KEYSYMS_CONTROL | KEYSYMS_ALT ) ) != 0 )
		return 0;

	return keysym_letter ( keysym_pick ( row, per, state ) );

}