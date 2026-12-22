#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sound/sources/stream/stream.h"
#include "sound/speech/listening/listening.h"

#define LINE_ROOM 32
#define LINE_HOLD_LEAST 2
#define LINE_HOLD_MOST 8
#define LINE_EXTRA 6
#define LINE_AHEAD 960
#define LINE_DRY 480
#define LINE_QUIET 0.003f

namespace sound {

	struct line_frame {

		bool here = false;
		stock::list < uint8_t > bytes;

	};

	struct speech_line {

		listener ear;
		stream_source out;
		line_frame waiting [ LINE_ROOM ];
		int32_t held = 0;
		int32_t hold = LINE_HOLD_LEAST;
		int32_t owed = 0;
		uint32_t next = 0;
		int64_t since = 0;
		bool going = false;
		bool late = false;
		float loud = 0.0f;
		int64_t missed = 0;

	};

	bool line_open ( speech_line& of );

	void line_take ( speech_line& of, uint32_t number, const stock::list < uint8_t >& bytes, int64_t now );

	void line_fill ( speech_line& of, int64_t now );

	void line_skip ( speech_line& of );

	bool line_speaking ( const speech_line& of );

}