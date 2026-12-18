#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

namespace os {

	struct window;

	bool dialog_open_files ( window* owner, const char* title, const stock::text& folder, stock::list < stock::text >& out );

	void dialog_split_files ( const wchar_t* letters, int32_t size, stock::list < stock::text >& out );

}