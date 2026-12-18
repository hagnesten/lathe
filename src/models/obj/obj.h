#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"

#define OBJ_FILE_MOST 1073741824ll
#define OBJ_CORNERS_MOST 256
#define OBJ_INDEX_BITS 21
#define OBJ_WORDS_MOST 512
#define OBJ_MATERIALS_MOST 4096

namespace models {

	struct obj_word {

		int32_t from = 0;
		int32_t size = 0;

	};

	struct obj_corner {

		int32_t position = -1;
		int32_t uv = -1;
		int32_t normal = -1;
		int32_t flat = -1;

	};

	struct obj_material {

		stock::text name;
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float glow [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float rough = 0.5f;
		float metal = 0.0f;
		float bump_scale = 1.0f;
		stock::text image;
		stock::text bumps;
		stock::text glow_image;

	};

	struct obj_reading {

		stock::list < float > positions;
		stock::list < float > uvs;
		stock::list < float > normals;
		stock::list < float > flats;
		stock::list < obj_material > materials;
		stock::list < stock::list < obj_corner > > groups;
		stock::list < stock::text > libraries;
		stock::list < obj_corner > face;
		int32_t material = 0;
		int32_t line = 0;
		bool smooth = false;
		bool smoothed = false;

	};

	bool obj_load ( const stock::text& path, model& out, stock::text& why );

	bool obj_read ( const char* letters, int64_t size, const stock::text& folder, model& out, stock::text& why );

	void obj_words ( const char* letters, int32_t size, stock::list < obj_word >& out );

	bool obj_word_is ( const char* letters, const obj_word& word, const char* named );

	bool obj_float ( const char* letters, const obj_word& word, float& out );

	bool obj_floats ( const char* letters, const stock::list < obj_word >& words, int32_t first, int32_t least, int32_t most, float* out );

	int32_t obj_resolve ( int64_t given, int32_t count );

	bool obj_corner_read ( const obj_reading& state, const char* letters, const obj_word& word, obj_corner& out );

	bool obj_line ( obj_reading& state, const char* letters, int32_t size, stock::text& why );

	void obj_face_normals ( obj_reading& state );

	void obj_smooth ( model& made, const stock::list < bool >& smoothed );

	int32_t obj_material_find ( obj_reading& state, const stock::text& name );

	bool obj_library_read ( obj_reading& state, const char* letters, int64_t size );

	stock::text obj_map_file ( const char* letters, int32_t size, const stock::list < obj_word >& words );

	int32_t obj_image ( const stock::text& folder, const stock::text& file, model& made );

	bool obj_build ( obj_reading& state, const stock::text& folder, model& out, stock::text& why );

	void obj_side_files ( const stock::text& path, stock::list < stock::text >& out );

	bool obj_text ( const stock::text& path, stock::list < uint8_t >& out );

}