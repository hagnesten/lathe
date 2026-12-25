#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/avc/state/state.h"

#define AVC_LEVEL_PREFIX 14
#define AVC_LEVEL_BITS_MOST 24
#define AVC_LEVEL_KINDS 14
#define AVC_LUMA_VALUES 256

namespace films {

	struct avc_block {

		int32_t kind = 0;
		int32_t plane = 0;
		int32_t x = 0;
		int32_t y = 0;
		int32_t most = 16;
		bool whole = false;
		bool colored = false;

	};

	extern const uint16_t avc_coded_from [ AVC_LEVEL_KINDS ];

	extern const uint16_t avc_place_from [ 2 ] [ AVC_LEVEL_KINDS ];

	extern const uint16_t avc_last_from [ 2 ] [ AVC_LEVEL_KINDS ];

	extern const uint16_t avc_size_from [ AVC_LEVEL_KINDS ];

	extern const uint8_t avc_wide_colors [ 8 ];

	bool avc_levels_read ( avc_decoder& of, avc_walk& in );

	void avc_plane_read ( avc_decoder& of, avc_walk& in, int32_t plane, int32_t* out );

	void avc_plane_wide ( avc_decoder& of, avc_walk& in, int32_t plane, int32_t part, int32_t* out );

	void avc_colors_levels ( avc_decoder& of, avc_walk& in, int32_t* out );

	int32_t avc_block_levels ( avc_decoder& of, avc_walk& in, const avc_block& block, int32_t* levels );

	int32_t avc_counts_around ( const avc_decoder& of, const avc_walk& in, const avc_block& block );

	bool avc_coded_ask ( const avc_decoder& of, avc_walk& in, const avc_block& block );

	bool avc_coded_beside ( const avc_decoder& of, const avc_walk& in, const avc_block& block, int32_t side );

	int32_t avc_chance_levels ( avc_walk& in, const avc_block& block, int32_t* levels );

}