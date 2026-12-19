#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sound/formats/vorbis/bits/bits.h"

#define BOOKS_SYNC 0x564342u
#define BOOKS_ENTRIES_MOST 1048576
#define BOOKS_VALUES_MOST 16777216
#define BOOKS_LENGTH_MOST 32

namespace sound {

	struct vorbis_book {

		int32_t dimensions = 0;
		int32_t entries = 0;
		int32_t lookup = 0;
		int32_t used = 0;
		stock::list < uint8_t > lengths;
		stock::list < uint32_t > words;
		stock::list < int32_t > tree;
		stock::list < float > vectors;

	};

	bool books_read ( vorbis_bits& from, vorbis_book& out, stock::text& why );

	bool books_words ( vorbis_book& book, stock::text& why );

	bool books_tree ( vorbis_book& book, stock::text& why );

	int32_t books_lookup1 ( int32_t entries, int32_t dimensions );

	int32_t books_decode ( const vorbis_book& book, vorbis_bits& from );

	const float* books_vector ( const vorbis_book& book, int32_t entry );

}