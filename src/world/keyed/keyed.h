#pragma once

#include "world/types/types.h"

namespace world {

	bool keyed_before ( field_kind kind, const uint8_t* a, const uint8_t* b );

	bool keyed_sort ( const type_registry& registry, const field_record& field, uint8_t* bytes, int32_t size );

	int32_t keyed_place ( const type_registry& registry, const field_record& field, const uint8_t* bytes, int32_t size, const uint8_t* key, bool& known );

}