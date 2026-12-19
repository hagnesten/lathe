#include "os/window/keys/keys.h"
#include "os/windows/window/window.h"
#include "stock/strings/utf/utf.h"

constinit const os::key_table os::keys_now = {

	{
		0x000,
		0x01E, 0x030, 0x02E, 0x020, 0x012, 0x021, 0x022, 0x023, 0x017, 0x024, 0x025, 0x026, 0x032, 0x031, 0x018, 0x019, 0x010, 0x013, 0x01F, 0x014, 0x016, 0x02F, 0x011, 0x02D, 0x015, 0x02C,
		0x00B, 0x002, 0x003, 0x004, 0x005, 0x006, 0x007, 0x008, 0x009, 0x00A,
		0x01C, 0x001, 0x00E, 0x00F, 0x039, 0x00C, 0x00D, 0x01A, 0x01B, 0x02B, 0x027, 0x028, 0x029, 0x033, 0x034, 0x035, 0x03A,
		0x03B, 0x03C, 0x03D, 0x03E, 0x03F, 0x040, 0x041, 0x042, 0x043, 0x044, 0x057, 0x058,
		0x064, 0x065, 0x066, 0x067, 0x068, 0x069, 0x06A, 0x06B, 0x06C, 0x06D, 0x06E, 0x076,
		0x137, 0x046, 0x045, 0x152, 0x147, 0x149, 0x153, 0x14F, 0x151, 0x14D, 0x14B, 0x150, 0x148,
		0x145, 0x135, 0x037, 0x04A, 0x04E, 0x11C, 0x04F, 0x050, 0x051, 0x04B, 0x04C, 0x04D, 0x047, 0x048, 0x049, 0x052, 0x053, 0x059, 0x07E,
		0x056, 0x073, 0x07D, 0x070, 0x079, 0x07B, 0x072, 0x071,
		0x15D, 0x01D, 0x02A, 0x038, 0x15B, 0x11D, 0x036, 0x138, 0x15C,
		0x119, 0x110, 0x124, 0x122, 0x120, 0x12E, 0x130, 0x16A, 0x169, 0x167, 0x168, 0x165, 0x166, 0x132, 0x16C, 0x16D, 0x121, 0x16B, 0x15E, 0x15F, 0x163
	},

	{
		"None",
		"A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M", "N", "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z",
		"0", "1", "2", "3", "4", "5", "6", "7", "8", "9",
		"Enter", "Escape", "Backspace", "Tab", "Space", "-", "=", "[", "]", "\\", ";", "'", "`", ",", ".", "/", "Caps Lock",
		"F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12",
		"F13", "F14", "F15", "F16", "F17", "F18", "F19", "F20", "F21", "F22", "F23", "F24",
		"Print Screen", "Scroll Lock", "Pause", "Insert", "Home", "Page Up", "Delete", "End", "Page Down", "Right", "Left", "Down", "Up",
		"Num Lock", "Numpad /", "Numpad *", "Numpad -", "Numpad +", "Numpad Enter", "Numpad 1", "Numpad 2", "Numpad 3", "Numpad 4", "Numpad 5", "Numpad 6", "Numpad 7", "Numpad 8", "Numpad 9", "Numpad 0", "Numpad .", "Numpad =", "Numpad ,",
		"Intl \\", "Ro", "Yen", "Kana", "Convert", "Non-convert", "Lang 1", "Lang 2",
		"Menu", "Left Control", "Left Shift", "Left Alt", "Left Meta", "Right Control", "Right Shift", "Right Alt", "Right Meta",
		"Next Track", "Previous Track", "Stop Media", "Play/Pause", "Mute", "Volume Down", "Volume Up", "Browser Back", "Browser Forward", "Browser Refresh", "Browser Stop", "Browser Search", "Browser Favorites", "Browser Home", "Mail", "Media Select", "Calculator", "Computer", "Power", "Sleep", "Wake"
	}

};

