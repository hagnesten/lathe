#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/tracked/module/module.h"

#define MOD_FILE_SAMPLES 31
#define MOD_FILE_ROWS 64
#define MOD_FILE_PATTERNS 1084
#define MOD_FILE_MIDDLE 428.0

namespace sound {

	int32_t mod_file_channels ( const tracked_bytes& from );

	bool mod_file_read ( const tracked_bytes& from, tracked_song& out, stock::text& why );

	tracked_effect mod_file_effect ( int32_t which, int32_t value );

	void mod_file_sample ( const tracked_bytes& from, int32_t index, int64_t& at, tracked_song& out );

}