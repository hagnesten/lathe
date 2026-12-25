#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"
#include "models/strands/strands.h"
#include "models/usd/scene/scene.h"

namespace models {

	bool curves_are ( const stock::text& type );

	void curves_reals ( const usd_value& from, stock::list < float >& out );

	void curves_kind ( const usd_scene& in, const stage_prim& prim, strand_set& out );

	bool curves_build ( usd_scene& in, int32_t prim, model& out, stock::text& why );

}