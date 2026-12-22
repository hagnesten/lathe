#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sound/formats/vorbis/books/books.h"

#define SINK_SHAPE_LONGEST 24

namespace sound {

	struct vorbis_sink {

		stock::list < uint8_t > bytes;
		int32_t bit = 0;

	};

	struct vorbis_branch {

		uint64_t weight = 0;
		int32_t left = -1;
		int32_t right = -1;
		int32_t entry = -1;

	};

	void sink_put ( vorbis_sink& to, uint32_t value, int32_t count );

	void sink_word ( vorbis_sink& to, const char* letters, int32_t count );

	uint32_t sink_float ( int32_t whole );

	void sink_symbol ( vorbis_sink& to, const vorbis_book& book, int32_t entry );

	void sink_shape ( vorbis_book& book, const stock::list < uint32_t >& counts );

	void sink_sift ( stock::list < int32_t >& heap, const stock::list < vorbis_branch >& tree, int32_t at );

	int32_t sink_least ( stock::list < int32_t >& heap, const stock::list < vorbis_branch >& tree );

	int32_t sink_lengths ( vorbis_book& book, const stock::list < uint32_t >& counts, int32_t flatten );

	void sink_book ( vorbis_sink& to, const vorbis_book& book, int32_t most, int32_t step );

}