os::key os::key_from_code ( uint32_t code ) {

	if ( code == 0x146u )
		code = 0x045u;
	else if ( code == 0x054u )
		code = 0x137u;
	else if ( code == 0x136u )
		code = 0x036u;

	if ( code == 0 )
		return key::NONE;

	for ( int32_t i = 1; i < static_cast < int32_t > ( key::COUNT ); i++ )
		if ( keys_now.codes [ i ] == code )
			return static_cast < key > ( i );

	return key::NONE;

}

os::key os::key_from_evdev ( uint32_t code ) {

	const uint16_t pairs [ ] = {
		69, 0x145, 89, 0x073, 92, 0x079, 93, 0x070, 94, 0x07B, 96, 0x11C, 97, 0x11D, 98, 0x135, 99, 0x137, 100, 0x138,
		102, 0x147, 103, 0x148, 104, 0x149, 105, 0x14B, 106, 0x14D, 107, 0x14F, 108, 0x150, 109, 0x151, 110, 0x152, 111, 0x153,
		113, 0x120, 114, 0x12E, 115, 0x130, 116, 0x15E, 117, 0x059, 119, 0x045, 121, 0x07E, 122, 0x072, 123, 0x071, 124, 0x07D,
		125, 0x15B, 126, 0x15C, 127, 0x15D, 128, 0x168, 140, 0x121, 142, 0x15F, 143, 0x163, 155, 0x16C, 156, 0x166, 157, 0x16B,
		158, 0x16A, 159, 0x169, 163, 0x119, 164, 0x122, 165, 0x110, 166, 0x124, 172, 0x132, 173, 0x167, 183, 0x064, 184, 0x065,
		185, 0x066, 186, 0x067, 187, 0x068, 188, 0x069, 189, 0x06A, 190, 0x06B, 191, 0x06C, 192, 0x06D, 193, 0x06E, 194, 0x076,
		217, 0x165, 226, 0x16D
	};

	for ( int32_t i = 0; i < static_cast < int32_t > ( sizeof ( pairs ) / sizeof ( pairs [ 0 ] ) ); i += 2 )
		if ( pairs [ i ] == code )
			return key_from_code ( pairs [ i + 1 ] );

	return code >= 1 && code <= 88 ? key_from_code ( code ) : key::NONE;

}

uint32_t os::key_to_evdev ( key of ) {

	if ( of <= key::NONE || of >= key::COUNT )
		return 0;

	for ( uint32_t code = 1; code < KEYS_EVDEV_MOST; code++ )
		if ( key_from_evdev ( code ) == of )
			return code;

	return 0;

}

uint32_t os::key_code ( key of ) {

	if ( of <= key::NONE || of >= key::COUNT )
		return 0;

	return keys_now.codes [ static_cast < int32_t > ( of ) ];

}

const char* os::key_name ( key of ) {

	if ( of <= key::NONE || of >= key::COUNT )
		return keys_now.names [ 0 ];

	const char* name = keys_now.names [ static_cast < int32_t > ( of ) ];

	return name ? name : keys_now.names [ 0 ];

}

#if defined ( _WIN32 )

stock::text os::key_label ( key of ) {

	uint32_t code = key_code ( of );
	bool pad = of >= key::NUM_LOCK && of <= key::NUMPAD_COMMA;

	if ( code == 0 || pad )
		return stock::text ( key_name ( of ) );

	void* layout = GetKeyboardLayout ( 0 );
	uint32_t scan = ( code & 0xFFu ) | ( ( code & KEYS_EXTENDED ) ? 0xE000u : 0u );
	uint32_t virtual_key = MapVirtualKeyExW ( scan, WIN32_MAPVK_VSC_TO_VK_EX, layout );
	uint32_t letter = virtual_key ? MapVirtualKeyExW ( virtual_key, WIN32_MAPVK_VK_TO_CHAR, layout ) & 0x7FFFFFFFu : 0u;

	if ( letter <= 0x20u || letter == 0x7Fu || ( letter >= 0xD800u && letter <= 0xDFFFu ) )
		return stock::text ( key_name ( of ) );

	char bytes [ 4 ];

	return stock::text ( bytes, stock::utf8_write ( letter, bytes ) );

}

#elif defined ( __linux__ )

stock::text os::key_label ( key of ) {

	return stock::text ( key_name ( of ) );

}

#endif