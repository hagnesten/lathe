#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "films/files/packets/packets.h"
#include "films/listing/sides/sides.h"

#define MARKS_CUES 0x1C53BB6Bu
#define MARKS_CUE 0xBBu
#define MARKS_CUE_TIME 0xB3u
#define MARKS_CUE_PLACE 0xB7u
#define MARKS_CUE_CLUSTER 0xF1u

namespace films {

	bool marks_read ( const stock::list < uint8_t >& bytes, const stock::list < uint8_t >& head, const listing_piece& from, stock::list < listing_piece >& out );

	bool marks_boxes ( const stock::list < uint8_t >& bytes, const listing_piece& from, stock::list < listing_piece >& out );

	bool marks_cues ( const stock::list < uint8_t >& bytes, const stock::list < uint8_t >& head, const listing_piece& from, stock::list < listing_piece >& out );

	void marks_supply ( const stock::list < uint8_t >& bytes, sound::supply& to );

	os::file_error marks_supply_read ( void* given, int64_t offset, void* into, int64_t size, int64_t& got );

}