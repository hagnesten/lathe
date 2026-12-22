#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/names/names.h"
#include "stock/strings/text/text.h"

#define FINISHING_STICKERS 4
#define FINISHING_LETTERS_MOST 2048
#define FINISHING_FIRST 6
#define FINISHING_PARTS ( FINISHING_FIRST + FINISHING_STICKERS * 6 )
#define FINISHING_STEPS 1024.0f
#define FINISHING_DETAIL 1024
#define FINISHING_DETAIL_LEAST 64
#define FINISHING_DETAIL_MOST 4096

namespace models {

	struct finishing_sticker {

		stock::name picture;
		float place [ 4 ] = { 0.5f, 0.5f, 0.25f, 0.0f };
		float scrape = 0.0f;

	};

	struct finishing {

		stock::name material;
		stock::name paint;
		float wear = 0.0f;
		int32_t seed = 0;
		int32_t detail = FINISHING_DETAIL;
		float sticker_rough = 0.35f;
		finishing_sticker stickers [ FINISHING_STICKERS ];

	};

	struct finishing_line {

		char letters [ FINISHING_LETTERS_MOST ];
		int32_t size = 0;
		bool full = false;

	};

	void finishing_add ( finishing_line& line, const char* letters, int32_t size );

	void finishing_step ( finishing_line& line, int32_t value );

	int32_t finishing_steps ( float value );

	stock::name finishing_name ( const finishing& from );

	bool finishing_is ( stock::name path );

	bool finishing_read ( stock::name path, finishing& out );

	int32_t finishing_number ( const stock::text& from );

}