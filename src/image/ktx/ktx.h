#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "image/aseprite/reading/reading.h"
#include "image/basis/basis.h"
#include "image/picture/picture.h"
#include "image/texels/texels.h"

#define KTX_HEADER 80
#define KTX_LEVEL 24
#define KTX_ASTC_FIRST 157
#define KTX_ASTC_SHAPES 14
#define KTX_ASTC_HALVES_FIRST 1000066000
#define KTX_MODEL_ETC1S 163
#define KTX_MODEL_UASTC 166
#define KTX_UASTC_GRAY_ALPHA 5
#define KTX_UASTC_TWO 6
#define KTX_FACTS_SAMPLES 28
#define KTX_FACTS_SAMPLE 16
#define KTX_LEVELS_MOST 32
#define KTX_MOVING "KTXanimData"
#define KTX_MOVING_SIZE 12
#define KTX_FRAME_USUAL 100
#define KTX_FRAME_MOST 3600000

namespace image {

	enum class ktx_packing : uint32_t {

		NONE,
		BASIS,
		ZSTANDARD,
		ZLIB

	};

	struct ktx_opened {

		int32_t width = 0;
		int32_t height = 0;
		ktx_packing packing = ktx_packing::NONE;
		texel_form form;
		int32_t model = 0;
		int32_t channel = 0;
		bool premultiplied = false;
		bool bottom_first = false;
		const uint8_t* level = nullptr;
		int64_t given = 0;
		const uint8_t* shared = nullptr;
		stock::list < uint8_t > loose;
		basis_books books;
		basis_before before [ 2 ];

	};

	bool ktx_is ( const uint8_t* data, int64_t size );

	texel_form ktx_numbered ( uint32_t number );

	int64_t ktx_images ( const uint8_t* data );

	void ktx_two_channels ( picture& of, int32_t first, int32_t second );

	const uint8_t* ktx_pair ( const uint8_t* data, int64_t size, const char* name, int64_t& length );

	void ktx_turn_over ( picture& of );

	status ktx_open ( const uint8_t* data, int64_t size, ktx_opened& out );

	status ktx_layer ( ktx_opened& from, int32_t layer, int32_t layers, picture& into );

	status ktx_read ( const uint8_t* data, int64_t size, picture& into );

	bool ktx_moves ( const uint8_t* data, int64_t size );

	bool ktx_frames_start ( int32_t width, int32_t height, int64_t frames, aseprite_file& out, stock::text& why );

	bool ktx_frames_add ( const picture& made, int64_t lasts, aseprite_file& out, stock::text& why );

	bool ktx_frames ( const uint8_t* data, int64_t size, aseprite_file& out, stock::text& why );

}