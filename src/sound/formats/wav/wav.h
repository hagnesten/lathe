#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sound/sources/clip/clip.h"

#define WAV_FORMAT_PCM 1u
#define WAV_FORMAT_MICROSOFT 2u
#define WAV_FORMAT_FLOAT 3u
#define WAV_FORMAT_A_LAW 6u
#define WAV_FORMAT_MU_LAW 7u
#define WAV_FORMAT_IMA 17u
#define WAV_FORMAT_MP3 85u
#define WAV_FORMAT_EXTENSIBLE 0xFFFEu
#define WAV_SIZE_UNKNOWN 0xFFFFFFFFu
#define WAV_SIZE_LEAST 28u
#define WAV_FRAMES_MOST 0x7FFFFFFF
#define WAV_LOOP_SIZE 68

namespace sound {

	enum class wav_status : int32_t {

		OK,
		NOT_WAVE,
		DAMAGED,
		UNSUPPORTED

	};

	enum class wav_kind : int32_t {

		PCM_16,
		PCM_24,
		FLOAT_32

	};

	struct wav_facts {

		int32_t channels = 0;
		int32_t sample_rate = 0;
		int32_t bits = 0;
		bool real = false;
		int32_t frames = 0;
		bool cut = false;

	};

	struct wav_format {

		uint32_t code = 0;
		int32_t channels = 0;
		int32_t sample_rate = 0;
		int32_t block = 0;
		int32_t bits = 0;
		int32_t block_frames = 1;
		const uint8_t* pairs = nullptr;
		int32_t pair_count = 0;

	};

	wav_status wav_read ( const uint8_t* bytes, int64_t size, clip& out, wav_facts& facts );

	bool wav_is ( const uint8_t* bytes, int64_t size );

	wav_status wav_read_format ( const uint8_t* at, uint32_t size, wav_format& format );

	wav_status wav_read_packing ( const uint8_t* at, uint32_t size, wav_format& format );

	float wav_sample ( const uint8_t* at, int32_t bits, uint32_t code );

	bool wav_unpack ( const uint8_t* data, const wav_format& format, clip& out );

	void wav_read_loop ( const uint8_t* at, uint32_t size, clip& out );

	bool wav_write ( const clip& source, wav_kind kind, stock::list < uint8_t >& out );

	void wav_put_loop ( uint8_t* at, const clip& source );

	void wav_put_sample ( uint8_t* at, float value, wav_kind kind );

	const char* wav_status_name ( wav_status status );

}