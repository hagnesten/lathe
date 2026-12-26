#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "image/blending/blending.h"
#include "image/inks/inks.h"

#define PSD_HEAD 26
#define PSD_SIDE_MOST 30000
#define PSB_SIDE_MOST 300000
#define PSD_PIXELS_MOST 67108864ll
#define PSD_CHANNELS_MOST 56
#define PSD_LAYERS_MOST 8192
#define PSD_RESOURCE_VERSION 1057
#define PSD_RESOURCE_TRANSPARENT 1047
#define PSD_RESOURCE_PROFILE 1039
#define PSD_RESOURCE_CHANNELS 1077
#define PSD_RESOURCE_CHANNELS_OLD 1007
#define PSD_CHANNEL_SPOT 2
#define PSD_MODE_BITMAP 0
#define PSD_MODE_GRAY 1
#define PSD_MODE_INDEXED 2
#define PSD_MODE_RGB 3
#define PSD_MODE_CMYK 4
#define PSD_MODE_DUOTONE 8
#define PSD_MODE_LAB 9
#define PSD_COLORS_MOST 4
#define PSD_ALPHA ( -1 )
#define PSD_MASK ( -2 )
#define PSD_MASK_OFF 2u
#define PSD_MASK_DRAWN 8u
#define PSD_MASK_TUNED 16u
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

	struct psd_mask {

		bool given = false;
		bool off = false;
		int32_t top = 0;
		int32_t left = 0;
		int32_t bottom = 0;
		int32_t right = 0;
		uint8_t outside = 0;
		uint8_t density = 255;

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
		uint8_t fill = 255;
		uint8_t clipping = 0;
		uint8_t flags = 0;
		int32_t section = PSD_SECTION_NONE;
		int32_t parent = -1;
		int32_t id = -1;
		psd_mask mask;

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
		uint64_t spots = 0;
		inks_profile inks;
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

	void psd_spots ( const uint8_t* at, int64_t size, int32_t row, psd_file& out );

	bool psd_layer_info ( psd_reader& in, int64_t end, psd_file& out, stock::text& why );

	bool psd_layer_record ( psd_reader& in, psd_file& out, psd_layer& made, stock::text& why );

	void psd_layer_mask ( psd_reader& in, int64_t size, psd_mask& out );

	bool psd_blocks ( psd_reader& in, int64_t end, bool top, psd_file& out, psd_layer* layer, stock::text& why );

	bool psd_block_eight ( const uint8_t* key );

	void psd_unicode_name ( psd_reader& in, int64_t end, stock::text& out );

	int32_t psd_colors ( const psd_file& file );

	bool psd_empty ( const psd_layer& layer );

	bool psd_folder ( const psd_layer& layer );

	int32_t psd_base ( const psd_file& file, int32_t layer );

	float psd_strength ( const psd_file& file, int32_t layer );

	void psd_settle ( psd_file& out );

	bool psd_shown ( const psd_file& file, int32_t layer );

	bool psd_pixel_layer ( const psd_layer& layer );

	int32_t psd_layer_named ( const psd_file& file, const char* name );

}