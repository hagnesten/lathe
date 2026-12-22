#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "sound/sources/clip/clip.h"
#include "sound/mixing/voice/voice.h"
#include "sound/mixing/command_queue/command_queue.h"
#include "sound/mixing/fields/fields.h"
#include "sound/mixing/heads/heads.h"
#include "sound/mixing/stretches/stretches.h"
#include "sound/effects/limiter/limiter.h"
#include "sound/effects/unit/unit.h"
#include "sound/analysis/tap/tap.h"

#define MIXER_CHANNELS_MOST 12
#define MIXER_EARS 2
#define MIXER_BUSES_MOST 64
#define MIXER_SENDS_MOST 4
#define MIXER_INSERTS_MOST 4
#define MIXER_BLOCK_MOST 4096
#define MIXER_SWAP_FRAMES 64
#define MIXER_TAIL_SECONDS 3
#define MIXER_TAIL_SILENT 0.000001f
#define MIXER_MASTER 0
#define MIXER_BORN_MASK 0x1FFFFFFu
#define MIXER_NO_SLOT 0xFFFFFFFFu

namespace sound {

	struct mixer_settings {

		int32_t channels = 2;
		int32_t sample_rate = 48000;
		int32_t voices = 256;
		int32_t mixed_voices = 64;
		int32_t stretched_voices = 16;
		int32_t buses = 16;
		int32_t block_frames = 256;
		int32_t commands = 1024;
		int32_t later = 512;
		bool headphones = false;
		int32_t limiter_frames = -1;
		float limiter_ceiling = 1.0f;
		float limiter_release = 0.08f;

	};

	struct voice_id {

		uint32_t slot = MIXER_NO_SLOT;
		uint32_t generation = 0;

		bool valid ( ) const;

	};

	struct voice_report {

		stock::atomic < int32_t > taken;
		stock::atomic < uint32_t > generation;
		stock::atomic < int64_t > position;
		stock::atomic < int32_t > mixed;
		stock::atomic < int32_t > channels;
		stock::atomic < int32_t > stretched;
		stock::atomic < int32_t > bus;
		stock::atomic < uint32_t > loudness;
		stock::atomic < uint64_t > source;

	};

	struct bus_send {

		int32_t to = -1;
		ramp level;

	};

	struct bus_insert {

		effect_unit* unit = nullptr;
		int32_t key = -1;

	};

	struct bus {

		bool open = false;
		bool touched = false;
		bool mute = false;
		bool solo = false;
		bool heard = true;
		int32_t quiet = 0;
		int32_t most = 0;
		int32_t parent = -1;
		float gain = 1.0f;
		ramp level;
		bus_send sends [ MIXER_SENDS_MOST ];
		bus_insert inserts [ MIXER_INSERTS_MOST ];
		float* planes [ MIXER_CHANNELS_MOST ] = { };
		tap* listener = nullptr;

	};

	struct mixer_counts {

		int64_t clock = 0;
		int32_t playing = 0;
		int32_t mixed = 0;
		int32_t silent_voices = 0;
		int32_t refused = 0;
		float limiter_gain = 1.0f;

	};

	struct mixer {

		mixer_settings settings;
		voice* voices = nullptr;
		voice_report* reports = nullptr;
		bus* buses = nullptr;
		int32_t* order = nullptr;
		int32_t order_count = 0;
		float* memory = nullptr;
		float* scratch [ VOICE_CHANNELS_MOST ] = { };
		float* staged [ VOICE_CHANNELS_MOST ] = { };
		float* envelope = nullptr;
		uint64_t* keys = nullptr;
		int32_t* lineup = nullptr;
		int32_t scratch_room = 0;
		limiter master;
		command_queue commands;
		mixer_command* later = nullptr;
		int32_t later_count = 0;
		int64_t due = -1;
		stretch_pool stretches;
		head_pool heads;
		field_pool fields;
		bool solo_any = false;
		uint32_t births = 0;
		bool order_stale = true;
		int64_t clock = 0;
		stock::atomic < uint32_t > cursor;
		stock::atomic < int32_t >* claimed = nullptr;
		stock::atomic < uint32_t >* peaks = nullptr;
		stock::atomic < int64_t > clock_shown;
		stock::atomic < int64_t > blocks_shown;
		stock::atomic < int32_t > playing_shown;
		stock::atomic < int32_t > mixed_shown;
		stock::atomic < int32_t > refused_shown;
		stock::atomic < uint32_t > limiter_shown;

		mixer ( ) = default;

		~mixer ( );

		mixer ( const mixer& ) = delete;

		mixer& operator = ( const mixer& ) = delete;

		bool start ( const mixer_settings& wanted );

		void finish ( );

		bool started ( ) const;

		voice_id play ( const clip& source, const voice_settings& how = voice_settings ( ) );

