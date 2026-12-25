#pragma once

typedef __INT8_TYPE__ int8_t;
typedef __INT16_TYPE__ int16_t;
typedef __INT32_TYPE__ int32_t;
typedef long long int64_t;
typedef __UINT8_TYPE__ uint8_t;
typedef __UINT16_TYPE__ uint16_t;
typedef __UINT32_TYPE__ uint32_t;
typedef unsigned long long uint64_t;
typedef __SIZE_TYPE__ size_t;

#define LATHE_SDK_VERSION 172u
#define LATHE_QUERY_TERMS 16
#define LATHE_INPUT_EVENTS 32
#define LATHE_INPUT_AXES 4
#define LATHE_INPUT_NO_ACTION 32u
#define LATHE_INPUT_MARKS 24
#define LATHE_LOCAL_PLAYERS 4
#define LATHE_FINGERS 10
#define LATHE_ONLINE_PORT 27015
#define LATHE_STRETCH_TURNING 0.004
#define LATHE_PI 3.14159265f
#define LATHE_OSC_ADDRESS_MOST 128
#define LATHE_OSC_VALUES_MOST 16
#define LATHE_OSC_WORDS_MOST 256
#define LATHE_WALKER_ORDERS 16
#define LATHE_OUTLINE_POINTS 32
#define LATHE_FOLLOW_TARGETS 4
#define LATHE_LAYERS_ALL 0xffffffffu
#define LATHE_IMPORT_WORD_MOST 260
#define LATHE_FOLLOW_ROOMS 4

#include "vectors.h"

namespace lathe {

	enum class field_kind : uint8_t {

		BOOLEAN,
		INT8,
		INT16,
		INT32,
		INT64,
		UINT8,
		UINT16,
		UINT32,
		UINT64,
		FLOAT32,
		FLOAT64,
		ENTITY,
		TEXT,
		BUFFER,
		ASSET,
		ENUM,
		RECORD,
		LABEL

	};

	enum class type_role : uint8_t {

		COMPONENT,
		TAG,
		RESOURCE,
		EVENT,
		VALUE,
		ROW

	};

	enum class type_clock : uint8_t {

		TICK,
		FRAME

	};

	enum class type_told : uint8_t {

		NOTHING,
		GAINED,
		LOST

	};

	enum class net_flow : uint8_t {

		NONE,
		TO_SERVER,
		TO_CLIENTS

	};

	enum class phase : uint8_t {

		INPUT,
		BEFORE_TICK,
		TICK,
		AFTER_TICK,
		FRAME,
		DRAW,
		BEFORE_SWAP,
		AFTER_SWAP

	};

	enum class access : uint8_t {

		READ,
		WRITE,
		WITH,
		WITHOUT,
		CHANGED

	};

	enum class shape_kind : int32_t {

		BOX,
		ELLIPSE

	};

	enum class shape_fill : int32_t {

		SOLID,
		LINEAR,
		RADIAL

	};

	enum class align : int32_t {

		LEFT,
		CENTER,
		RIGHT

	};

	struct entity {

		uint32_t index = 0;
		uint32_t generation = 0;

		bool valid ( ) const {

			return generation != 0;

		}

		bool operator == ( const entity& other ) const {

			return index == other.index && generation == other.generation;

		}

	};

	constexpr uint32_t event_key ( const char* name ) {

		uint32_t hash = 2166136261u;

		for ( int32_t i = 0; name && name [ i ]; i++ ) {

			hash ^= static_cast < uint8_t > ( name [ i ] );
			hash *= 16777619u;

		}

		return hash;

	}

	struct engine;

	struct random_stream;

}