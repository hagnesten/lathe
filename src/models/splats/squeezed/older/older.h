#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "models/splats/squeezed/coding/coding.h"

#define OLDER_POINT 20
#define OLDER_TIME 8
#define OLDER_COLOR 6
#define OLDER_WAVE 29
#define OLDER_RUNS 4
#define OLDER_MULTIPLE 500
#define OLDER_MULTIPLE_LEAST -10
#define OLDER_SAME 511
#define OLDER_WHOLE 512
#define OLDER_MULTIPLES 516

namespace models {

	extern const uint8_t older_returns [ 8 ] [ 8 ];

	struct older_point {

		uint8_t last [ OLDER_POINT ] = { };
		int32_t place [ 3 ] = { };
		int32_t bright [ 16 ] = { };
		int32_t heights [ 8 ] = { };
		squeezed_recent across [ 16 ];
		squeezed_recent along [ 16 ];
		squeezed_model changes;
		squeezed_model angles [ 2 ];
		squeezed_model returns [ 256 ];
		squeezed_model kinds [ 256 ];
		squeezed_model user [ 256 ];
		squeezed_number brightness;
		squeezed_number source;
		squeezed_number x;
		squeezed_number y;
		squeezed_number z;

		void start ( const uint8_t* first );

		void next ( squeezed_stream& from );

	};

	struct older_time {

		uint64_t times [ OLDER_RUNS ] = { };
		int32_t steps [ OLDER_RUNS ] = { };
		int32_t odd [ OLDER_RUNS ] = { };
		int32_t now = 0;
		int32_t newest = 0;
		squeezed_model multiples;
		squeezed_model starts;
		squeezed_number number;

		void start ( const uint8_t* first );

		void whole ( squeezed_stream& from );

		void next ( squeezed_stream& from );

		void step ( squeezed_stream& from, int32_t multiple );

	};

	struct older_color {

		uint16_t last [ 3 ] = { };
		squeezed_model used;
		squeezed_model bytes [ 6 ];

		void start ( const uint8_t* first );

		void next ( squeezed_stream& from, uint16_t* color );

	};

	struct older_wave {

		uint32_t size = 0;
		int32_t step = 0;
		int32_t way = 0;
		int32_t numbers [ 4 ] = { };
		squeezed_model index;
		squeezed_model ways [ 4 ];
		squeezed_number offset;
		squeezed_number length;
		squeezed_number back;
		squeezed_number places;

		void start ( const uint8_t* first );

		void next ( squeezed_stream& from );

	};

	uint8_t older_byte ( int32_t value );

}