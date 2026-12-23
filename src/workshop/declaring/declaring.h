#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/coloring/coloring.h"
#include "workshop/writing/writing.h"

namespace workshop {

	enum class declared_kind : uint8_t {

		NONE,
		DECLARATION,
		DEFINITION

	};

	struct declared_place {

		stock::text file;
		int32_t line = 0;
		int32_t column = 0;
		declared_kind kind = declared_kind::NONE;

	};

	bool declaring_is ( const code_reading& reading, int32_t at, const char* letters );

	int32_t declaring_before ( const code_reading& reading, int32_t at );

	bool declaring_typed ( const code_reading& reading, int32_t at );

	declared_kind declaring_kind ( const code_reading& reading, int32_t at, int32_t scope );

	void declaring_find_in ( const stock::text& file, const stock::list < stock::text >& lines, const stock::text& name, stock::list < declared_place >& out );

	void declaring_find ( const stock::list < stock::text >& files, const stock::list < text_document >* open, const stock::text& name, stock::list < declared_place >& out );

	bool declaring_local ( const stock::list < stock::text >& lines, text_spot from, const stock::text& name, text_spot& out );

	int32_t declaring_best ( const stock::list < declared_place >& places, declared_kind wanted, const stock::text& file, int32_t line );

}