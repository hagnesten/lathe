#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"

#define BASIS_HEADER 20
#define BASIS_IMAGE 20
#define BASIS_CODE_MOST 16
#define BASIS_LENGTH_CODES 21
#define BASIS_RUN_LEAST 3
#define BASIS_RUN_LONG 63
#define BASIS_AGAIN 256
#define BASIS_MOVING 2

namespace image {

	struct basis_bits {

		const uint8_t* data = nullptr;
		int64_t size = 0;
		int64_t at = 0;

		uint32_t take ( int32_t count );

		uint32_t take_long ( int32_t bits );

		bool spent ( ) const;

	};

	struct basis_codes {

		int32_t counts [ BASIS_CODE_MOST + 1 ] = { };
		stock::list < uint16_t > symbols;

		int32_t take ( basis_bits& from ) const;

	};

	struct basis_end {

		uint8_t color [ 3 ] = { 0, 0, 0 };
		uint8_t table = 0;

	};

	struct basis_books {

		stock::list < basis_end > ends;
		stock::list < uint32_t > picks;
		basis_codes guesses;
		basis_codes steps;
		basis_codes chosen;
		basis_codes runs;
		int32_t recent = 0;

	};

	struct basis_recent {

		stock::list < int32_t > held;
		int32_t next = 0;

		void add ( int32_t value );

		int32_t use ( int32_t at );

	};

	struct basis_before {

		stock::list < int32_t > ends;
		stock::list < int32_t > picks;

	};

	bool basis_codes_make ( const stock::list < uint8_t >& lengths, basis_codes& out );

	bool basis_codes_read ( basis_bits& from, basis_codes& out );

	bool basis_ends_read ( const uint8_t* data, int64_t size, int32_t count, basis_books& out );

	bool basis_picks_read ( const uint8_t* data, int64_t size, int32_t count, basis_books& out );

	bool basis_tables_read ( const uint8_t* data, int64_t size, basis_books& out );

	void basis_block ( const basis_end& ends, uint32_t picks, uint8_t* rgb );

	bool basis_slice ( const uint8_t* data, int64_t size, const basis_books& books, bool alpha, bool moving, basis_before& before, picture& into );

	status basis_open ( const uint8_t* shared, int64_t shared_size, int64_t images, basis_books& books );

	status basis_image ( const uint8_t* told, const uint8_t* level, int64_t level_size, const basis_books& books, basis_before before [ 2 ], int32_t width, int32_t height, picture& into );

}