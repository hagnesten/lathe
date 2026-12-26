#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sound/formats/opus/making/making.h"
#include "sound/formats/opus/reading/reading.h"
#include "sound/sources/clip/clip.h"

#define OPUS_WRITING_PAGE 50

namespace sound {

	struct opus_writing {

		const clip* from = nullptr;
		clip turned;
		opus_layout layout;
		int32_t end = OPUS_BANDS;
		opus_music_plans plans;
		opus_judge judge;
		stock::list < opus_maker > makers;

	};

	bool opus_write_start ( opus_writing& at, const clip& from );

	void opus_write_open ( opus_writing& at );

	void opus_write_heads ( const opus_writing& at, int32_t rate, stock::list < uint8_t > ( &heads ) [ 2 ] );

	void opus_write_part ( const opus_writing& at, int32_t stream, const uint8_t* bytes, int32_t size, stock::list < uint8_t >& packet );

	bool opus_write ( const clip& from, int32_t rate, stock::list < uint8_t >& out );

}