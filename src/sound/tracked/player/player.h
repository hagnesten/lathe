#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/tracked/module/module.h"
#include "sound/tracked/voices/voices.h"

#define TRACKED_LANES 2
#define TRACKED_UNITS 64.0
#define TRACKED_PERIOD 1712.0
#define TRACKED_PERIOD_LEAST 16.0
#define TRACKED_PERIOD_MOST 65536.0
#define TRACKED_TURN_MOST 11520.0
#define TRACKED_CYCLE 256

namespace sound {

	struct tracked_wave {

		int32_t at = 0;
		int32_t shape = TRACKED_WAVE_ROUND;
		int32_t speed = 0;
		int32_t depth = 0;
		bool keeps = false;

	};

	struct tracked_channel {

		int32_t voice = -1;
		int32_t note = 0;
		int32_t instrument = 0;
		int32_t volume = 64;
		int32_t level = 64;
		int32_t place = 128;
		int32_t cutoff = TRACKED_CUTOFF_OPEN;
		int32_t resonance = 0;
		double goal = 0.0;
		double bend = 0.0;
		double wide = 0.0;
		double lean = 0.0;
		int32_t trembling = 0;
		int32_t offset_high = 0;
		int32_t tune = -1;
		int32_t loop_row = 0;
		int32_t loops = 0;
		int32_t repeats = 0;
		int32_t tremor = 0;
		bool quiet = false;
		bool stepped = false;
		tracked_wave shake;
		tracked_wave tremble;
		tracked_wave sway;
		uint8_t memory [ TRACKED_LANES ] [ static_cast < int32_t > ( tracked_act::COUNT ) ] = { };
		tracked_cell cell;

	};

	struct tracked_player {

		const tracked_song* song = nullptr;
		int32_t rate = 48000;
		int32_t order = 0;
		int32_t row = 0;
		int32_t tick = 0;
		int32_t ticks = 0;
		int32_t again = 0;
		int32_t next_order = 0;
		int32_t next_row = 0;
		int32_t speed = 6;
		int32_t tempo = 125;
		int32_t volume = 128;
		int64_t started = 0;
		double due = 0.0;
		int64_t frame = 0;
		int64_t until = 0;
		int64_t around = -1;
		bool begun = false;
		bool silent = false;
		tracked_channel channels [ TRACKED_CHANNELS_MOST ];
		tracked_voice voices [ TRACKED_VOICES ];
		stock::list < int64_t > seen;

	};

	void player_start ( tracked_player& player, const tracked_song& song, int32_t rate );

	void player_run ( tracked_player& player, float* left, float* right, int32_t frames );

	void player_rest ( tracked_player& player );

	int32_t player_spot ( const tracked_player& player );

	void player_settle ( tracked_player& player );

	void player_tick ( tracked_player& player );

	void player_row ( tracked_player& player );

	void player_ahead ( tracked_player& player );

	double player_turn ( const tracked_player& player, double note, double rate );

	double player_hertz ( const tracked_player& player, double turn );

	double player_moved ( const tracked_player& player, double turn, double units );

	double player_wave ( tracked_player& player, const tracked_wave& wave );

	bool player_letters ( const tracked_player& player );

	int32_t player_value ( tracked_player& player, tracked_channel& at, int32_t lane );

	void player_begin ( tracked_player& player, int32_t channel );

	void player_note ( tracked_player& player, int32_t channel, int32_t note, bool fresh );

	void player_behind ( tracked_player& player, int32_t channel, int32_t note );

	tracked_voice* player_voice ( tracked_player& player, int32_t channel );

	int32_t player_free ( tracked_player& player );

	void player_end ( tracked_voice& voice, tracked_after how );

	void player_silence ( tracked_voice& voice );

	void player_reset ( tracked_player& player, tracked_channel& at, tracked_voice& voice );

	void player_effect ( tracked_player& player, int32_t channel, int32_t lane, bool first );

	void player_slide ( tracked_player& player, tracked_channel& at, int32_t value, bool up, bool first );

	void player_glide ( tracked_player& player, tracked_channel& at, int32_t value );

	int32_t player_fade ( const tracked_player& player, int32_t value, bool first );

	void player_repeat ( tracked_player& player, int32_t channel, int32_t value, bool plain );

	void player_past ( tracked_player& player, int32_t channel, int32_t value );

	void player_waves ( tracked_player& player, tracked_channel& at, tracked_act act );

	void player_loop ( tracked_player& player, tracked_channel& at, int32_t value );

	void player_shape ( tracked_player& player, tracked_voice& voice );

}