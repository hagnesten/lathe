#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"

namespace models {

	bool collada_load ( const stock::text& path, model& out, stock::text& why );

	bool collada_read ( const uint8_t* bytes, int64_t size, const stock::text& folder, model& out, stock::text& why );

	void collada_side_files ( const stock::text& path, stock::list < stock::text >& out );

}