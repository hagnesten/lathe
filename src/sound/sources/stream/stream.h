#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/strings/text/text.h"
#include "sound/sources/supply/supply.h"
#include "sound/sources/clip/clip.h"
#include "sound/sources/wav_feed/wav_feed.h"
#include "sound/sources/ogg_feed/ogg_feed.h"
#include "sound/sources/flac_feed/flac_feed.h"
#include "sound/sources/mp3_feed/mp3_feed.h"
#include "sound/sources/song_feed/song_feed.h"
#include "sound/sources/tracked_feed/tracked_feed.h"
#include "sound/blocks/block/block.h"

#define STREAM_CHANNELS_MOST 16
#define STREAM_RING_FRAMES 65536
#define STREAM_CHUNK 4096
#define STREAM_CHUNKS_OPENING 2
#define STREAM_HELD_MOST 0x10000000

namespace sound {

	enum class stream_kind : int32_t {

		NONE,
		WAV,
		OGG,
		FLAC,
		MP3,
		CLIP,
		SONG,
		TRACKED,
		LIVE,
		BLOCK

	};

	struct stream_source {

		stream_kind kind = stream_kind::NONE;
		supply file;
		int32_t channels = 0;
		int32_t sample_rate = 0;
		int64_t frames = 0;
		int64_t loop_start = 0;
		int64_t loop_end = 0;
		float* memory = nullptr;
		float* ring [ STREAM_CHANNELS_MOST ] = { };
		float* scratch [ STREAM_CHANNELS_MOST ] = { };
		int64_t at = 0;
		int32_t lead = 0;
		bool gathering = false;
		wav_feed wav;
		ogg_feed ogg;
		flac_feed flac;
		mp3_feed mp3;
		song_feed* song = nullptr;
		tracked_feed* tracked = nullptr;
		clip held;
		block_unit code;
		int32_t glides [ BLOCK_KNOBS_MOST ] = { };
		stock::atomic < int64_t > written;
		stock::atomic < int64_t > taken;
		stock::atomic < int64_t > ends;
		stock::atomic < int64_t > base;
		stock::atomic < int64_t > seek_to;
		stock::atomic < int32_t > epoch;
		stock::atomic < int32_t > epoch_done;
		stock::atomic < int32_t > looping;
		stock::atomic < int32_t > underruns;
		stock::atomic < int32_t > users;

		stream_source ( ) = default;

		~stream_source ( );

		stream_source ( const stream_source& ) = delete;

		stream_source& operator = ( const stream_source& ) = delete;

	};

	bool stream_open ( stream_source& source, const stock::text& path, bool looping, int64_t start, stock::text& why );

	bool stream_begin ( stream_source& source, bool looping, int64_t start, stock::text& why );

	bool stream_open_held ( stream_source& source, stock::text& why );

	bool stream_open_song ( stream_source& source, const stock::list < uint8_t >& song, stock::list < uint8_t >& bank, int32_t sample_rate, bool looping, stock::text& why );

	bool stream_open_tracked ( stream_source& source, const stock::list < uint8_t >& module, int32_t sample_rate, bool looping, stock::text& why );

	bool stream_open_live ( stream_source& source, int32_t channels, int32_t sample_rate, int32_t lead );

	bool stream_open_block ( stream_source& source, block_kind& kind, int32_t sample_rate );

	void stream_write_block ( stream_source& source, int64_t upto );

	void stream_turn_knobs ( stream_source& source, int32_t frames );

	bool stream_ring_make ( stream_source& source );

	void stream_ring_empty ( stream_source& source );

	void stream_push ( stream_source& source, const float* frames, int32_t count, int32_t channels );

	void stream_put ( stream_source& source, const float* samples, int32_t count );

	int32_t stream_ahead ( const stream_source& source );

	void stream_turn ( stream_source& source );

	void stream_close ( stream_source& source );

	void stream_fill ( stream_source& source, int32_t chunks = STREAM_RING_FRAMES / STREAM_CHUNK );

	void stream_restart ( stream_source& source, int64_t frame, bool around = false );

	int32_t stream_produce ( stream_source& source, int32_t count );

	void stream_store ( stream_source& source, int64_t written, int32_t count );

	bool stream_holds ( stream_source& source, int64_t upto );

	bool stream_ended ( const stream_source& source, int64_t played );

	void stream_gather ( const stream_source& source, int32_t channel, int64_t first, int32_t count, float* into );

	void stream_release ( stream_source& source, int64_t upto );

	void stream_seek ( stream_source& source, int64_t frame );

	bool stream_ready ( const stream_source& source );

	int64_t stream_position ( const stream_source& source, int64_t played );

}