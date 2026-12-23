#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "films/av1/state/state.h"
#include "films/bitwise/bitwise.h"

#define AV1_PICKED 2
#define AV1_SPACE_RGB 0
#define AV1_SPACE_UNTOLD 2
#define AV1_PRIMARIES_709 1
#define AV1_CURVE_SRGB 13

namespace films {

	bool av1_sequence_read ( flat_bits& from, av1_sequence& out, stock::text& why );

	void av1_sequence_layers ( flat_bits& from, av1_sequence& out );

	void av1_sequence_tools ( flat_bits& from, av1_sequence& out );

	void av1_sequence_colors ( flat_bits& from, av1_sequence& out );

}