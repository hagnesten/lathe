#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/gathering/gathering.h"
#include "models/painting/painting.h"

#define STL_HEAD 80
#define STL_FIRST 84
#define STL_FACE 50
#define STL_WORD_MOST 64
#define STL_SOLIDS_MOST 4096
#define STL_LOOK 512
#define STL_MARK 0x8000

namespace models {

	struct stl_reading {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		int64_t from = 0;
		gathering shape;
		stock::list < painting_ink > inks;

	};

	bool stl_load ( const stock::text& path, model& out, stock::text& why );

	bool stl_read ( const uint8_t* bytes, int64_t size, model& out, stock::text& why );

	bool stl_is_text ( const uint8_t* bytes, int64_t size );

	bool stl_packed ( stl_reading& state, model& out, stock::text& why );

	bool stl_written ( stl_reading& state, model& out, stock::text& why );

	bool stl_word ( stl_reading& state );

	bool stl_word_is ( const stl_reading& state, const char* word );

	stock::text stl_rest ( stl_reading& state );

	int32_t stl_line ( const stl_reading& state );

	void stl_point ( stl_reading& state, const float* point );

	void stl_face ( stl_reading& state );

	bool stl_solid ( stl_reading& state, const stock::text& name, model& out, stock::text& why );

}