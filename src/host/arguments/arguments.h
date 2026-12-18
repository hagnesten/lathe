#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace host {

	void arguments_split ( const wchar_t* line, base::list < base::text >& out );

	void arguments_read ( base::list < base::text >& out );

}