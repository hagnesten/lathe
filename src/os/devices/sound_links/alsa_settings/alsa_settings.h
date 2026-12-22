#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

#define ALSA_MASKS 3
#define ALSA_MASK_WORDS 8
#define ALSA_INTERVALS 12
#define ALSA_FIRST_INTERVAL 8
#define ALSA_ACCESS 0
#define ALSA_FORMAT 1
#define ALSA_SUBFORMAT 2
#define ALSA_SAMPLE_BITS 8
#define ALSA_FRAME_BITS 9
#define ALSA_CHANNELS 10
#define ALSA_RATE 11
#define ALSA_PERIOD_TIME 12
#define ALSA_PERIOD_SIZE 13
#define ALSA_PERIOD_BYTES 14
#define ALSA_PERIODS 15
#define ALSA_BUFFER_TIME 16
#define ALSA_BUFFER_SIZE 17
#define ALSA_BUFFER_BYTES 18
#define ALSA_TICK_TIME 19
#define ALSA_ACCESS_INTERLEAVED 3
#define ALSA_FORMAT_S16 2
#define ALSA_FORMAT_S32 10
#define ALSA_FORMAT_FLOAT 14
#define ALSA_SUBFORMAT_STANDARD 0
#define ALSA_OPEN_LEAST 0x1u
#define ALSA_OPEN_MOST 0x2u
#define ALSA_WHOLE 0x4u
#define ALSA_EMPTY 0x8u
#define ALSA_PLAYBACK 0
#define ALSA_CAPTURE 1
#define ALSA_USUAL_RATE 48000
#define ALSA_USUAL_CHANNELS 2
#define ALSA_CHANNELS_MOST 64
#define ALSA_USUAL_PERIOD_DIVISOR 100
#define ALSA_PERIODS_LEAST 2
#define ALSA_PERIODS_MOST 4
#define ALSA_LONG_MOST 0x7FFFFFFFFFFFFFFFull

#define ALSA_PCM_INFO 0x81204101u
#define ALSA_PCM_USER_VERSION 0x40044104u
#define ALSA_PCM_HW_REFINE 0xC2604110u
#define ALSA_PCM_HW_PARAMS 0xC2604111u
#define ALSA_PCM_HW_FREE 0x4112u
#define ALSA_PCM_SW_PARAMS 0xC0884113u
#define ALSA_PCM_DELAY 0x80084121u
#define ALSA_PCM_PREPARE 0x4140u
#define ALSA_PCM_START 0x4142u
#define ALSA_PCM_DROP 0x4143u
#define ALSA_PCM_RESUME 0x4147u
#define ALSA_PCM_WRITE_FRAMES 0x40184150u
#define ALSA_PCM_READ_FRAMES 0x80184151u
#define ALSA_CONTROL_CARD_INFO 0x81785501u
#define ALSA_CONTROL_NEXT_PCM 0x80045530u
#define ALSA_CONTROL_PCM_INFO 0xC1205531u
#define ALSA_PROTOCOL 0x20012u

namespace os {

	struct alsa_interval {

		uint32_t least = 0;
		uint32_t most = 0;
		uint32_t flags = 0;

	};

	struct alsa_mask {

		uint32_t bits [ ALSA_MASK_WORDS ] = { };

	};

	struct alsa_hw_params {

		uint32_t flags = 0;
		alsa_mask masks [ ALSA_MASKS ];
		alsa_mask unused_masks [ 5 ];
		alsa_interval intervals [ ALSA_INTERVALS ];
		alsa_interval unused_intervals [ 9 ];
		uint32_t asked = 0;
		uint32_t changed = 0;
		uint32_t info = 0;
		uint32_t significant_bits = 0;
		uint32_t rate_top = 0;
		uint32_t rate_bottom = 0;
		uint64_t fifo_size = 0;
		uint8_t reserved [ 64 ] = { };

	};

