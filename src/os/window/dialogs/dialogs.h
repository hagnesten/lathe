#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

namespace os {

	struct window;

	bool dialog_supported ( );

	bool dialog_pick ( window* owner, const char* title, const stock::text& folder, const char* kind, const char* patterns, bool many, stock::list < stock::text >& out );

	bool dialog_pick_folder ( window* owner, const char* title, const stock::text& folder, stock::text& out );

	void dialog_tell ( const stock::text& title, const stock::text& words );

	void dialog_split_files ( const wchar_t* letters, int32_t size, stock::list < stock::text >& out );

	void dialog_filter ( const char* kind, const char* patterns, stock::list < wchar_t >& out );

}