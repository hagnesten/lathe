#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define ASEPRITE_HEAD 128
#define ASEPRITE_FRAME_HEAD 16
#define ASEPRITE_CHUNK_HEAD 6
#define ASEPRITE_MAGIC 0xA5E0u
#define ASEPRITE_FRAME_MAGIC 0xF1FAu
#define ASEPRITE_SIDE_MOST 16384
#define ASEPRITE_PIXELS_MOST 16777216ll
#define ASEPRITE_FRAMES_MOST 4096
#define ASEPRITE_LAYERS_MOST 4096
#define ASEPRITE_CHUNKS_MOST 1048576
#define ASEPRITE_BYTES_MOST 536870912ll
#define ASEPRITE_TILES_MOST 65536
#define ASEPRITE_LAYER_VISIBLE 1u
#define ASEPRITE_LAYER_BACKGROUND 8u
#define ASEPRITE_LAYER_REFERENCE 64u
#define ASEPRITE_OPACITY_VALID 1u
#define ASEPRITE_GROUP_OPACITY_VALID 2u
#define ASEPRITE_LAYER_UUID 4u
#define ASEPRITE_KIND_IMAGE 0
#define ASEPRITE_KIND_GROUP 1
#define ASEPRITE_KIND_TILEMAP 2
#define ASEPRITE_FORWARD 0
#define ASEPRITE_REVERSE 1
#define ASEPRITE_PING_PONG 2
#define ASEPRITE_PING_PONG_REVERSE 3
#define ASEPRITE_SLICE_NINE 1u
#define ASEPRITE_SLICE_PIVOT 2u
#define ASEPRITE_CHUNK_OLD_PALETTE 0x0004
#define ASEPRITE_CHUNK_OLD_PALETTE_SMALL 0x0011
#define ASEPRITE_CHUNK_LAYER 0x2004
#define ASEPRITE_CHUNK_CEL 0x2005
#define ASEPRITE_CHUNK_CEL_EXTRA 0x2006
#define ASEPRITE_CHUNK_PROFILE 0x2007
#define ASEPRITE_CHUNK_FILES 0x2008
#define ASEPRITE_CHUNK_MASK 0x2016
#define ASEPRITE_CHUNK_PATH 0x2017
#define ASEPRITE_CHUNK_TAGS 0x2018
#define ASEPRITE_CHUNK_PALETTE 0x2019
#define ASEPRITE_CHUNK_USER 0x2020
#define ASEPRITE_CHUNK_SLICE 0x2022
#define ASEPRITE_CHUNK_TILESET 0x2023

namespace image {

	enum class aseprite_cel_kind : uint8_t {

		RAW,
		LINKED,
		COMPRESSED,
		TILEMAP

	};

	enum class aseprite_target : uint8_t {

		SPRITE,
		LAYER,
		CEL,
		TAG,
		SLICE,
		TILESET,
		NOTHING

	};

	struct aseprite_user {

		stock::text text;
		bool colored = false;
		uint8_t color [ 4 ] = { 0, 0, 0, 0 };

	};

	struct aseprite_layer {

		stock::text name;
		uint16_t flags = 0;
		uint16_t kind = ASEPRITE_KIND_IMAGE;
		uint16_t level = 0;
		uint16_t blend = 0;
		uint8_t opacity = 255;
		int32_t parent = -1;
		uint32_t tileset = 0;
		aseprite_user user;

	};

	struct aseprite_cel {

		int32_t layer = 0;
		int32_t frame = 0;
		int32_t x = 0;
		int32_t y = 0;
		uint8_t opacity = 255;
		int32_t z = 0;
		aseprite_cel_kind kind = aseprite_cel_kind::RAW;
		int32_t width = 0;
		int32_t height = 0;
		int32_t linked = -1;
		stock::list < uint8_t > data;
		int32_t tile_bits = 32;
		uint32_t tile_mask = 0;
		uint32_t flip_x = 0;
		uint32_t flip_y = 0;
		uint32_t flip_diagonal = 0;
		aseprite_user user;

	};

	struct aseprite_frame {

		int32_t duration = 100;
		int32_t first_cel = 0;
		int32_t cel_count = 0;

	};

