#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

#define BLANKS 12

namespace workshop {

	struct material_blank {

		const char* name = nullptr;
		const char* title = nullptr;
		const char* material = nullptr;
		const char* graph = nullptr;
		const char* shading = nullptr;

	};

	extern const material_blank material_blanks [ BLANKS ];

	const material_blank* blanks_find ( const stock::text& name );

	bool blanks_write ( const material_blank& from, const stock::text& folder, const stock::text& path, stock::text& why );

}