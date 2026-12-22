#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"

namespace models {

	bool usd_is ( const stock::text& ending );

	bool usd_load ( const stock::text& path, model& out, stock::text& why );

	bool usd_read ( stock::list < uint8_t >& bytes, const stock::text& folder, const stock::text& name, model& out, stock::text& why );

	void usd_side_files ( const stock::text& path, stock::list < stock::text >& out );

}