#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "films/avc/state/state.h"
#include "jobs/pool/pool.h"

#define AVC_GRAIN 2
#define AVC_LAG 2
#define AVC_SETUP_LEAST 7

namespace films {

	avc_decoder* avc_open ( );

	void avc_close ( avc_decoder* of );

	bool avc_setup ( avc_decoder& of, const uint8_t* bytes, int64_t size, stock::text& why );

	const raw_picture* avc_decode ( avc_decoder& of, const uint8_t* bytes, int64_t size, jobs::pool& on, stock::text& why );

	bool avc_unit_next ( const avc_decoder& of, const uint8_t* bytes, int64_t size, int64_t& at, int64_t& from, int64_t& length );

	bool avc_unit_read ( avc_decoder& of, const uint8_t* bytes, int64_t size, jobs::pool& on, stock::text& why );

	bool avc_slice_read ( avc_decoder& of, avc_bits& bits, int32_t unit, int32_t keep, jobs::pool& on, stock::text& why );

	bool avc_picture_pairs ( const avc_decoder& of, const avc_head& head );

	bool avc_picture_begin ( avc_decoder& of, const avc_head& head, stock::text& why );

	void avc_sizes_set ( avc_decoder& of );

	void avc_picture_finish ( avc_decoder& of, jobs::pool& on );

	void avc_picture_show ( avc_decoder& of );

}