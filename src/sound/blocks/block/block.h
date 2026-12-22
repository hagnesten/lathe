#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "sdk/lathe/lathe.h"

#define BLOCK_EXTENSION ".block"
#define BLOCK_KNOBS_MOST 8
#define BLOCK_CHUNK 64

namespace sound {

	struct block_knob {

		stock::text name;
		int32_t offset = 0;
		float least = 0.0f;
		float most = 1.0f;
		float usual = 0.0f;
		stock::atomic < uint32_t > wanted;
		stock::atomic < int32_t > glide;

	};

	struct block_kind {

		stock::text name;
		int32_t channels = 1;
		stock::list < uint8_t > defaults;
		stock::list < float > shared;
		bool filed = false;
		int32_t seed = -1;
		int32_t knob_count = 0;
		block_knob knobs [ BLOCK_KNOBS_MOST ];
		void ( *run ) ( void* self, lathe::sound_span& span ) = nullptr;
		stock::atomic < int32_t > version;
		stock::spin busy;

		block_kind ( ) = default;

		block_kind ( const block_kind& ) = delete;

		block_kind& operator = ( const block_kind& ) = delete;

	};

	struct block_unit {

		block_kind* kind = nullptr;
		uint8_t* memory = nullptr;
		int32_t version = 0;
		int64_t frame = 0;
		float values [ BLOCK_KNOBS_MOST ] = { };

		block_unit ( ) = default;

		block_unit ( const block_unit& ) = delete;

		block_unit& operator = ( const block_unit& ) = delete;

		~block_unit ( );

	};

	bool block_named ( const stock::text& path );

	int32_t block_find_knob ( const block_kind& kind, const char* name );

	float block_fit ( const block_kind& kind, int32_t knob, float value );

	void block_adopt ( block_kind& kind, block_kind& from );

	bool block_make ( block_unit& unit, block_kind& kind );

	void block_reset ( block_unit& unit );

	bool block_run ( block_unit& unit, float* const* planes, int32_t channels, int32_t frames, float rate, bool& ended );

	void block_clean ( float* const* planes, int32_t channels, int32_t frames );

}