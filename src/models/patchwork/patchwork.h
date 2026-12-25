#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "models/forms/facing/facing.h"
#include "models/forms/trimming/trimming.h"
#include "models/gathering/gathering.h"

namespace models {

	struct patch_values {

		stock::list < double > uvs;
		stock::list < double > colors;
		stock::list < double > opacity;
		bool against = false;
		bool turned = false;

	};

	int64_t patch_effort ( const form_quilt& patch, int64_t corners );

	void patch_weave ( const form_quilt& patch, const form_mesh& mesh, const patch_values& values, gathering& shape );

}