#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "jobs/pool/pool.h"

#define JPEG_WRITING_BLOCKS 6
#define JPEG_WRITING_CODES 256

namespace image {

	struct jpeg_code_kind {

		uint8_t counts [ 16 ] = { };
		uint8_t values [ 162 ] = { };
		int32_t used = 0;

	};

	struct jpeg_codes {

		uint16_t bits [ JPEG_WRITING_CODES ] = { };
		uint8_t sizes [ JPEG_WRITING_CODES ] = { };

	};

	struct jpeg_writer {

		const uint8_t* pixels = nullptr;
		int32_t width = 0;
		int32_t height = 0;
		uint8_t steps [ 2 ] [ 64 ] = { };
		float shares [ 2 ] [ 64 ] = { };
		float basis [ 64 ] = { };
		jpeg_codes even [ 2 ];
		jpeg_codes wave [ 2 ];

	};

	struct jpeg_bits_out {

		stock::list < uint8_t > bytes;
		uint32_t held = 0;
		int32_t count = 0;

	};

	extern const uint8_t jpeg_steps [ 2 ] [ 64 ];

	extern const jpeg_code_kind jpeg_even_codes [ 2 ];

	extern const jpeg_code_kind jpeg_wave_codes [ 2 ];

	bool jpeg_write ( const uint8_t* rgba, int32_t width, int32_t height, int32_t quality, jobs::pool& on, stock::list < uint8_t >& out );

	void jpeg_code_build ( const jpeg_code_kind& from, jpeg_codes& out );

	void jpeg_write_head ( const jpeg_writer& of, stock::list < uint8_t >& out );

	void jpeg_write_codes ( const jpeg_code_kind& from, uint8_t name, stock::list < uint8_t >& out );

	void jpeg_write_row ( const jpeg_writer& of, int32_t row, jpeg_bits_out& out );

	void jpeg_colors ( const jpeg_writer& of, int32_t left, int32_t top, float blocks [ JPEG_WRITING_BLOCKS ] [ 64 ] );

	void jpeg_forward ( const float* basis, const float* samples, float* out );

	void jpeg_write_block ( const jpeg_writer& of, int32_t kind, const float* samples, int32_t& previous, jpeg_bits_out& out );

	void jpeg_put ( jpeg_bits_out& out, uint32_t bits, int32_t count );

	void jpeg_put_value ( jpeg_bits_out& out, const jpeg_codes& codes, int32_t zeros, int32_t value );

}