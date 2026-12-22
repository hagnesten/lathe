#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/tracked/module/module.h"

namespace sound {

	tracked_effect letters_effect ( int32_t letter, int32_t value, tracked_kind kind );

	tracked_effect letters_special ( int32_t value );

}