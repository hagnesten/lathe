#pragma once

#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define NOTES_MOST 64

namespace graphics {

	struct notes {

		stock::list < stock::text > said;
		int32_t told = 0;

	};

	void notes_say ( notes& into, const stock::text& words );

	void notes_limit ( notes& into, int32_t most, const char* what );

	bool notes_next ( notes& from, stock::text& out );

}