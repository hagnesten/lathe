#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sound/formats/vorbis/bits/bits.h"
#include "sound/formats/vorbis/books/books.h"

#define SETUP_CHANNELS_MOST 255
#define SETUP_FLOOR1_VALUES_MOST 65
#define SETUP_FLOOR1_PARTITIONS_MOST 32
#define SETUP_FLOOR1_CLASSES 16
#define SETUP_SUBMAPS_MOST 16
#define SETUP_COMMENT_MOST 64
#define SETUP_BLOCK_LEAST 64
#define SETUP_BLOCK_MOST 8192

namespace sound {

	struct vorbis_floor {

		int32_t type = 1;
		int32_t order = 0;
		int32_t rate = 0;
		int32_t bark_size = 0;
		int32_t amplitude_bits = 0;
		int32_t amplitude_offset = 0;
		stock::list < int32_t > books;
		stock::list < int32_t > partition_classes;
		int32_t class_dimensions [ SETUP_FLOOR1_CLASSES ] = { };
		int32_t class_subclasses [ SETUP_FLOOR1_CLASSES ] = { };
		int32_t class_masters [ SETUP_FLOOR1_CLASSES ] = { };
		int32_t subclass_books [ SETUP_FLOOR1_CLASSES ] [ 8 ] = { };
		int32_t multiplier = 1;
		stock::list < int32_t > xs;
		stock::list < int32_t > order_by_x;
		stock::list < int32_t > low_neighbors;
		stock::list < int32_t > high_neighbors;

	};

	struct vorbis_residue {

		int32_t type = 0;
		int32_t begin = 0;
		int32_t end = 0;
		int32_t partition_size = 1;
		int32_t classifications = 1;
		int32_t classbook = 0;
		stock::list < int32_t > books;

	};

	struct vorbis_mapping {

		int32_t submaps = 1;
		stock::list < int32_t > magnitudes;
		stock::list < int32_t > angles;
		stock::list < int32_t > mux;
		int32_t floors [ SETUP_SUBMAPS_MOST ] = { };
		int32_t residues [ SETUP_SUBMAPS_MOST ] = { };

	};

	struct vorbis_mode {

		bool long_block = false;
		int32_t mapping = 0;

	};

	struct vorbis_setup {

		int32_t channels = 0;
		int32_t sample_rate = 0;
		int64_t loop_start = 0;
		int64_t loop_end = 0;
		int32_t blocks [ 2 ] = { 0, 0 };
		stock::list < vorbis_book > books;
		stock::list < vorbis_floor > floors;
		stock::list < vorbis_residue > residues;
		stock::list < vorbis_mapping > mappings;
		stock::list < vorbis_mode > modes;

	};

	bool setup_identity ( const uint8_t* bytes, int64_t size, vorbis_setup& out, stock::text& why );

	bool setup_comments ( const uint8_t* bytes, int64_t size, vorbis_setup& out, stock::text& why );

	void setup_loops ( const uint8_t* bytes, int64_t size, int64_t at, vorbis_setup& out );

	bool setup_comment ( const uint8_t* bytes, int32_t size, const char* name, int64_t& out );

	bool setup_read ( const uint8_t* bytes, int64_t size, vorbis_setup& out, stock::text& why );

	bool setup_floor ( vorbis_bits& from, const vorbis_setup& setup, vorbis_floor& out, stock::text& why );

	bool setup_residue ( vorbis_bits& from, const vorbis_setup& setup, vorbis_residue& out, stock::text& why );

	bool setup_mapping ( vorbis_bits& from, const vorbis_setup& setup, vorbis_mapping& out, stock::text& why );

	int32_t setup_channel ( int32_t channels, int32_t index );

	void setup_pairs ( int32_t channels, vorbis_mapping& mapping );

	void setup_floor_order ( vorbis_floor& floor );

}