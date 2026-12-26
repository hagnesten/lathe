#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "image/picture/picture.h"
#include "image/aseprite/reading/reading.h"
#include "image/atlas/atlas.h"

#define DECODING_MARK '#'
#define DECODING_PAGES_MOST 256
#define DECODING_GRID_MOST 4096
#define DECODING_FILE_MOST 1073741824ll

namespace image {

	enum class decoding_kind : uint8_t {

		UNKNOWN,
		PNG,
		JPEG,
		BMP,
		HDR,
		ASEPRITE,
		GIF,
		EXR,
		WEBP,
		DDS,
		KTX,
		BASIS,
		PSD,
		TIFF,
		IFF,
		SVG

	};

	struct decoding_part {

		stock::text key;
		stock::text value;

	};

	struct decoding_file {

		stock::text path;
		stock::list < uint8_t > bytes;

	};

	decoding_kind decoding_sniff ( const uint8_t* bytes, int64_t size );

	bool decoding_moves ( const uint8_t* bytes, int64_t size );

	bool decoding_split ( const stock::text& path, stock::text& file, stock::text& part );

	bool decoding_part_read ( const char* part, decoding_part& out, stock::text& why );

	stock::text decoding_side ( const stock::text& file, const stock::text& part );

	void decoding_wanted ( const stock::text& file, const stock::text& part, const stock::list < decoding_file >& held, stock::list < stock::text >& out );

	void decoding_want ( const stock::text& file, const stock::list < decoding_file >& held, const stock::text& path, stock::list < stock::text >& out );

	const decoding_file* decoding_held ( const stock::list < decoding_file >& held, const stock::text& path );

	bool decoding_read ( const uint8_t* bytes, int64_t size, const char* part, picture& out, stock::text& why, const stock::list < decoding_file >* held = nullptr );

	bool decoding_page ( const decoding_file& file, stock::list < picture >& sheets, stock::text& why );

	bool decoding_pages ( const picture& from, const stock::list < decoding_file >& held, atlas& cuts, stock::list < picture >& sheets, stock::text& why );

	bool decoding_atlas ( const picture& from, const char* value, const stock::list < decoding_file >* held, picture& out, stock::text& why );

	bool decoding_frames ( const uint8_t* bytes, int64_t size, aseprite_file& out, stock::text& why );

	bool decoding_sheet ( const uint8_t* bytes, int64_t size, const decoding_part& part, picture& out, stock::text& why );

	typedef status ( *decoding_reader ) ( const uint8_t* bytes, int64_t size, picture& into );

	bool decoding_plain ( const uint8_t* bytes, int64_t size, picture& out, stock::text& why );

	bool decoding_numbers ( const char* letters, int32_t* out, int32_t most, int32_t& count );

	bool decoding_rect ( const picture& from, const char* value, picture& out, stock::text& why );

	bool decoding_grid ( const picture& from, const char* value, picture& out, stock::text& why );

}