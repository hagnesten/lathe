#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"

#define QUICK_HEAD 86
#define QUICK_COLORS 256
#define QUICK_CUBE 215
#define QUICK_RAMP 10
#define QUICK_PATHS 256
#define QUICK_GRAY 32
#define QUICK_BOOKS 256
#define QUICK_BLOCK 4
#define QUICK_MOST_PIXELS 67108864ll

namespace image {

	struct quick_letter {

		uint8_t light [ 4 ] = { };
		int8_t u = 0;
		int8_t v = 0;

	};

	struct quick_books {

		quick_letter fine [ QUICK_BOOKS ];
		quick_letter broad [ QUICK_BOOKS ];

	};

	struct quick_paths {

		uint8_t colors [ QUICK_PATHS ] [ 8 ] = { };
		int32_t next = 0;

	};

	struct quick_file {

		const uint8_t* data = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		bool broken = false;
		int32_t width = 0;
		int32_t height = 0;
		int32_t depth = 0;
		uint8_t colors [ QUICK_COLORS * 3 ] = { };

		const uint8_t* take ( int64_t bytes );

		int32_t byte ( );

		int32_t word ( );

	};

	extern const uint32_t quick_sixteen [ 16 ];

	void quick_colors ( const uint8_t* head, int64_t size, quick_file& out );

	void quick_five ( int32_t value, uint8_t out [ 3 ] );

	void quick_pixel ( const quick_file& file, const uint8_t* from, int32_t x, uint8_t out [ 3 ] );

	void quick_block ( const quick_file& file, picture& into, int32_t which, const uint8_t colors [ 16 ] );

	status quick_raw ( quick_file& file, picture& into );

	status quick_rle ( quick_file& file, picture& into );

	status quick_planes ( quick_file& file, picture& into );

	status quick_rpza ( quick_file& file, picture& into );

	status quick_smc ( quick_file& file, picture& into );

	status quick_cinepak ( quick_file& file, picture& into );

	bool quick_cinepak_book ( quick_file& file, int32_t kind, int64_t end, quick_letter book [ QUICK_BOOKS ] );

	bool quick_cinepak_strip ( quick_file& file, int32_t kind, int64_t end, const quick_books& books, int32_t top, int32_t bottom, int32_t right, picture& into );

	void quick_cinepak_square ( const quick_letter& one, int32_t which, bool broad, int32_t x, int32_t y, picture& into );

	bool quick_known ( const uint8_t* head );

	status quick_read ( const uint8_t* head, int64_t head_size, const uint8_t* data, int64_t size, picture& into );

}