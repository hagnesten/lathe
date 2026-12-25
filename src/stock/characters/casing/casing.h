#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/characters/cases/cases.h"
#include "stock/strings/text/text.h"

namespace stock {

	uint32_t casing_change ( const case_span* spans, int32_t count, uint32_t code );

	uint32_t character_upper ( uint32_t code );

	uint32_t character_lower ( uint32_t code );

	uint32_t character_fold ( uint32_t code );

	text text_upper ( const text& words );

	text text_lower ( const text& words );

}