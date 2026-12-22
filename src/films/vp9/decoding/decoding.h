#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "films/vp9/state/state.h"
#include "jobs/pool/pool.h"

#define VP9_FRAMES_MOST 8
#define VP9_INDEX_MARK 6
#define VP9_TILE_HEAD 4

namespace films {

	struct vp9_packet {

		const uint8_t* bytes [ VP9_FRAMES_MOST ] = { };
		int64_t sizes [ VP9_FRAMES_MOST ] = { };
		int32_t count = 0;

	};

	struct vp9_tile_bytes {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;

	};

	bool vp9_begins ( uint8_t first );

	vp9_decoder* vp9_open ( );

	void vp9_close ( vp9_decoder* of );

	void vp9_packet_split ( const uint8_t* bytes, int64_t size, vp9_packet& out );

	const vp9_picture* vp9_decode ( vp9_decoder& of, const uint8_t* bytes, int64_t size, jobs::pool& on, stock::text& why );

	bool vp9_frame_decode ( vp9_decoder& of, const uint8_t* bytes, int64_t size, jobs::pool& on, int32_t& shown, stock::text& why );

	void vp9_room_make ( vp9_decoder& of );

	void vp9_picture_make ( vp9_decoder& of );

	void vp9_quants_make ( vp9_decoder& of );

	int32_t vp9_tile_start ( int32_t at, int32_t cells, int32_t log );

	bool vp9_tiles_read ( vp9_decoder& of, const uint8_t* bytes, int64_t size, jobs::pool& on, stock::text& why );

	void vp9_column_read ( vp9_decoder& of, vp9_tile& tile, const vp9_tile_bytes* parts, int32_t column );

	void vp9_frame_end ( vp9_decoder& of );

}