#pragma once

#include "stock/essentials/integers/integers.h"

#define KEYSYMS_SHIFT 0x1u
#define KEYSYMS_LOCK 0x2u
#define KEYSYMS_CONTROL 0x4u
#define KEYSYMS_ALT 0x8u
#define KEYSYMS_NUM_LOCK 0x10u
#define KEYSYMS_LEVEL_THREE 0x80u
#define KEYSYMS_UNICODE 0x01000000u
#define KEYSYMS_KEYPAD_FIRST 0xFF80u
#define KEYSYMS_KEYPAD_LAST 0xFFBDu

namespace os {

	bool keysym_keypad ( uint32_t keysym );

	bool keysym_lower ( uint32_t keysym );

	bool keysym_upper ( uint32_t keysym );

	uint32_t keysym_case ( uint32_t keysym, bool upper );

	uint32_t keysym_pick ( const uint32_t* row, int32_t per, uint32_t state );

	uint32_t keysym_letter ( uint32_t keysym );

	uint32_t keysym_typed ( const uint32_t* row, int32_t per, uint32_t state );

}