	struct aseprite_tag {

		stock::text name;
		int32_t from = 0;
		int32_t to = 0;
		uint8_t direction = ASEPRITE_FORWARD;
		int32_t repeat = 0;
		uint8_t color [ 3 ] = { 0, 0, 0 };
		aseprite_user user;

	};

	struct aseprite_slice_key {

		int32_t frame = 0;
		int32_t x = 0;
		int32_t y = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t center [ 4 ] = { 0, 0, 0, 0 };
		int32_t pivot [ 2 ] = { 0, 0 };

	};

	struct aseprite_slice {

		stock::text name;
		uint32_t flags = 0;
		stock::list < aseprite_slice_key > keys;
		aseprite_user user;

	};

	struct aseprite_tileset {

		uint32_t id = 0;
		uint32_t flags = 0;
		int32_t count = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t base = 1;
		stock::text name;
		stock::list < uint8_t > data;
		aseprite_user user;

	};

	struct aseprite_file {

		int32_t width = 0;
		int32_t height = 0;
		int32_t depth = 32;
		uint32_t flags = 0;
		int32_t transparent = 0;
		int32_t colors = 0;
		int32_t pixel_width = 1;
		int32_t pixel_height = 1;
		double pivot [ 2 ] = { 0.5, 0.5 };
		stock::list < aseprite_frame > frames;
		stock::list < aseprite_layer > layers;
		stock::list < aseprite_cel > cels;
		uint8_t palette [ 256 ] [ 4 ] = { };
		int32_t palette_count = 0;
		stock::list < aseprite_tag > tags;
		stock::list < aseprite_slice > slices;
		stock::list < aseprite_tileset > tilesets;
		aseprite_user user;

	};

	struct aseprite_reader {

		const uint8_t* bytes = nullptr;
		int64_t at = 0;
		int64_t end = 0;
		bool short_read = false;

		uint8_t byte ( );

		uint16_t word ( );

		int16_t short_word ( );

		uint32_t dword ( );

		int32_t long_word ( );

		stock::text string ( );

		void skip ( int64_t amount );

		bool has ( int64_t amount ) const;

	};

	struct aseprite_run {

		aseprite_file* out = nullptr;
		int64_t inflated = 0;
		aseprite_target target = aseprite_target::SPRITE;
		int32_t target_index = -1;
		int32_t frame = 0;
		bool fresh_palette = false;
		uint8_t old_palette [ 256 ] [ 4 ] = { };
		int32_t old_count = 0;

	};

	bool aseprite_is ( const uint8_t* bytes, int64_t size );

	bool aseprite_fail ( int64_t at, const char* what, stock::text& why );

	bool aseprite_read ( const uint8_t* bytes, int64_t size, aseprite_file& out, stock::text& why );

	bool aseprite_chunk ( aseprite_run& run, uint16_t kind, aseprite_reader& in, stock::text& why );

	bool aseprite_layer_chunk ( aseprite_run& run, aseprite_reader& in, stock::text& why );

	bool aseprite_cel_chunk ( aseprite_run& run, aseprite_reader& in, stock::text& why );

	bool aseprite_pixels ( aseprite_run& run, aseprite_reader& in, int64_t expected, bool packed, stock::list < uint8_t >& out, stock::text& why );

	bool aseprite_old_palette ( aseprite_run& run, aseprite_reader& in, bool small, stock::text& why );

	bool aseprite_palette_chunk ( aseprite_run& run, aseprite_reader& in, stock::text& why );

	bool aseprite_tags_chunk ( aseprite_run& run, aseprite_reader& in, stock::text& why );

	bool aseprite_user_chunk ( aseprite_run& run, aseprite_reader& in, stock::text& why );

	bool aseprite_slice_chunk ( aseprite_run& run, aseprite_reader& in, stock::text& why );

	bool aseprite_tileset_chunk ( aseprite_run& run, aseprite_reader& in, stock::text& why );

	bool aseprite_settle ( aseprite_file& file, stock::text& why );

	int32_t aseprite_pixel_bytes ( int32_t depth );

	const aseprite_cel* aseprite_cel_at ( const aseprite_file& file, int32_t layer, int32_t frame );

}