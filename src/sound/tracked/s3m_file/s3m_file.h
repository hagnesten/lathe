#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/tracked/module/module.h"

#define S3M_FILE_ROWS 64
#define S3M_FILE_CHANNELS 32

namespace sound {

	bool s3m_file_read ( const tracked_bytes& from, tracked_song& out, stock::text& why );

	void s3m_file_sample ( const tracked_bytes& from, int64_t at, int32_t index, bool plain, tracked_song& out );

	void s3m_file_pattern ( const tracked_bytes& from, int64_t at, tracked_song& out );

}