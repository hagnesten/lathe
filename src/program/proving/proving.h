#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "play/proving/proving.h"

namespace program {

	int32_t proving_run ( const stock::list < stock::text >& arguments );

	bool proving_report ( const stock::text& path, const stock::text& game, const stock::list < play::proof >& proofs );

}