	struct alsa_sw_params {

		int32_t stamp_mode = 0;
		uint32_t period_step = 1;
		uint32_t sleep_least = 0;
		uint32_t padding = 0;
		uint64_t wake_least = 0;
		uint64_t align = 1;
		uint64_t start_at = 0;
		uint64_t stop_at = 0;
		uint64_t silence_at = 0;
		uint64_t silence_size = 0;
		uint64_t boundary = 0;
		uint32_t protocol = 0;
		uint32_t stamp_kind = 0;
		uint8_t reserved [ 56 ] = { };

	};

	struct alsa_transfer {

		int64_t result = 0;
		void* frames = nullptr;
		uint64_t count = 0;

	};

	struct alsa_pcm_info {

		uint32_t device = 0;
		uint32_t subdevice = 0;
		int32_t stream = 0;
		int32_t card = 0;
		char id [ 64 ] = { };
		char name [ 80 ] = { };
		char subname [ 32 ] = { };
		int32_t kind = 0;
		int32_t subkind = 0;
		uint32_t subdevices = 0;
		uint32_t subdevices_free = 0;
		uint8_t sync [ 16 ] = { };
		uint8_t reserved [ 64 ] = { };

	};

	struct alsa_card_info {

		int32_t card = 0;
		int32_t padding = 0;
		char id [ 16 ] = { };
		char driver [ 16 ] = { };
		char name [ 32 ] = { };
		char long_name [ 80 ] = { };
		uint8_t reserved [ 16 ] = { };
		char mixer_name [ 80 ] = { };
		char components [ 128 ] = { };

	};

	struct alsa_choice {

		int32_t format = -1;
		int32_t channels = 0;
		int32_t rate = 0;
		int32_t period = 0;
		int32_t buffer_least = 0;
		int32_t buffer_most = 0;

	};

	static_assert ( sizeof ( alsa_hw_params ) == 608, "the ALSA hardware block is 608 bytes" );

	static_assert ( sizeof ( alsa_sw_params ) == 136, "the ALSA software block is 136 bytes" );

	static_assert ( sizeof ( alsa_transfer ) == 24, "the ALSA transfer block is 24 bytes" );

	static_assert ( sizeof ( alsa_pcm_info ) == 288, "the ALSA stream facts are 288 bytes" );

	static_assert ( sizeof ( alsa_card_info ) == 376, "the ALSA card facts are 376 bytes" );

	void alsa_open_all ( alsa_hw_params& params );

	void alsa_mask_only ( alsa_hw_params& params, int32_t which, uint32_t value );

	bool alsa_mask_has ( const alsa_hw_params& params, int32_t which, uint32_t value );

	void alsa_limit ( alsa_hw_params& params, int32_t which, uint32_t least, uint32_t most );

	const alsa_interval& alsa_range ( const alsa_hw_params& params, int32_t which );

	uint32_t alsa_least ( const alsa_interval& range );

	uint32_t alsa_most ( const alsa_interval& range );

	uint32_t alsa_nearest ( const alsa_interval& range, uint32_t wanted );

	int32_t alsa_pick_format ( const alsa_hw_params& refined );

	int32_t alsa_sample_bytes ( int32_t format );

	bool alsa_choose ( const alsa_hw_params& refined, int32_t channels, int32_t rate, int32_t period, alsa_choice& out );

	void alsa_apply ( alsa_hw_params& params, const alsa_choice& choice );

	void alsa_software ( alsa_sw_params& out, int32_t wake, int32_t start, int32_t buffer );

	void alsa_from_float ( const float* from, void* to, int64_t samples, int32_t format );

	void alsa_to_float ( const void* from, float* to, int64_t samples, int32_t format );

	stock::text alsa_device_name ( int32_t card, int32_t device );

	bool alsa_device_parse ( const char* name, int32_t& card, int32_t& device );

	stock::text alsa_text ( const char* letters, int32_t room );

}