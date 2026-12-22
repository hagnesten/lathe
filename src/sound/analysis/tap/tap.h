#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"

#define TAP_CHANNELS_MOST 12
#define TAP_FRAMES 65536
#define TAP_BEHIND 49152

namespace sound {

	struct tap {

		float* memory = nullptr;
		int32_t channels = 0;
		int64_t read = 0;
		stock::atomic < int64_t > started;
		stock::atomic < int64_t > written;
		stock::atomic < int32_t > users;

		tap ( ) = default;

		~tap ( );

		tap ( const tap& ) = delete;

		tap& operator = ( const tap& ) = delete;

	};

	bool tap_make ( tap& one, int32_t channels );

	void tap_write ( tap& one, const float* const* planes, int32_t frames );

	int32_t tap_read ( tap& one, float* const* into, int32_t room );

}