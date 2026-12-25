#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define FLASHES_ACROSS 48
#define FLASHES_DOWN 27
#define FLASHES_FIELD_ACROSS 16
#define FLASHES_FIELD_DOWN 9
#define FLASHES_FIELD_SHARE 0.25f
#define FLASHES_CHANGES 7
#define FLASHES_SECONDS 1.0
#define FLASHES_LIGHT_STEP 0.1f
#define FLASHES_LIGHT_DARK 0.8f
#define FLASHES_RED_STEP 20.0f
#define FLASHES_RED_SCALE 320.0f
#define FLASHES_RED_SHARE 0.8f
#define FLASHES_KINDS 2
#define FLASHES_FOUND_MOST 256

namespace image {

	enum class flash_kind : int32_t {

		LIGHT,
		RED

	};

	struct flash_track {

		float low = 0.0f;
		float high = 0.0f;
		int32_t way = 0;
		int32_t changes = 0;
		double times [ FLASHES_CHANGES ] = { };

	};

	struct flash_found {

		flash_kind kind = flash_kind::LIGHT;
		double from = 0.0;
		double to = 0.0;
		float share = 0.0f;
		int32_t column = 0;
		int32_t row = 0;

	};

	struct flash_watch {

		stock::list < flash_track > tracks;
		stock::list < flash_found > found;
		int32_t frames = 0;
		int32_t open [ FLASHES_KINDS ] = { -1, -1 };

	};

	bool flashes_add ( flash_watch& watch, const uint8_t* rgba, int32_t width, int32_t height, double time );

	void flashes_cell ( const uint8_t* rgba, int32_t width, int32_t height, int32_t column, int32_t row, float& light, float& red );

	void flashes_follow ( flash_track& track, float value, float step, float dark, double time );

	bool flashes_over ( const flash_track& track, double time );

	void flashes_judge ( flash_watch& watch, flash_kind kind, double time );

}