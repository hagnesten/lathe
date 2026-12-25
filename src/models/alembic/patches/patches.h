#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/alembic/archive/archive.h"
#include "models/alembic/reading/reading.h"
#include "models/forms/trimming/trimming.h"
#include "models/model/model.h"

namespace models {

	bool alembic_patch ( const stock::text& schema );

	bool alembic_patch_wholes ( archive& from, const stock::list < archive_property >& geometry, const char* name, stock::list < int32_t >& out );

	bool alembic_patch_reals ( archive& from, const stock::list < archive_property >& geometry, const char* name, stock::list < double >& out );

	bool alembic_patch_side ( archive& from, const stock::list < archive_property >& geometry, int32_t side, form_quilt& out );

	bool alembic_patch_trims ( archive& from, const stock::list < archive_property >& geometry, form_quilt& out );

	bool alembic_patches ( alembic_scene& in, int32_t object, model& out );

	bool alembic_patch_place ( archive& from, alembic_mesh& mesh, stock::list < float >& places );

}