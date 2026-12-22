#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "models/collada/document/document.h"
#include "models/gathering/gathering.h"

namespace models {

	struct collada_paint {

		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		stock::text image;
		bool given = false;

	};

	stock::text collada_place ( const stock::text& written );

	int32_t collada_param ( const collada_file& file, int32_t profile, const stock::text& name );

	stock::text collada_image ( const collada_file& file, int32_t profile, const stock::text& sampler );

	void collada_paint_read ( const collada_file& file, int32_t profile, int32_t shading, const char* name, collada_paint& out );

	float collada_clear ( const collada_file& file, int32_t shading, const collada_paint& paint );

	void collada_look ( const collada_file& file, int32_t material, gathered_look& out );

}