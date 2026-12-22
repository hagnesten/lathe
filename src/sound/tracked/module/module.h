#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define TRACKED_CHANNELS_MOST 64
#define TRACKED_NOTES 120
#define TRACKED_MIDDLE 60
#define TRACKED_RATE 8363.0
#define TRACKED_NOTE_CUT 254
#define TRACKED_NOTE_LIFT 255
#define TRACKED_NOTE_FADE 253
#define TRACKED_VOLUME_NONE 255
#define TRACKED_ORDER_SKIP 254
#define TRACKED_ORDER_END 255
#define TRACKED_ORDERS_MOST 256
#define TRACKED_ROWS_MOST 256
#define TRACKED_SAMPLE_MOST 16777216
#define TRACKED_LEFT 64
#define TRACKED_RIGHT 192
#define TRACKED_WAVE_ROUND 0
#define TRACKED_WAVE_FALL 1
#define TRACKED_WAVE_SQUARE 2
#define TRACKED_WAVE_ANY 3
#define TRACKED_WAVE_RISE 4

namespace sound {

	enum class tracked_kind : int32_t {

		MOD,
		S3M,
		XM,
		IT

	};

	enum class tracked_act : uint8_t {

		NONE,
		ARPEGGIO,
		SLIDE_UP,
		SLIDE_DOWN,
		GLIDE,
		VIBRATO,
		FINE_VIBRATO,
		GLIDE_FADE,
		VIBRATO_FADE,
		TREMOLO,
		TREMOR,
		PLACE,
		PLACE_SLIDE,
		PLACE_SHAKE,
		OFFSET,
		OFFSET_HIGH,
		FADE,
		VOLUME,
		CHANNEL_VOLUME,
		CHANNEL_FADE,
		SONG_VOLUME,
		SONG_FADE,
		JUMP,
		BREAK,
		SPEED,
		TEMPO,
		LIFT,
		ENVELOPE,
		REPEAT,
		REPEAT_PLAIN,
		FINE_UP,
		FINE_DOWN,
		FINER_UP,
		FINER_DOWN,
		FINE_FADE_UP,
		FINE_FADE_DOWN,
		STEPPED,
		VIBRATO_SHAPE,
		TREMOLO_SHAPE,
		PLACE_SHAPE,
		ROUND,
		CUT,
		LATE,
		HOLD_ROWS,
		HOLD_TICKS,
		TUNE,
		PAST,
		CUTOFF,
		RESONANCE,
		COUNT

	};

	enum class tracked_after : uint8_t {

		CUT,
		GO_ON,
		LIFT,
		FADE

	};

	struct tracked_effect {

		tracked_act act = tracked_act::NONE;
		uint8_t value = 0;

	};

	struct tracked_cell {

		uint8_t note = 0;
		uint8_t instrument = 0;
		uint8_t volume = TRACKED_VOLUME_NONE;
		tracked_effect effects [ 2 ];

	};

	struct tracked_pattern {

		int32_t rows = 0;
		stock::list < tracked_cell > cells;

	};

	struct tracked_loop {

		int32_t start = 0;
		int32_t end = 0;
		bool on = false;
		bool both = false;

	};

	struct tracked_sample {

		stock::list < float > data;
		tracked_loop loop;
		tracked_loop held;
		double rate = TRACKED_RATE;
		int32_t volume = 64;
		int32_t level = 64;
		int32_t place = -1;
		int32_t shake_speed = 0;
		int32_t shake_depth = 0;
		int32_t shake_rise = 0;
		int32_t shake_shape = 0;

	};

	struct tracked_point {

		int32_t tick = 0;
		float value = 0.0f;

	};

	struct tracked_envelope {

		stock::list < tracked_point > points;
		bool on = false;
		bool loop = false;
		bool held = false;
		bool carry = false;
		bool filter = false;
		int32_t loop_first = 0;
		int32_t loop_last = 0;
		int32_t held_first = 0;
		int32_t held_last = 0;

	};

	struct tracked_instrument {

		int16_t samples [ TRACKED_NOTES ];
		uint8_t notes [ TRACKED_NOTES ];
		tracked_envelope volume;
		tracked_envelope place;
		tracked_envelope pitch;
		double fade = 0.0;
		int32_t level = 128;
		int32_t beside = -1;
		int32_t spread = 0;
		int32_t spread_from = TRACKED_MIDDLE;
		int32_t cutoff = -1;
		int32_t resonance = -1;
		int32_t again = 0;
		tracked_after again_after = tracked_after::CUT;
		tracked_after after = tracked_after::CUT;

		tracked_instrument ( );

		void whole ( int32_t sample );

	};

	struct tracked_song {

		tracked_kind kind = tracked_kind::MOD;
		stock::text name;
		stock::list < uint8_t > orders;
		stock::list < tracked_pattern > patterns;
		stock::list < tracked_instrument > instruments;
		stock::list < tracked_sample > samples;
		int32_t channels = 0;
		int32_t restart = 0;
		int32_t speed = 6;
		int32_t tempo = 125;
		int32_t volume = 128;
		float level = 0.5f;
		bool even = false;
		bool old_effects = false;
		bool linked = false;
		int32_t places [ TRACKED_CHANNELS_MOST ];
		int32_t volumes [ TRACKED_CHANNELS_MOST ];

		tracked_song ( );

	};

	struct tracked_bytes {

		const uint8_t* from = nullptr;
		int64_t size = 0;

		uint8_t byte ( int64_t at ) const;

		int32_t little ( int64_t at ) const;

		int32_t big ( int64_t at ) const;

		int64_t wide ( int64_t at ) const;

		bool says ( int64_t at, const char* words ) const;

		stock::text words ( int64_t at, int32_t most ) const;

	};

	bool tracked_known ( const stock::text& path );

	bool tracked_read ( const uint8_t* bytes, int64_t size, tracked_song& out, stock::text& why );

	bool tracked_check ( tracked_song& song, stock::text& why );

	int32_t tracked_tens ( int32_t value );

	tracked_effect tracked_split ( int32_t value );

}