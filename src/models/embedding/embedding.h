#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "models/model/model.h"

namespace models {

	bool embedding_picture ( const model_image& from, stock::list < uint8_t >& out, bool& jpeg );

	bool embedding_same_look ( const model_part& a, const model_part& b );

}