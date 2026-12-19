#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define CLIPBOARD_TRIES 8
#define CLIPBOARD_REST 2000000ll

namespace os {

	struct window;

	bool clipboard_read ( const window* owner, stock::text& out );

	bool clipboard_write ( const window* owner, const stock::text& words );

	bool clipboard_select ( const window* owner, const stock::text& words );

	bool clipboard_read_selection ( const window* owner, stock::text& out );

	bool clipboard_open ( const window* owner );

	stock::text clipboard_from_wide ( const wchar_t* letters, int32_t amount );

	void clipboard_to_wide ( const stock::text& words, stock::list < wchar_t >& out );

}