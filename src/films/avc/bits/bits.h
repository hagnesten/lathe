#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define AVC_BITS_SPARE 16
#define AVC_LONG_MOST 31

namespace films {

	struct avc_bits {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		int64_t end = 0;
		int64_t at = 0;
		bool over = false;

	};

	bool avc_unit_open ( avc_bits& to, const uint8_t* bytes, int64_t size, stock::list < uint8_t >& room );

	uint32_t avc_look ( const avc_bits& from, int32_t count );

	void avc_skip ( avc_bits& from, int32_t count );

	uint32_t avc_take ( avc_bits& from, int32_t count );

	bool avc_flag ( avc_bits& from );

	uint32_t avc_long ( avc_bits& from );

	int32_t avc_number ( avc_bits& from );

	int32_t avc_signed ( avc_bits& from );

	bool avc_more ( const avc_bits& from );

	void avc_even ( avc_bits& from );

}