#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/writing/writing.h"

#define REFERENCING_MOST 5000
#define REFERENCING_FILES_MOST 4000
#define REFERENCING_TEXT_MOST 200

namespace workshop {

	struct reference_hit {

		stock::text file;
		int32_t line = 0;
		int32_t column = 0;
		stock::text text;

	};

	void referencing_files ( const stock::text& folder, stock::list < stock::text >& out );

	bool referencing_code_file ( const stock::text& path );

	int32_t referencing_find_in ( const stock::text& file, const stock::list < stock::text >& lines, const stock::text& name, stock::list < reference_hit >& out );

	int32_t referencing_find ( const stock::list < stock::text >& files, const stock::list < text_document >* open, const stock::text& name, stock::list < reference_hit >& out );

	bool referencing_word_at ( const stock::list < stock::text >& lines, text_spot at, stock::text& out );

	bool referencing_name ( const stock::text& name );

}