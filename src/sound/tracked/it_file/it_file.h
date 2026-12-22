#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/tracked/module/module.h"

#define IT_FILE_BLOCK 32768
#define IT_FILE_POINTS 25
#define IT_FILE_FADE 1024.0

namespace sound {

	struct it_bits {

		const uint8_t* from = nullptr;
		int64_t size = 0;
		int64_t at = 0;

		uint32_t take ( int32_t count );

		bool over ( ) const;

	};

	bool it_file_read ( const tracked_bytes& from, tracked_song& out, stock::text& why );

	void it_file_instrument ( const tracked_bytes& from, int64_t at, tracked_song& out );

	void it_file_envelope ( const tracked_bytes& from, int64_t at, float least, float span, tracked_envelope& out );

	void it_file_sample ( const tracked_bytes& from, int64_t at, tracked_song& out );

	void it_file_unpack ( const tracked_bytes& from, int64_t at, int64_t frames, bool wide, bool twice, stock::list < float >& out );

	void it_file_block ( it_bits& bits, int32_t frames, bool wide, bool twice, stock::list < float >& out );

	bool it_file_pattern ( const tracked_bytes& from, int64_t at, tracked_song& out );

	void it_file_volume ( int32_t value, tracked_cell& cell );

}