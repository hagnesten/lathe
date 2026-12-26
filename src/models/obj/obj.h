#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/gathering/gathering.h"

#define OBJ_CORNERS_MOST 256
#define OBJ_COLORED_WORDS 7
#define OBJ_WORDS_MOST 512

namespace models {

	struct obj_word {

		int32_t from = 0;
		int32_t size = 0;

	};

	struct obj_reading {

		gathering shape;
		stock::list < stock::text > libraries;
		int32_t line = 0;

	};

	bool obj_load ( const stock::text& path, model& out, stock::text& why );

	bool obj_read ( const char* letters, int64_t size, const stock::text& folder, model& out, stock::text& why );

	void obj_words ( const char* letters, int32_t size, stock::list < obj_word >& out );

	bool obj_word_is ( const char* letters, const obj_word& word, const char* named );

	bool obj_float ( const char* letters, const obj_word& word, float& out );

	bool obj_floats ( const char* letters, const stock::list < obj_word >& words, int32_t first, int32_t least, int32_t most, float* out );

	int32_t obj_resolve ( int64_t given, int32_t count );

	bool obj_corner_read ( const gathering& state, const char* letters, const obj_word& word, gathered_corner& out );

	bool obj_line ( obj_reading& state, const char* letters, int32_t size, stock::text& why );

	bool obj_library_read ( obj_reading& state, const char* letters, int64_t size );

	weave_part obj_map_part ( const char* letters, const stock::list < obj_word >& words );

	stock::text obj_map_file ( const char* letters, int32_t size, const stock::list < obj_word >& words );

	void obj_side_files ( const stock::text& path, stock::list < stock::text >& out );

}