		voice_id play_matrix ( const clip& source, const voice_settings& how, const float* gains );

		voice_id play_stream ( stream_source& source, const voice_settings& how = voice_settings ( ) );

		voice_id launch ( mixer_command& command, stock::atomic < int32_t >& users );

		bool stop ( voice_id which, int32_t fade_frames = 0, bool crossfade = false );

		bool forget ( voice_id which );

		bool pause ( voice_id which, int32_t fade_frames = 0 );

		bool resume ( voice_id which, int32_t fade_frames = 0 );

		bool seek ( voice_id which, int64_t frame );

		bool set_volume ( voice_id which, float volume, int32_t fade_frames = 0 );

		bool set_pan ( voice_id which, float pan );

		bool set_place ( voice_id which, const stock::vector3& toward );

		bool set_facing ( voice_id which, const stock::quaternion& facing );

		bool set_headphones ( bool on );

		bool set_matrix ( voice_id which, const float* gains );

		bool set_pitch ( voice_id which, float pitch );

		bool set_speed ( voice_id which, float speed );

		bool set_tone ( voice_id which, const band_levels& levels, int32_t glide_frames = 0 );

		bool set_echo ( voice_id which, int32_t bus, float level, int32_t glide_frames = 0 );

		bool set_looping ( voice_id which, bool looping );

		bool set_priority ( voice_id which, int32_t priority );

		bool set_route ( voice_id which, int32_t bus );

		bool playing ( voice_id which ) const;

		bool is_mixed ( voice_id which ) const;

		int64_t position ( voice_id which ) const;

		int32_t open_bus ( int32_t parent );

		bool close_bus ( int32_t which );

		bool bus_claimed ( int32_t which ) const;

		bool set_bus_parent ( int32_t which, int32_t parent );

		bool set_bus_gain ( int32_t which, float gain, int32_t fade_frames = 0 );

		bool set_bus_mute ( int32_t which, bool mute );

		bool set_bus_solo ( int32_t which, bool solo );

		bool set_bus_most ( int32_t which, int32_t voices );

		bool set_bus_send ( int32_t from, int32_t place, int32_t to, float level, int32_t fade_frames = 0 );

		bool set_bus_insert ( int32_t which, int32_t place, effect_unit* unit, int32_t key = -1 );

		bool set_bus_tap ( int32_t which, tap* listener );

		bool set_effect ( int32_t which, int32_t place, int32_t parameter, float value, int32_t glide_frames = 0 );

		int64_t now ( ) const;

		int64_t blocks ( ) const;

		mixer_counts counts ( ) const;

		float take_peak ( int32_t which );

		int32_t latency ( ) const;

		bool send ( const mixer_command& command );

		bool voice_command ( voice_id which, mixer_order order, int32_t number, int32_t frames, int64_t at, float value );

		void mix ( float* frames, int32_t frame_count );

		void mix_planes ( float* const* planes, int32_t frame_count );

		int32_t next_block ( int32_t frames );

		void mix_block ( int32_t frames );

		void put_off ( const mixer_command& command );

		void forget_later ( int32_t slot, uint32_t generation );

		void take_commands ( );

		void obey ( const mixer_command& command );

		void obey_bus ( const mixer_command& command );

		void shut_bus ( int32_t id );

		void lay_voice ( int32_t slot );

		void lay_field ( int32_t slot );

		void hear_with ( bool headphones );

		void begin_voice ( const mixer_command& command );

		void end_voice ( int32_t slot );

		void pick_mixed ( int32_t frames );

		void run_voice ( int32_t slot, int32_t frames );

		void set_step ( voice& each );

		void fetch_voice ( voice& each, int32_t frames );

		bool prime_voice ( voice& each );

		void render_voice ( voice& each, int32_t offset, int32_t frames );

		void echo_voice ( voice& each, int32_t offset, int32_t frames );

		void mix_buses ( int32_t frames );

		void write_taps ( int32_t frames );

		void take_tap ( int32_t id, tap* listener );

		void note_peak ( int32_t id, int32_t frames );

		void run_inserts ( bus& each, int32_t frames );

		void sort_buses ( );

		bool reaches ( int32_t from, int32_t to ) const;

		void mark_solo ( );

		void refresh_levels ( int32_t frames );

		int32_t hold_buses ( int32_t count );

		bool feeds ( int32_t from, int32_t above ) const;

		void select_top ( int32_t count, int32_t wanted );

	};

	struct mixer_moment {

		mixer& of;
		int64_t before = -1;

		mixer_moment ( mixer& mixing, int64_t frame );

		~mixer_moment ( );

		mixer_moment ( const mixer_moment& ) = delete;

		mixer_moment& operator = ( const mixer_moment& ) = delete;

	};

}