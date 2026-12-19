#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "image/blending/blending.h"

#define PSD_HEAD 26
#define PSD_SIDE_MOST 30000
#define PSB_SIDE_MOST 300000
#define PSD_PIXELS_MOST 67108864ll
#define PSD_CHANNELS_MOST 56
#define PSD_LAYERS_MOST 8192
#define PSD_RESOURCE_VERSION 1057
#define PSD_RESOURCE_TRANSPARENT 1047
#define PSD_MODE_GRAY 1
#define PSD_MODE_INDEXED 2
#define PSD_MODE_RGB 3
#define PSD_RAW 0
#define PSD_RLE 1
#define PSD_ZIP 2
#define PSD_ZIP_PREDICTED 3
#define PSD_FLAG_HIDDEN 2u
#define PSD_SECTION_NONE 0
#define PSD_SECTION_OPEN 1
#define PSD_SECTION_CLOSED 2
#define PSD_SECTION_END 3

namespace image {

	struct psd_channel {

		int16_t id = 0;
		int64_t at = 0;
		int64_t length = 0;

	};

	struct psd_layer {

		stock::text name;
		int32_t top = 0;
		int32_t left = 0;
		int32_t bottom = 0;
		int32_t right = 0;
		stock::list < psd_channel > channels;
		blend_mode blend = blend_mode::NORMAL;
		uint8_t opacity = 255;
		uint8_t clipping = 0;
		uint8_t flags = 0;
		int32_t section = PSD_SECTION_NONE;
		int32_t parent = -1;
		int32_t id = -1;

	};

	struct psd_file {

		int32_t version = 1;
		int32_t channels = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t depth = 8;
		int32_t mode = PSD_MODE_RGB;
		uint8_t palette [ 256 ] [ 3 ] = { };
		int32_t transparent = -1;
		bool merged_real = true;
		bool merged_alpha = false;
		stock::list < psd_layer > layers;
		int64_t merged_at = 0;
		int64_t end = 0;

	};

	struct psd_reader {

		const uint8_t* bytes = nullptr;
		int64_t at = 0;
		int64_t end = 0;
		bool short_read = false;
		bool wide = false;

		uint8_t byte ( );

		uint16_t word ( );

		uint32_t dword ( );

		uint64_t qword ( );

		uint64_t length ( );

		bool has ( int64_t amount ) const;

		void skip ( int64_t amount );

		bool key ( const char* name ) const;

	};

	bool psd_is ( const uint8_t* bytes, int64_t size );

	bool psd_fail ( int64_t at, const char* what, stock::text& why );

	blend_mode psd_blend ( const uint8_t* key );

	bool psd_read ( const uint8_t* bytes, int64_t size, psd_file& out, stock::text& why );

	bool psd_resources ( psd_reader& in, int64_t end, psd_file& out, stock::text& why );

	bool psd_layer_info ( psd_reader& in, int64_t end, psd_file& out, stock::text& why );

	bool psd_layer_record ( psd_reader& in, psd_file& out, psd_layer& made, stock::text& why );

	bool psd_blocks ( psd_reader& in, int64_t end, bool top, psd_file& out, psd_layer* layer, stock::text& why );

	bool psd_block_eight ( const uint8_t* key );

	void psd_unicode_name ( psd_reader& in, int64_t end, stock::text& out );

	void psd_settle ( psd_file& out );

	bool psd_shown ( const psd_file& file, int32_t layer );

	bool psd_pixel_layer ( const psd_layer& layer );

	int32_t psd_layer_named ( const psd_file& file, const char* name );

}