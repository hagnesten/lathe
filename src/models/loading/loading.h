#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"

namespace models {

	bool loading_known ( const stock::text& path );

	bool loading_taught ( const stock::text& path, model& out, stock::text& why );

	bool loading_parse ( const stock::text& path, model& out, stock::text& why );

	bool model_load ( const stock::text& path, model& out, stock::text& why );

	void loading_side_files ( const stock::text& path, stock::list < stock::text >& out );

}