#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define NOTES_CHANNELS 16
#define NOTES_DRUMS 9
#define NOTES_EVENTS_MOST 4000000
#define NOTES_TRACKS_MOST 1024
#define NOTES_BEAT_MICROSECONDS 500000
#define NOTES_LOOP_CONTROL 111

namespace sound {

	enum class note_act : uint8_t {

		OFF,
		ON,
		PRESS,
		CONTROL,
		PROGRAM,
		PRESSURE,
		BEND,
		TEMPO

	};

	struct note_event {

		int64_t tick = 0;
		double second = 0.0;
		note_act act = note_act::OFF;
		uint8_t channel = 0;
		uint8_t which = 0;
		int32_t value = 0;

	};

	struct note_song {

		stock::list < note_event > events;
		double seconds = 0.0;
		double loop_start = 0.0;
		double loop_end = 0.0;

	};

	struct note_track {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		int64_t tick = 0;
		int64_t loop_start = -1;
		int64_t loop_end = -1;
		uint8_t status = 0;

	};

	bool notes_known ( const stock::text& path );

	bool notes_read ( const uint8_t* bytes, int64_t size, note_song& out, stock::text& why );

	bool notes_track ( note_track& track, stock::list < note_event >& out );

	bool notes_message ( note_track& track, uint8_t status, stock::list < note_event >& out );

	bool notes_meta ( note_track& track, stock::list < note_event >& out, bool& ended );

	bool notes_number ( note_track& track, int64_t& out );

	void notes_time ( note_song& song, int32_t division, int64_t ticks, int64_t loop_start, int64_t loop_end );

}