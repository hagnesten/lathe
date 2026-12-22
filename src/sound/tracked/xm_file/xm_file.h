#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/tracked/module/module.h"

#define XM_FILE_NOTES 96
#define XM_FILE_LIFT 97
#define XM_FILE_POINTS 12
#define XM_FILE_FADE 32768.0

namespace sound {

	bool xm_file_read ( const tracked_bytes& from, tracked_song& out, stock::text& why );

	int64_t xm_file_pattern ( const tracked_bytes& from, int64_t at, tracked_song& out );

	int64_t xm_file_instrument ( const tracked_bytes& from, int64_t at, tracked_song& out );

	void xm_file_envelope ( const tracked_bytes& from, int64_t at, int64_t marks, int32_t points, int32_t flags, tracked_envelope& out );

	void xm_file_volume ( int32_t value, tracked_cell& cell );

	tracked_effect xm_file_effect ( int32_t which, int32_t value );

}