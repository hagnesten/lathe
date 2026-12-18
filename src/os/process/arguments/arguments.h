#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

namespace os {

	void arguments_split ( const wchar_t* line, stock::list < stock::text >& out );

	void arguments_read ( stock::list < stock::text >& out );

}