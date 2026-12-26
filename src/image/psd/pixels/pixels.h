#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "image/picture/picture.h"
#include "image/psd/reading/reading.h"

#define PSD_ZIP_MOST 1073741824ll
#define PSD_WHITE_ROOM 2

namespace image {

	bool psd_rows ( const uint8_t* bytes, int64_t at, int64_t end, int32_t compression, int32_t width, int32_t height, int32_t depth, bool wide, const uint8_t* counts, stock::list < uint8_t >& plane, stock::text& why );

	int64_t psd_row_bytes ( int32_t width, int32_t depth );

	void psd_unshuffle ( uint8_t* line, int32_t width, stock::list < uint8_t >& loose );

	bool psd_plane ( const psd_file& file, const uint8_t* bytes, const psd_channel& channel, int32_t width, int32_t height, stock::list < uint8_t >& plane, stock::text& why );

	void psd_narrow ( stock::list < uint8_t >& plane, int32_t depth, bool light );

	void psd_spread_bits ( stock::list < uint8_t >& plane, int32_t width, int32_t height );

	void psd_color ( const psd_file& file, const uint8_t* const* planes, int64_t at, uint8_t* out );

	bool psd_layer_picture ( const psd_file& file, const uint8_t* bytes, int32_t layer, picture& out, stock::text& why );

	bool psd_masked ( const psd_file& file, const uint8_t* bytes, int32_t layer, int32_t left, int32_t top, picture& onto, stock::text& why );

	int32_t psd_merged_alpha ( const psd_file& file );

	bool psd_merged_planes ( const psd_file& file, const uint8_t* bytes, int32_t alpha, stock::list < uint8_t >* planes, stock::text& why );

	bool psd_merged_picture ( const psd_file& file, const uint8_t* bytes, picture& out, stock::text& why );

	bool psd_merged_light ( const psd_file& file, const stock::list < uint8_t >* planes, bool alpha, picture& out, stock::text& why );

	void psd_unwhite ( picture& of );

}