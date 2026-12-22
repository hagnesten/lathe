#pragma once

#include "stock/essentials/integers/integers.h"

#define UNPACK_STRIDE_MOST 256
#define UNPACK_BLOCK_BYTES 8192
#define UNPACK_BLOCK_ELEMENTS 256
#define UNPACK_GROUP 16
#define UNPACK_RATIO_MOST 1024
#define UNPACK_FIFO 16
#define UNPACK_ATTRIBUTES_OLD 0xA0
#define UNPACK_ATTRIBUTES_NEW 0xA1
#define UNPACK_TRIANGLES 0xE1
#define UNPACK_SEQUENCE 0xD1
#define UNPACK_TAIL_OLD 32
#define UNPACK_TAIL_NEW 24
#define UNPACK_TRIANGLES_TAIL 16
#define UNPACK_SEQUENCE_TAIL 4

namespace models {

	enum class unpack_filter : int32_t {

		NONE,
		OCTAHEDRAL,
		QUATERNION,
		EXPONENTIAL,
		COLOR

	};

	struct unpack_bytes {

		const uint8_t* data = nullptr;
		int64_t at = 0;
		int64_t end = 0;
		bool broken = false;

		uint8_t take ( );

		uint32_t number ( );

	};

	struct unpack_corners {

		uint32_t edges [ UNPACK_FIFO ] [ 2 ] = { };
		uint32_t points [ UNPACK_FIFO ] = { };
		uint32_t edge_at = 0;
		uint32_t point_at = 0;
		uint32_t next = 0;
		uint32_t last = 0;

		void edge ( uint32_t a, uint32_t b );

		void point ( uint32_t one );

		uint32_t recent ( uint32_t back ) const;

		uint32_t spelled ( unpack_bytes& in );

		uint32_t choose ( uint32_t code, unpack_bytes& in );

	};

	bool unpack_attributes ( const uint8_t* data, int64_t size, int32_t count, int32_t stride, uint8_t* out );

	bool unpack_plane ( unpack_bytes& in, const uint8_t widths [ 4 ], int32_t groups, uint8_t* out );

	void unpack_channel ( const uint8_t* planes, int32_t room, int32_t count, int32_t stride, uint32_t mode, uint8_t* before, uint8_t* out );

	bool unpack_triangles ( const uint8_t* data, int64_t size, int32_t count, int32_t stride, uint8_t* out );

	bool unpack_sequence ( const uint8_t* data, int64_t size, int32_t count, int32_t stride, uint8_t* out );

	void unpack_index ( uint32_t value, int32_t stride, uint8_t* out );

	bool unpack_filter_fits ( unpack_filter filter, int32_t stride );

	void unpack_filtered ( unpack_filter filter, int32_t count, int32_t stride, uint8_t* out );

	void unpack_octahedral ( int32_t in [ 4 ], float most );

	void unpack_quaternion ( int32_t in [ 4 ] );

	void unpack_color ( int32_t in [ 4 ], float most );

}