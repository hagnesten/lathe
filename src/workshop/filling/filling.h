#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "workshop/journal/journal.h"

namespace workshop {

	struct entity_filler {

		document& doc;
		uint64_t id = 0;
		bool fine = true;

		entity_filler ( document& into, uint64_t which );

		entity_filler& set ( const char* path, const char* values );

		entity_filler& text ( const char* path, const stock::text& value );

		entity_filler& number ( const char* path, int64_t value );

		entity_filler& real ( const char* path, double value );

		entity_filler& real ( const char* path, float value );

		entity_filler& pair ( const char* path, double x, double y );

		entity_filler& pair ( const char* path, float x, float y );

		entity_filler& place ( const char* path, double x, double y, double z );

		entity_filler& place ( const char* path, const stock::vector3& value );

		entity_filler& link ( const char* path, uint64_t value );

		entity_filler& truth ( const char* path, bool value );

		entity_filler& bytes ( const char* path, const stock::list < uint8_t >& value );

		entity_filler& under ( uint64_t parent, int32_t order );

	};

}