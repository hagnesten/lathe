#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "films/avc/bits/bits.h"
#include "films/hevc/state/state.h"
#include "jobs/pool/pool.h"

#define HEVC_GRAIN 2
#define HEVC_LAG 2
#define HEVC_SETUP_LEAST 23
#define HEVC_UNIT_RULES 33
#define HEVC_UNIT_LOOKS 34
#define HEVC_UNIT_END_FIRST 36
#define HEVC_UNIT_END_LAST 37
#define HEVC_UNIT_SLICE_LAST 21
#define HEVC_UNIT_SPARE_FIRST 10
#define HEVC_UNIT_SPARE_LAST 15

namespace films {

	hevc_decoder* hevc_open ( );

	void hevc_close ( hevc_decoder* of );

	bool hevc_setup ( hevc_decoder& of, const uint8_t* bytes, int64_t size, stock::text& why );

	const raw_picture* hevc_decode ( hevc_decoder& of, const uint8_t* bytes, int64_t size, jobs::pool& on, stock::text& why );

	bool hevc_unit_next ( const hevc_decoder& of, const uint8_t* bytes, int64_t size, int64_t& at, int64_t& from, int64_t& length );

	bool hevc_unit_read ( hevc_decoder& of, const uint8_t* bytes, int64_t size, jobs::pool& on, stock::text& why );

	bool hevc_sets_read ( hevc_decoder& of, int32_t type, avc_bits& from, stock::text& why );

	bool hevc_slice_read ( hevc_decoder& of, avc_bits& bits, int32_t type, int32_t layer, jobs::pool& on, stock::text& why );

	bool hevc_picture_begin ( hevc_decoder& of, const hevc_head& head, stock::text& why );

	bool hevc_picture_lay ( hevc_decoder& of, int32_t looks );

	void hevc_picture_finish ( hevc_decoder& of, jobs::pool& on );

	void hevc_picture_smooth ( hevc_decoder& of, jobs::pool& on );

	void hevc_picture_show ( hevc_decoder& of );

}