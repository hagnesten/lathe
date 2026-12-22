#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/exr/reading/reading.h"

namespace tests {

	struct exr_paper {

		int32_t data [ 4 ] = { 0, 0, 0, 0 };
		int32_t shown [ 4 ] = { 0, 0, 0, 0 };
		const char* const* names = nullptr;
		const image::exr_sample* kinds = nullptr;
		int32_t channels = 0;
		image::exr_packing packing = image::exr_packing::NONE;
		int32_t tile = 0;
		bool levels = false;

	};

	uint32_t exr_value ( int32_t channel, int32_t x, int32_t y, image::exr_sample kind );

	void exr_put_text ( stock::list < uint8_t >& into, const char* text );

	void exr_put_field ( stock::list < uint8_t >& into, const char* name, const char* kind, int32_t size );

	void exr_put_header ( stock::list < uint8_t >& into, const exr_paper& paper, const char* part, int32_t chunks );

	void exr_put_part ( stock::list < uint8_t >& into, const exr_paper& paper, int32_t part, int32_t table, int32_t chunks );

	int32_t exr_paper_chunks ( const exr_paper& paper );

	void exr_write ( const exr_paper& paper, stock::list < uint8_t >& into );

	void exr_pack ( const exr_paper& paper, const int32_t box [ 4 ], stock::list < uint8_t >& into );

	void exr_pack_split ( const stock::list < uint8_t >& raw, stock::list < uint8_t >& into );

	void exr_pack_differences ( const exr_paper& paper, const int32_t box [ 4 ], stock::list < uint8_t >& into );

	void exr_pack_waves ( const exr_paper& paper, const int32_t box [ 4 ], stock::list < uint8_t >& into );

	void exr_wave ( uint16_t* values, int32_t wide, int32_t across, int32_t high, int32_t down, bool small );

	void exr_wave_pair ( uint16_t& first, uint16_t& second, bool small );

	void exr_pack_symbols ( const stock::list < uint16_t >& values, stock::list < uint8_t >& into );

	void exr_put_bits ( stock::list < uint8_t >& into, int64_t& at, uint32_t value, int32_t count );

}