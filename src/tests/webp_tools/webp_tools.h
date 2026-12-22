#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

namespace tests {

	struct webp_bits {

		stock::list < uint8_t > bytes;
		int32_t at = 0;

		void put ( uint32_t value, int32_t count );

		void one_symbol ( int32_t symbol );

		void four_symbols ( int32_t total, const int32_t* symbols );

		void every_byte ( int32_t symbols );

		void every_channel ( );

		void pixel ( uint32_t color );

	};

	struct webp_coins {

		stock::list < uint8_t > bytes;
		uint32_t bottom = 0;
		uint32_t range = 255;
		int32_t bits = 24;

		void put ( bool set, int32_t odds );

		void number ( uint32_t value, int32_t count );

		void carry ( );

		void finish ( );

	};

	void webp_chunk_put ( stock::list < uint8_t >& into, const char* kind, const stock::list < uint8_t >& body );

	void webp_file ( const stock::list < uint8_t >& chunks, stock::list < uint8_t >& into );

	void webp_lossless_head ( webp_bits& into, int32_t width, int32_t height );

	void webp_plain ( int32_t width, int32_t height, const uint32_t* colors, stock::list < uint8_t >& into );

	void webp_lossy_head ( webp_coins& into, int32_t level, int32_t step );

	void webp_lossy_body ( int32_t width, int32_t height, webp_coins& head, webp_coins& tokens, stock::list < uint8_t >& into );

	void webp_put_three ( stock::list < uint8_t >& into, int32_t value );

	void webp_canvas ( int32_t width, int32_t height, int32_t flags, stock::list < uint8_t >& into );

	void webp_moment ( const int32_t place [ 4 ], int32_t time, int32_t flags, const uint32_t* colors, stock::list < uint8_t >& into );

}