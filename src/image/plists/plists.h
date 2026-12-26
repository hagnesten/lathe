#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

#define PLISTS_MARK 8
#define PLISTS_END 32
#define PLISTS_DEPTH_MOST 32
#define PLISTS_THINGS_MOST 1048576
#define PLISTS_LETTERS_MOST 67108864

namespace image {

	struct plist_reader {

		const uint8_t* data = nullptr;
		int64_t size = 0;
		int64_t places = 0;
		int64_t count = 0;
		int32_t place_bytes = 0;
		int32_t name_bytes = 0;
		int32_t things = 0;
		int64_t letters = 0;
		stock::writer out;

		uint64_t number ( int64_t at, int32_t bytes ) const;

		bool amount ( int64_t& at, int64_t& out ) const;

	};

	bool plists_is ( const uint8_t* data, int64_t size );

	void plists_letter ( plist_reader& from, uint32_t code );

	bool plists_words ( plist_reader& from, int64_t at, int64_t length, bool wide );

	bool plists_thing ( plist_reader& from, uint64_t which, int32_t depth, bool named );

	bool plists_group ( plist_reader& from, int64_t at, int64_t length, bool pairs, int32_t depth );

	bool plists_write ( const uint8_t* data, int64_t size, stock::text& out );

}