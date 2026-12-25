#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/forms/trimming/trimming.h"
#include "models/model/model.h"
#include "models/usd/scene/scene.h"

namespace models {

	void patches_wholes ( const usd_scene& in, const stage_prim& prim, const char* name, stock::list < int32_t >& out );

	void patches_reals ( const usd_scene& in, const stage_prim& prim, const char* name, stock::list < double >& out );

	void patches_values ( const usd_scene& in, const stage_prim& prim, const char* name, int32_t width, int32_t points, stock::list < double >& out );

	bool patches_side ( const usd_scene& in, const stage_prim& prim, int32_t side, form_quilt& out );

	bool patches_trims ( const usd_scene& in, const stage_prim& prim, form_quilt& out, stock::text& why );

	bool patches_build ( usd_scene& in, int32_t prim, model& out, stock::text& why );

}