#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

#define KEYS_EXTENDED 0x100u
#define KEYS_EVDEV_MOST 256u

namespace os {

	enum class key : int32_t {

		NONE,
		A,
		B,
		C,
		D,
		E,
		F,
		G,
		H,
		I,
		J,
		K,
		L,
		M,
		N,
		O,
		P,
		Q,
		R,
		S,
		T,
		U,
		V,
		W,
		X,
		Y,
		Z,
		DIGIT_0,
		DIGIT_1,
		DIGIT_2,
		DIGIT_3,
		DIGIT_4,
		DIGIT_5,
		DIGIT_6,
		DIGIT_7,
		DIGIT_8,
		DIGIT_9,
		ENTER,
		ESCAPE,
		BACKSPACE,
		TAB,
		SPACE,
		MINUS,
		EQUAL,
		BRACKET_LEFT,
		BRACKET_RIGHT,
		BACKSLASH,
		SEMICOLON,
		QUOTE,
		GRAVE,
		COMMA,
		PERIOD,
		SLASH,
		CAPS_LOCK,
		F1,
		F2,
		F3,
		F4,
		F5,
		F6,
		F7,
		F8,
		F9,
		F10,
		F11,
		F12,
		F13,
		F14,
		F15,
		F16,
		F17,
		F18,
		F19,
		F20,
		F21,
		F22,
		F23,
		F24,
		PRINT_SCREEN,
		SCROLL_LOCK,
		PAUSE,
		INSERT,
		HOME,
		PAGE_UP,
		DELETE,
		END,
		PAGE_DOWN,
		RIGHT,
		LEFT,
		DOWN,
		UP,
		NUM_LOCK,
		NUMPAD_DIVIDE,
		NUMPAD_MULTIPLY,
		NUMPAD_SUBTRACT,
		NUMPAD_ADD,
		NUMPAD_ENTER,
		NUMPAD_1,
		NUMPAD_2,
		NUMPAD_3,
		NUMPAD_4,
		NUMPAD_5,
		NUMPAD_6,
		NUMPAD_7,
		NUMPAD_8,
		NUMPAD_9,
		NUMPAD_0,
		NUMPAD_DECIMAL,
		NUMPAD_EQUAL,
		NUMPAD_COMMA,
		INTL_BACKSLASH,
		INTL_RO,
		INTL_YEN,
		KANA,
		CONVERT,
		NON_CONVERT,
		LANG_1,
		LANG_2,
		MENU,
		CONTROL_LEFT,
		SHIFT_LEFT,
		ALT_LEFT,
		META_LEFT,
		CONTROL_RIGHT,
		SHIFT_RIGHT,
		ALT_RIGHT,
		META_RIGHT,
		MEDIA_NEXT,
		MEDIA_PREVIOUS,
		MEDIA_STOP,
		MEDIA_PLAY,
		VOLUME_MUTE,
		VOLUME_DOWN,
		VOLUME_UP,
		BROWSER_BACK,
		BROWSER_FORWARD,
		BROWSER_REFRESH,
		BROWSER_STOP,
		BROWSER_SEARCH,
		BROWSER_FAVORITES,
		BROWSER_HOME,
		LAUNCH_MAIL,
		LAUNCH_MEDIA,
		LAUNCH_CALCULATOR,
		LAUNCH_COMPUTER,
		POWER,
		SLEEP,
		WAKE,
		COUNT

	};

	struct key_table {

		uint16_t codes [ static_cast < int32_t > ( key::COUNT ) ] = { };
		const char* names [ static_cast < int32_t > ( key::COUNT ) ] = { };

	};

	extern const key_table keys_now;

	key key_from_code ( uint32_t code );

	key key_from_evdev ( uint32_t code );

	uint32_t key_to_evdev ( key of );

	uint32_t key_code ( key of );

	const char* key_name ( key of );

	stock::text key_label ( key of );

}