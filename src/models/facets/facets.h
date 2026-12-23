#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "models/model/model.h"

#define FACETS_TRIANGLES_MOST 256

namespace models {

	bool facets_whole ( const model_part& part );

	void facets_settle ( model_part& part );

	void facets_join ( model_part& into, const model_part& from );

	bool facets_outline ( const uint32_t* corners, int32_t triangles, stock::list < uint32_t >& out );

	int32_t facets_after ( const stock::list < uint32_t >& edges, uint32_t from );

}