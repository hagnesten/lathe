#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/text/text.h"

#define PARTS_FOLDER "parts"
#define PARTS_WORD "part"
#define PARTS_NAME_MOST 64
#define PARTS_NAME_LONG 48

namespace content {

	struct game_part {

		stock::text name;
		stock::text folder;

	};

	bool parts_named ( const stock::text& name );

	bool parts_add ( stock::list < game_part >& all, const stock::text& name, const stock::text& folder, stock::text& why );

	stock::text parts_name ( const stock::list < game_part >& all, const stock::text& folder );

	int32_t parts_find ( const stock::list < game_part >& all, const stock::text& name );

	int32_t parts_of ( const stock::list < game_part >& all, const stock::text& relative );

	void parts_write ( const stock::list < game_part >& all, stock::lines_writer& out );

	bool parts_read ( const stock::lines_document& document, int32_t line, stock::list < game_part >& all, stock::text& why );

}