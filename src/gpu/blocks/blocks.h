#pragma once

#include "stock/essentials/integers/integers.h"
#include "gpu/formats/formats.h"
#include "image/blocks/packing/packing.h"

namespace gpu {

	format blocks_format ( image::block_kind kind, bool srgb );

	image::block_kind blocks_kind ( format which );

}