#pragma once

#include "stock/essentials/integers/integers.h"
#include "models/splats/squeezed/coding/coding.h"
#include "models/splats/squeezed/older/older.h"

#define NEWER_POINT 30
#define NEWER_LAYERS 9
#define NEWER_CHANNELS 4

namespace models {

	extern const uint8_t newer_returns [ 16 ] [ 16 ];

	struct newer_channel {

		bool used = false;
		bool timed = false;
		int32_t place [ 3 ] = { };
		int32_t which = 0;
		int32_t count = 0;
		int32_t flags = 0;
		int32_t bright = 0;
		int32_t brights [ 8 ] = { };
		int32_t heights [ 8 ] = { };
		squeezed_recent across [ 12 ];
		squeezed_recent along [ 12 ];
		squeezed_model changes [ 8 ];
		squeezed_model hop;
		squeezed_model counts [ 16 ];
		squeezed_model returns [ 16 ];
		squeezed_model returns_same;
		squeezed_model flagged [ 64 ];
		squeezed_number brightness;
		squeezed_number x;
		squeezed_number y;
		squeezed_number z;

		void start ( const newer_channel& from );

	};

	struct newer_point {

		newer_channel channels [ NEWER_CHANNELS ];
		squeezed_stream layers [ NEWER_LAYERS ];
		int32_t now = 0;
		int32_t passed = 0;
		bool mended = false;

		void start ( const uint8_t* first );

		void next ( );

	};

	struct newer_color {

		older_color channels [ NEWER_CHANNELS ];
		bool used [ NEWER_CHANNELS ] = { };
		squeezed_stream layer;
		int32_t now = 0;
		int32_t shown = 0;
		bool mended = false;

		void start ( const uint8_t* first, int32_t channel );

		void next ( int32_t channel );

	};

}