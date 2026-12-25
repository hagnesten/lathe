#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/lines/lines.h"
#include "stock/formats/scanning/scanning.h"

#define CAPTIONS_VERSION 1
#define CAPTIONS_EXTENSION ".captions"
#define CAPTIONS_LINES_MOST 4096
#define CAPTIONS_START_MOST 36000.0f
#define CAPTIONS_SECONDS_MOST 60.0f

namespace sound {

	struct caption_line {

		stock::text key;
		stock::text speaker;
		float start = 0.0f;
		float seconds = 0.0f;
		bool spoken = true;

	};

	struct caption_file {

		stock::list < caption_line > lines;

	};

	bool captions_known ( const stock::text& path );

	stock::text captions_beside ( const stock::text& sound );

	bool captions_read ( const char* letters, int32_t size, caption_file& out, stock::text& why );

	bool captions_read_line ( stock::lines_scan& reader, caption_file& out );

	stock::text captions_text ( const caption_file& made );

}