#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sound/mixing/mixer/mixer.h"
#include "sound/sources/stream/stream.h"
#include "os/threading/threads/threads.h"

#define MUSIC_FEED_EVERY 100000000ll
#define MUSIC_PRIORITY 32767
#define MUSIC_INSTRUMENTS "instruments.sf2"
#define MUSIC_SONG_RATE 48000

namespace play {

	struct music_span {

		bool looping = true;
		double seconds = 0.0;

	};

	struct music_track {

		stock::text path;
		sound::stream_source source;
		sound::voice_settings how;
		sound::voice_id voice;
		stock::atomic < int32_t > feeding;
		bool leaving = false;

	};

	struct music_state {

		stock::list < music_track* > tracks;
		stock::spin lock;
		os::thread feeder;
		stock::atomic < uint32_t > wakes;
		stock::atomic < int32_t > stopping;

	};

	music_track* music_now ( const music_state& state );

	bool music_play ( music_state& state, sound::mixer& mixer, const stock::text& path, const sound::voice_settings& how, stock::text& why );

	music_track* music_begin ( music_state& state, sound::mixer& mixer, const stock::text& path, const sound::voice_settings& how, stock::text& why, const music_span& span = music_span ( ) );

	bool music_open ( sound::stream_source& source, const stock::text& path, bool looping, stock::text& why );

	bool music_open_song ( sound::stream_source& source, const stock::text& path, bool looping, stock::text& why );

	bool music_open_tracked ( sound::stream_source& source, const stock::text& path, bool looping, stock::text& why );

	bool music_cut ( sound::stream_source& source, double seconds, stock::text& why );

	void music_leave ( music_track& track, sound::mixer& mixer, int32_t fade_frames );

	void music_end ( music_state& state, sound::mixer& mixer, int32_t fade_frames );

	void music_reclaim ( music_state& state );

	void music_stop ( music_state& state );

	void music_feed ( void* given );

}