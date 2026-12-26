#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "image/aseprite/reading/reading.h"
#include "image/basis/basis.h"
#include "image/picture/picture.h"

#define BASIS_FILES_HEADER 77
#define BASIS_FILES_SLICE 23
#define BASIS_FILES_BOTTOM_FIRST 2
#define BASIS_FILES_ALPHA 4
#define BASIS_FILES_VIDEO 3
#define BASIS_FILES_MICROSECONDS 1000

namespace image {

	struct basis_file {

		const uint8_t* data = nullptr;
		int64_t size = 0;
		int64_t slices = 0;
		int32_t slice_count = 0;
		int32_t images = 0;
		int32_t flags = 0;
		int32_t kind = 0;
		int32_t frame_time = 0;
		int32_t width = 0;
		int32_t height = 0;
		bool uastc = false;
		basis_books books;
		basis_before before [ 2 ];

	};

	bool basis_files_is ( const uint8_t* data, int64_t size );

	const uint8_t* basis_files_part ( const basis_file& from, int64_t start, int64_t length );

	status basis_files_open ( const uint8_t* data, int64_t size, basis_file& out );

	int32_t basis_files_slice ( const basis_file& from, int32_t image, bool alpha );

	status basis_files_image ( basis_file& from, int32_t image, picture& into );

	status basis_files_read ( const uint8_t* data, int64_t size, picture& into );

	bool basis_files_moves ( const uint8_t* data, int64_t size );

	bool basis_files_frames ( const uint8_t* data, int64_t size, aseprite_file& out, stock::text& why );

}