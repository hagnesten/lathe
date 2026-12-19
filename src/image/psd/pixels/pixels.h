#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "image/picture/picture.h"
#include "image/psd/reading/reading.h"

#define PSD_ZIP_MOST 1073741824ll

namespace image {

	bool psd_unpack ( const uint8_t* from, int64_t size, int64_t want, stock::list < uint8_t >& out );

	bool psd_rows ( const uint8_t* bytes, int64_t at, int64_t end, int32_t compression, int32_t width, int32_t height, int32_t depth, bool wide, const uint8_t* counts, stock::list < uint8_t >& plane, stock::text& why );

	bool psd_plane ( const psd_file& file, const uint8_t* bytes, const psd_channel& channel, int32_t width, int32_t height, stock::list < uint8_t >& plane, stock::text& why );

	void psd_narrow ( stock::list < uint8_t >& plane, int32_t depth );

	void psd_color ( const psd_file& file, const uint8_t* const* planes, int64_t at, bool alpha, uint8_t* out );

	bool psd_layer_picture ( const psd_file& file, const uint8_t* bytes, int32_t layer, picture& out, stock::text& why );

	bool psd_merged_picture ( const psd_file& file, const uint8_t* bytes, picture& out, stock::text& why );

	bool psd_inside ( const psd_file& file, int32_t layer, int32_t group );

	bool psd_compose ( const psd_file& file, const uint8_t* bytes, int32_t group, picture& out, stock::text& why );

	bool psd_part_picture ( const psd_file& file, const uint8_t* bytes, int32_t layer, picture& out, stock::text& why );

	bool psd_picture ( const uint8_t* bytes, int64_t size, const char* layer, picture& out, stock::text& why );

}