#pragma once

#include "basics.h"

namespace lathe {

	enum class ui_kind : int32_t {

		END,
		PANEL,
		ROW,
		COLUMN,
		GRID,
		SCROLLER,
		SPACE,
		LABEL,
		BUTTON,
		CHECK,
		SLIDER,
		FIELD,
		PICTURE,
		PROGRESS,
		SCREEN,
		CONTROL,
		CONTROLS,
		THUMB_STICK,
		THUMB_BUTTON,
		LIST,
		TIP,
		DRAG,
		DROP,
		DRAGGED,
		MARKER,
		PROMPT,
		RICH,
		FLOW,
		MENU

	};

	enum class ui_verb : int32_t {

		PUSH,
		POP,
		TOP,
		BACK,
		DEPTH,
		RESET

	};

	enum class ui_property : int32_t {

		SIZE,
		GROW,
		ALIGN,
		GAP,
		PADDING,
		ANCHOR,
		STRETCH,
		BLEED,
		ENABLED,
		TEXT_SIZE,
		COLOR_VISION,
		CAPTIONS

	};

	enum class ui_vision : int32_t {

		FULL,
		RED_WEAK,
		GREEN_WEAK,
		BLUE_WEAK

	};

	enum class ui_anchor : int32_t {

		TOP_LEFT,
		TOP,
		TOP_RIGHT,
		LEFT,
		CENTER,
		RIGHT,
		BOTTOM_LEFT,
		BOTTOM,
		BOTTOM_RIGHT

	};

	enum class ui_captions : int32_t {

		OFF,
		SPEECH,
		ALL

	};

	enum class ui_align : int32_t {

		START,
		CENTER,
		END,
		STRETCH

	};

	struct ui_item {

		ui_kind kind = ui_kind::LABEL;
		int32_t index = 0;
		const char* key = nullptr;
		const char* words = nullptr;
		float value = 0.0f;
		float least = 0.0f;
		float most = 1.0f;
		float width = 0.0f;
		float height = 0.0f;
		char* edit = nullptr;
		int32_t edit_size = 0;

	};

	struct ui_argument {

		double number = 0.0;
		const char* words = nullptr;
		bool whole = false;

		ui_argument ( ) = default;

		ui_argument ( int32_t value ) : number ( static_cast < double > ( value ) ), whole ( true ) {

		}

		ui_argument ( uint32_t value ) : number ( static_cast < double > ( value ) ), whole ( true ) {

		}

		ui_argument ( int64_t value ) : number ( static_cast < double > ( value ) ), whole ( true ) {

		}

		ui_argument ( float value ) : number ( static_cast < double > ( value ) ) {

		}

		ui_argument ( double value ) : number ( value ) {

		}

		ui_argument ( const char* value ) : words ( value ) {

		}

	};

	enum class ui_device : int32_t {

		KEYS,
		PAD,
		TOUCH

	};

	struct ui_spot_ask {

		entity of;
		entity camera;
		vector3d place;

	};

	struct ui_spot {

		vector2 at;
		float distance = 0.0f;
		bool seen = false;
		bool spare [ 3 ] = { };

	};

	struct ui_page_ask {

		const char* file = nullptr;
		const char* given = nullptr;
		entity about;
		int32_t index = 0;
		int32_t spare = 0;

	};

	struct ui_page_told {

		const char* clicked = "";
		int32_t index = 0;
		int32_t spare = 0;

	};

	struct interface_panel {

		vector2 size = { 1.6f, 0.9f };
		uint32_t across = 960;
		uint32_t down = 540;
		float curve = 0.0f;
		float reach = 4.0f;
		bool clicks = true;
		bool lit = false;
		bool spare [ 6 ] = { };

	};

	struct interface_page {

		text file;
		entity about;
		int32_t order = 0;
		bool on = true;
		bool spare [ 3 ] = { };

	};

	struct ui_result {

		bool clicked = false;
		bool changed = false;
		bool hovered = false;
		bool pressed = false;
		bool focused = false;
		float value = 0.0f;
		int32_t first = 0;
		int32_t last = 0;
		const char* link = nullptr;

	};

}