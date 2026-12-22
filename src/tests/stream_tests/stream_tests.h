#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sound/sources/clip/clip.h"
#include "sound/sources/stream/stream.h"

#define STREAM_TESTS_WAV_SECONDS 30
#define STREAM_TESTS_OGG_REPEATS 40
#define STREAM_TESTS_PAGE 4000
#define STREAM_TESTS_BLOCKS 400

namespace tests {

	struct stream_page_writer {

		stock::list < uint8_t >* out = nullptr;
		stock::list < uint8_t > body;
		stock::list < uint8_t > lacing;
		uint32_t serial = 0x4C415448u;
		uint32_t sequence = 0;
		int64_t granule = -1;

	};

	struct stream_wav_kind {

		const char* name = nullptr;
		uint16_t code = 0;
		int32_t channels = 0;
		int32_t block = 0;
		int32_t bits = 0;
		int32_t block_frames = 1;

	};

	struct stream_filler {

		sound::stream_source* source = nullptr;
		stock::atomic < int32_t > stopping;

	};

	void stream_long_wav ( const stock::text& path, sound::clip& whole );

	bool stream_long_ogg ( const stock::text& path, int32_t repeats );

	void stream_page_add ( stream_page_writer& pages, const uint8_t* bytes, int32_t size );

	void stream_page_flush ( stream_page_writer& pages, uint8_t flags );

	bool stream_drain ( sound::stream_source& source, const sound::clip& whole, int64_t from, int64_t count, bool wrap, stock::text& why );

	void stream_fill_until_read ( void* given );

	void stream_wav_kind_bytes ( const stream_wav_kind& kind, stock::list < uint8_t >& out );

	void stream_wav_plays_like_the_whole_file ( check& report );

	void stream_every_wav_kind_plays_like_the_whole_file ( check& report );

	void stream_ogg_plays_like_the_whole_file ( check& report );

	void stream_flac_and_mp3_play_like_the_whole_file ( check& report );

	void stream_plays_from_a_pack ( check& report );

	void stream_shipped_music_sets_and_scores_play ( check& report );

	void stream_seeks_and_loops_without_a_seam ( check& report );

	void stream_fills_while_it_is_read ( check& report );

	void stream_voice_sounds_like_a_clip_voice ( check& report );

	void stream_voice_waits_for_a_seek ( check& report );

	void stream_crossfade_keeps_the_power_even ( check& report );

	void stream_tests ( suite& into );

}