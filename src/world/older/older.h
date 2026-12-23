#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/text/text.h"
#include "world/entities/entities.h"
#include "world/types/types.h"
#include "sdk/lathe/lathe.h"

namespace world {

	struct older_line {

		stock::text name;
		int32_t line = 0;
		int32_t first = 0;
		int32_t count = 0;

	};

	struct older_lines {

		const stock::lines_document* document = nullptr;
		entity holder;
		int32_t type = TYPES_NONE;
		int32_t version = 1;
		stock::list < older_line > lines;

	};

	typedef double ( *older_ask ) ( const void* self, const char* field, int32_t index, bool* has );

	void older_mend ( const type_record& record, int32_t version, older_ask ask, const void* self, void* cell );

	double older_ask_lines ( const void* self, const char* field, int32_t index, bool* has );

	bool older_number ( const stock::lines_document& document, const stock::lines_token* token, double& out );

}