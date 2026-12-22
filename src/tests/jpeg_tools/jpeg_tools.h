#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"
#include "image/jpeg/jpeg.h"

#define JPEG_TOOLS_SYMBOLS 257
#define JPEG_TOOLS_RUN_MOST 32767
#define JPEG_TOOLS_TABLES 4
#define JPEG_TOOLS_RAW 254
#define JPEG_TOOLS_RESTART 255
#define JPEG_TOOLS_PASSES 10

namespace tests {

	struct jpeg_options {

		int32_t quality = 90;
		bool progressive = false;
		bool full_color = false;
		bool adobe = false;
		int32_t restart = 0;

	};

	struct jpeg_token {

		uint8_t table = 0;
		uint8_t symbol = 0;
		uint8_t count = 0;
		uint32_t bits = 0;

	};

	struct jpeg_plane {

		int32_t wide = 1;
		int32_t high = 1;
		int32_t table = 0;
		int32_t blocks_wide = 0;
		int32_t blocks_high = 0;
		int32_t inside_wide = 0;
		int32_t inside_high = 0;
		int32_t previous = 0;
		stock::list < int16_t > coefficients;

	};

	struct jpeg_writer {

		jpeg_options options;
		int32_t mcus_wide = 0;
		int32_t mcus_high = 0;
		int32_t plane_count = 0;
		jpeg_plane planes [ JPEG_PARTS_MOST ];
		uint16_t steps [ 2 ] [ 64 ] = { };
		float basis [ 64 ] = { };
		stock::list < jpeg_token > tokens;
		stock::list < uint8_t > kept;
		int32_t end_run = 0;

	};

	void jpeg_write ( const image::picture& from, const jpeg_options& options, stock::list < uint8_t >& into );

	void jpeg_write_steps ( jpeg_writer& writer );

	void jpeg_write_planes ( jpeg_writer& writer, const image::picture& from );

	float jpeg_write_sample ( const image::picture& from, int32_t x, int32_t y, int32_t which );

	void jpeg_write_forward ( const jpeg_writer& writer, const float* samples, const uint16_t* steps, int16_t* out );

	int32_t jpeg_write_size ( int32_t value );

	void jpeg_write_token ( jpeg_writer& writer, int32_t table, int32_t symbol, int32_t bits, int32_t count );

	void jpeg_write_block ( jpeg_writer& writer, jpeg_plane& plane, const int16_t* block, const image::jpeg_pass& pass );

	void jpeg_write_refine ( jpeg_writer& writer, const jpeg_plane& plane, const int16_t* block, const image::jpeg_pass& pass );

	void jpeg_write_end_run ( jpeg_writer& writer, int32_t table );

	void jpeg_write_kept ( jpeg_writer& writer, stock::list < uint8_t >& kept );

	void jpeg_write_scan ( jpeg_writer& writer, int32_t which, const image::jpeg_pass& pass, stock::list < uint8_t >& into );

	void jpeg_write_lengths ( const int32_t* counts, uint8_t* lengths );

	void jpeg_write_tokens ( const jpeg_writer& writer, const uint8_t* lengths, const uint16_t* codes, stock::list < uint8_t >& into );

	void jpeg_write_table ( const uint8_t* lengths, int32_t table, stock::list < uint8_t >& into );

}