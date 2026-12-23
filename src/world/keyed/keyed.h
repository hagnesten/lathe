#pragma once

#include "world/cells/cells.h"

namespace world {

	bool keyed_before ( field_kind kind, const uint8_t* a, const uint8_t* b );

	bool keyed_sort ( const type_registry& registry, const field_record& field, uint8_t* bytes, int32_t size );

	bool keyed_names ( const world& in, const field_record& field, const uint8_t* entry );

	bool keyed_settle ( world& in, const field_record& field, store_handle handle, bool nobody );

	int32_t keyed_place ( const type_registry& registry, const field_record& field, const uint8_t* bytes, int32_t size, const uint8_t* key, bool& known );

}